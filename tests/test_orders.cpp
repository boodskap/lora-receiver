// Orders to motor units, both sides, with messages that get lost, come late or are sent again by
// somebody else. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../firmware/receiver/orders.h"

using namespace sensorlink;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static uint32_t seed = 1;
static uint32_t dice() { seed = seed * 1664525u + 1013904223u; return seed ^ seed >> 16; }

static const uint8_t KEY[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
using Bytes = std::vector<uint8_t>;

struct Unit {
  OrderDesk desk;
  bool on = false;
  int starts = 0, stops = 0;
  bool refuse = false;
  bool byHand = false;  // the selector is on Local and somebody runs the motor there
  UnitOrder last;
  // Returns the bytes of the reply, or none
  Bytes hear(const Bytes& in, uint32_t now) {
    UnitOrder o;
    UnitReply r;
    if (!decode(in.data(), in.size(), KEY, o) || o.nodeId != 77) return Bytes();
    if (desk.take(o, now, dice(), r)) {
      last = o;
      if (o.action == kStart && refuse) { r.result = kOrderRefused; r.why = kResting; r.waitS = 30; }
      else { on = o.action == kStart; (on ? starts : stops)++; r.result = kOrderTaken; }
      desk.done(r);
    }
    r.state = byHand ? kStateRunning : (on ? kStateRunning : 0) | kStateRemote;
    Bytes out(kReplySize);
    out.resize(encode(r, KEY, out.data()));
    return out;
  }
};

struct Air {
  Orders orders;
  Unit unit;
  uint32_t now = 1000;
  int loseOrders = 0, loseReplies = 0;  // the next ones, in percent if chance is set
  int chance = 0;
  std::vector<Bytes> sent;
  std::vector<uint32_t> sentAt;
  bool lost(int& next) {
    if (chance) return static_cast<int>(dice() % 100) < chance;
    if (next == 0) return false;
    next--;
    return true;
  }
  void give(uint8_t action) { orders.give(3, action, kByPerson, Items<kMaxOrderItems>(), now, dice()); }
  void run(uint32_t ms) {
    for (const uint32_t start = now; now - start < ms; now += 10) {
      size_t place;
      UnitOrder o;
      if (!orders.due(now, dice(), place, o)) continue;
      CHECK(place == 3);
      o.nodeId = 77;
      Bytes b(kMaxOrderSize);
      b.resize(encode(o, KEY, b.data()));
      now += 250;  // on the air
      orders.sent(place, now);
      sent.push_back(b);
      sentAt.push_back(now);
      if (lost(loseOrders)) continue;
      const Bytes back = unit.hear(b, now);
      now += 300;
      UnitReply r;
      if (back.empty() || lost(loseReplies)) continue;
      CHECK(decode(back.data(), back.size(), KEY, r));
      orders.replied(place, r, now, dice());
    }
  }
  OrderStatus::State state() { return orders.status(3).state; }
};

int main() {
  // The messages: whole, damaged, cut off, with another key
  UnitOrder o;
  o.nodeId = 77; o.ticket = 0xDEADBEEF; o.nonce = 5; o.action = kStart; o.asker = kByButton;
  o.with.add(kSpeedSet, 1000); o.with.add(kDirectionSet, -1);
  uint8_t b[kMaxOrderSize];
  const size_t size = encode(o, KEY, b);
  UnitOrder got;
  CHECK(size && claimedNode(b, size) == 77 && decode(b, size, KEY, got));
  CHECK(got.ticket == o.ticket && got.nonce == 5 && got.action == kStart && got.asker == kByButton && got.with.get(kSpeedSet, 0) == 1000 && got.with.get(kDirectionSet, 0) == -1);
  for (size_t bit = 0; bit < size * 8; bit++) { b[bit / 8] ^= 1 << bit % 8; CHECK(!decode(b, size, KEY, got)); b[bit / 8] ^= 1 << bit % 8; }
  for (size_t cut = 0; cut < size; cut++) CHECK(!decode(b, cut, KEY, got));
  const uint8_t other[16] = {};
  CHECK(!decode(b, size, other, got));
  UnitReply r;
  Report report;
  CHECK(!decode(b, size, KEY, r) && !decode(b, size, KEY, report));
  r.nodeId = 77; r.nonce = 9; r.ticket = 10; r.result = kOrderRefused; r.why = kTooManyStarts; r.state = 7; r.waitS = 7200;
  uint8_t c[kReplySize];
  UnitReply back;
  CHECK(encode(r, KEY, c) == kReplySize && decode(c, kReplySize, KEY, back) && back.why == kTooManyStarts && back.waitS == 7200 && back.state == 7 && back.ticket == 10);
  CHECK(!decode(c, kReplySize, KEY, got));
  for (int why = 1; why <= kPlantSaysNo; why++) CHECK(whyText(why)[0] && whyText(why) != whyText(200));

  {  // Start, then stop. The start needs two rounds, the stop one
    Air a;
    a.give(kStart);
    a.run(3000);
    CHECK(a.unit.on && a.unit.starts == 1 && a.state() == OrderStatus::kTaken && a.sent.size() == 2);
    a.run(3600000);
    a.give(kStop);
    a.run(1000);
    CHECK(!a.unit.on && a.unit.stops == 1 && a.state() == OrderStatus::kTaken && a.sent.size() == 3);
    // Everything that was on the air, sent again by somebody else: nothing happens
    for (int round = 0; round < 3; round++) for (const Bytes& m : a.sent) { a.now += 700; a.unit.hear(m, a.now); }
    CHECK(!a.unit.on && a.unit.starts == 1 && a.unit.stops == 1);
    // and the receiver still gets through
    a.give(kStart);
    a.run(4000);
    CHECK(a.unit.on && a.unit.starts == 2);
  }
  {  // The reply to the start gets lost: it is done once
    Air a;
    a.give(kTell);
    a.run(1000);
    a.loseReplies = 2;
    a.give(kStart);
    a.run(8000);
    CHECK(a.unit.starts == 1 && a.state() == OrderStatus::kTaken);
  }
  {  // Somebody blocks a good start and sends it later
    Air a;
    a.give(kTell);
    a.run(1000);
    a.loseOrders = 1000;
    a.give(kStart);
    a.run(20000);
    CHECK(a.state() == OrderStatus::kNoAnswer && a.unit.starts == 0);
    CHECK(a.sentAt.back() - a.sentAt[1] <= Orders::START_TRY_MS + 1000);
    for (const Bytes& m : a.sent) a.unit.hear(m, a.now += 100);
    CHECK(!a.unit.on);
    const size_t before = a.sent.size();
    a.run(3600000);
    CHECK(a.sent.size() == before);  // not sent by itself later either
  }
  {  // A refusal, with its reason
    Air a;
    a.unit.refuse = true;
    a.give(kStart);
    a.run(3000);
    CHECK(a.state() == OrderStatus::kRefused && a.orders.status(3).why == kResting && a.orders.status(3).waitS == 30 && a.unit.starts == 0);
  }
  {  // A stop takes the place of a start, and a start waits for a stop
    Air a;
    a.loseOrders = 3;
    a.give(kStart);
    a.run(1500);
    a.give(kStop);
    CHECK(!a.orders.give(3, kStart, kByPerson, Items<kMaxOrderItems>(), a.now, dice()));
    a.run(20000);
    CHECK(a.unit.starts == 0 && a.unit.stops == 1 && a.state() == OrderStatus::kTaken);
  }
  {  // Two units: a stop goes before a start that was given earlier
    Orders orders;
    orders.give(1, kStart, kByPerson, Items<kMaxOrderItems>(), 0, 1);
    orders.give(9, kStop, kByPerson, Items<kMaxOrderItems>(), 5, 2);
    size_t place;
    CHECK(orders.due(10, 3, place, got) && place == 9 && got.action == kStop);
    orders.sent(9, 200);
    CHECK(!orders.due(1000, 3, place, got));  // waits for the reply
    CHECK(orders.due(1400, 3, place, got) && place == 1);
    orders.forget(1);
    orders.forget(9);
    CHECK(!orders.due(9000, 3, place, got));
  }
  // A bad link, and a clock that starts again
  int taken = 0, wrong = 0;
  for (int i = 0; i < 2000; i++) {
    Air a;
    a.now = 0xFFFFF000u - dice() % 30000;
    a.now -= a.now % 10;
    a.chance = 30;
    a.give(kStop);
    for (uint32_t k = 0; k < 70; k++) a.run(100);
    taken += a.unit.stops > 0;
    wrong += a.unit.stops > 1 || (a.state() == OrderStatus::kTaken && !a.unit.stops);
  }
  CHECK(taken > 1700 && wrong == 0);
  // A stop that the unit takes, while the motor runs past it
  {
    Air a;
    a.give(kStop);
    a.run(3000);
    CHECK(a.state() == OrderStatus::kTaken && !a.orders.status(3).runsOnLocal);
    a.unit.byHand = true;
    a.give(kStop);
    a.run(3000);
    CHECK(a.state() == OrderStatus::kTaken && a.orders.status(3).runsOnLocal);
    a.unit.byHand = false;
    a.give(kStop);
    a.run(3000);
    CHECK(!a.orders.status(3).runsOnLocal);
  }

  std::printf(failures ? "%d checks failed\n" : "Orders: all checks passed (%d of 2000 stops got through a bad link in 7 s)\n", failures ? failures : taken);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
