// The wireless buttons for motors: a button, the receiver and a motor unit, with messages that get
// lost, come late or are sent again by somebody else. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../firmware/receiver/asks.h"

using namespace sensorlink;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static uint32_t seed = 7;
static uint32_t dice() { seed = seed * 1664525u + 1013904223u; return seed ^ seed >> 16; }

constexpr size_t MOTOR = 3, BUTTON = 5;
using With = Items<kMaxOrderItems>;

struct Motor {
  OrderDesk desk;
  bool on = false, away = false, stuck = false, refuses = false;
  int starts = 0, stops = 0;
  bool hear(const UnitOrder& o, uint32_t now, UnitReply& r) {
    if (away) return false;
    if (desk.take(o, now, dice(), r)) {
      r.result = kOrderTaken;
      if (o.action == kStart && refuses) { r.result = kOrderRefused; r.why = kResting; r.waitS = 30; }
      else if (o.action == kStart) { starts++; if (!stuck) on = true; }
      else { stops++; if (!stuck) on = false; }
      desk.done(r);
    }
    r.state = (on ? kStateRunning : 0) | kStateRemote;
    return true;
  }
};

struct World {
  Orders orders;
  Asks asks;
  Motor motor;
  uint32_t now = 1000;
  bool lately = true, known = true;
  uint32_t ticket = 0;
  int looks = 0;
  std::vector<UnitReply> replies;  // of the motor unit
  int chance = 0;                  // of losing a message, in percent
  bool lost() { return static_cast<int>(dice() % 100) < chance; }

  void report(bool notObeyed = false, bool canTell = true) {
    Report r;
    if (canTell) r.values.add(kRunning, motor.on);
    r.values.add(kRemoteAllowed, 1);
    r.values.add(kNotObeyed, notObeyed);
    asks.reported(MOTOR, r, now);
  }
  bool give(size_t place, uint8_t action, uint8_t asker) {
    if (!orders.give(place, action, asker, With(), now, dice())) return false;
    asks.given(place);
    return true;
  }
  UnitReply ask(const UnitOrder& o) {
    const UnitReply r = asks.take(BUTTON, o, known ? static_cast<int>(MOTOR) : Asks::kNoMotor, lately, orders, now, dice(),
                                  [&](size_t place, uint8_t action) { return give(place, action, kByButton) ? kNoReason : kStillStopping; });
    if (known && asks.wantsNews(MOTOR, now)) orders.look(MOTOR, dice());
    return r;
  }
  UnitOrder message(uint8_t action) {
    UnitOrder o;
    o.nodeId = 9; o.ticket = ticket; o.nonce = dice(); o.action = action; o.asker = kByButton;
    return o;
  }
  // One question or order of the button, over a good link, with a second round if it needs a new ticket
  UnitReply button(uint8_t action) {
    UnitReply r;
    for (int round = 0; round < 2; round++) {
      r = ask(message(action));
      ticket = r.ticket;
      if (r.result != kUseNewTicket) break;
    }
    return r;
  }
  void hearReply(const UnitReply& r) {
    if (!orders.isAwaited(MOTOR, r)) return;
    asks.replied(MOTOR, r, now);
    orders.replied(MOTOR, r, now, dice());
  }
  void run(uint32_t ms) {
    for (const uint32_t start = now; now - start < ms; now += 10) {
      size_t place;
      UnitOrder o;
      asks.tick(now);
      if (!orders.due(now, dice(), place, o)) continue;
      CHECK(place == MOTOR);
      looks += o.action == kTell;
      now += 250;
      orders.sent(place, now);
      UnitReply r;
      const bool heard = !lost() && motor.hear(o, now, r);
      now += 300;
      if (!heard || lost()) continue;
      replies.push_back(r);
      hearReply(r);
    }
  }
};
static bool is(const UnitReply& r, uint8_t flags, uint8_t none) { return (r.state & flags) == flags && !(r.state & none); }

int main() {
  {  // The button asks how things stand: the motor unit is asked again, and then it is proved
    World w;
    w.report();
    w.run(60000);
    UnitReply r = w.button(kTell);
    CHECK(r.result == kTold && is(r, kStateKnown | kStateRemote, kStateHeard | kStateRunning | kStateOnItsWay) && r.why == kNoReason);
    w.motor.on = true;  // and the report about it got lost
    w.run(1500);
    r = w.button(kTell);
    CHECK(w.looks == 1 && is(r, kStateKnown | kStateHeard | kStateRunning, kStateOnItsWay));
    CHECK(w.orders.status(MOTOR).state == OrderStatus::kNone);  // the page's news of the last order stays
  }
  {  // Start and stop. The start needs a new ticket, the later stop does not
    World w;
    w.report();
    UnitReply r = w.ask(w.message(kStart));
    CHECK(r.result == kUseNewTicket && w.orders.status(MOTOR).state == OrderStatus::kNone);
    w.ticket = r.ticket;
    r = w.button(kStart);
    CHECK(r.result == kOrderTaken && is(r, kStateOnItsWay, kStateHeard | kStateRunning));
    w.run(1500);
    CHECK(w.motor.on && w.motor.starts == 1);
    w.run(2000);
    r = w.button(kTell);
    w.run(1000);
    r = w.button(kTell);
    CHECK(is(r, kStateKnown | kStateHeard | kStateRunning, kStateOnItsWay | kStateNotObeyed) && r.why == kNoReason);
    w.run(3600000);
    w.report();
    const UnitReply stop = w.ask(w.message(kStop));
    CHECK(stop.result == kOrderTaken && is(stop, kStateOnItsWay | kStateRunning, kStateHeard));
    w.ticket = stop.ticket;
    w.run(800);
    r = w.button(kTell);
    CHECK(!w.motor.on && w.motor.stops == 1 && is(r, kStateKnown | kStateHeard, kStateRunning | kStateOnItsWay));
  }
  {  // The motor is off already when the stop comes. No report follows, and it is proved all the same
    World w;
    w.report();
    w.run(100000);
    w.button(kStop);
    w.run(3000);
    CHECK(is(w.button(kTell), kStateKnown | kStateHeard, kStateRunning | kStateOnItsWay));
  }
  {  // The reply to the button got lost, and it asks the same again: one start
    World w;
    w.report();
    w.button(kTell);
    const UnitOrder o = w.message(kStart);
    CHECK(w.ask(o).result == kOrderTaken);
    w.run(1500);
    w.give(MOTOR, kStop, kByPerson);  // somebody stops it at the page in between
    w.run(1500);
    CHECK(w.ask(o).result == kOrderTaken && w.motor.starts == 1);
    w.run(3000);
    CHECK(!w.motor.on && w.motor.starts == 1);
    CHECK(w.button(kTell).why == kStillStopping);  // so the button learns that its start was put to an end
  }
  {  // Old messages of the button, sent again by somebody else, and a start that was held back
    World w;
    w.report();
    w.button(kTell);
    const UnitOrder start = w.message(kStart);
    w.now += 5001;
    CHECK(w.ask(start).result == kUseNewTicket);
    w.button(kTell);
    const UnitOrder good = w.message(kStart);
    CHECK(w.ask(good).result == kOrderTaken);
    w.run(3000);
    w.button(kStop);
    w.run(3000);
    CHECK(w.motor.starts == 1 && w.motor.stops == 1);
    for (int i = 0; i < 20; i++) { w.now += 700; w.ask(start); w.ask(good); }
    w.run(20000);
    CHECK(w.motor.starts == 1 && !w.motor.on);
  }
  {  // An old reply of the motor unit, sent again by somebody else, does not count as news
    World w;
    w.report();
    w.button(kStart);
    w.run(3000);
    const UnitReply running = w.replies.back();
    CHECK(running.state & kStateRunning);
    w.button(kStop);
    w.run(3000);
    w.hearReply(running);
    CHECK(is(w.button(kTell), kStateKnown | kStateHeard, kStateRunning));
  }
  {  // The motor unit is away. A start is refused at once and never comes later, a stop is tried
    World w;
    w.report();
    w.motor.away = true;
    w.lately = false;
    w.run(20000);
    UnitReply r = w.button(kStart);
    CHECK(r.result == kOrderRefused && r.why == kMotorSilent && !(r.state & (kStateKnown | kStateOnItsWay)));
    r = w.button(kStop);
    CHECK(r.result == kOrderTaken && is(r, kStateOnItsWay, kStateKnown | kStateHeard));
    w.run(70000);
    r = w.button(kTell);
    CHECK(r.why == kMotorNoAnswer && !(r.state & (kStateKnown | kStateHeard | kStateOnItsWay)));
    w.motor.away = false;
    w.run(100000);
    CHECK(w.motor.starts == 0);
  }
  {  // It went silent only just now, so a start is tried for a while
    World w;
    w.report();
    w.motor.away = true;
    w.button(kStart);
    w.run(16000);
    const UnitReply r = w.button(kTell);
    CHECK(r.why == kMotorNoAnswer && is(r, kStateKnown, kStateHeard | kStateRunning | kStateOnItsWay));
    w.motor.away = false;
    w.run(60000);
    CHECK(w.motor.starts == 0);
  }
  {  // The motor unit refuses, with its reason and the time that is left
    World w;
    w.report();
    w.motor.refuses = true;
    w.button(kStart);
    w.run(12000);
    const UnitReply r = w.button(kTell);
    CHECK(r.why == kResting && r.waitS >= 18 && r.waitS <= 21 && !(r.state & kStateRunning));
  }
  {  // The order was taken, but the motor does something else
    World w;
    w.report();
    w.motor.stuck = true;
    w.button(kStart);
    w.run(3000);
    CHECK(is(w.button(kTell), kStateHeard, kStateRunning | kStateNotObeyed));
    w.report(true);
    CHECK(is(w.button(kTell), kStateHeard | kStateNotObeyed, kStateRunning));
    w.button(kStop);
    CHECK(!(w.button(kTell).state & kStateNotObeyed));
  }
  {  // The unit can't tell whether its motor runs: its replies don't make up for that
    World w;
    w.report(false, false);
    w.button(kStop);
    w.run(3000);
    CHECK(!(w.button(kTell).state & (kStateKnown | kStateHeard | kStateRunning)));
    w.report();
    CHECK(is(w.button(kTell), kStateKnown | kStateHeard, kStateRunning));
  }
  {  // Without its supply the unit's contact reads open, which proves nothing. A running motor counts
    World w;
    Report r;
    r.values.add(kRunning, 0);
    r.values.add(kMainsOn, 0);
    w.asks.reported(MOTOR, r, w.now);
    CHECK(!(w.button(kTell).state & (kStateKnown | kStateHeard)));
    r.values.list[0].value = 1;
    w.asks.reported(MOTOR, r, w.now);
    CHECK(is(w.button(kTell), kStateKnown | kStateHeard | kStateRunning, 0));
  }
  {  // No motor chosen, and a stop that is still on its way
    World w;
    w.known = false;
    CHECK(w.button(kTell).why == kNoMotorChosen && w.button(kStart).why == kNoMotorChosen);
    const UnitReply r = w.button(kStop);
    CHECK(r.why == kNoMotorChosen && r.result == kOrderRefused && r.state == 0);
    w.known = true;
    w.report();
    w.motor.away = true;
    w.button(kStop);
    CHECK(w.button(kStart).why == kStillStopping);
    CHECK(w.button(kStop).result == kOrderTaken);  // a stop always may be given again
    w.motor.away = false;
    w.run(5000);
    CHECK(w.motor.stops == 1 && w.motor.starts == 0);
    w.asks.forget(MOTOR);
    w.asks.forget(BUTTON);
    CHECK(!(w.button(kTell).state & kStateKnown));
  }
  {  // Fresh news gets old, also when the clock starts again after seven weeks
    World w;
    w.report();
    CHECK(w.button(kTell).state & kStateHeard);
    w.now += Asks::FRESH_MS + 1;
    CHECK(!(w.button(kTell).state & kStateHeard));
    w.asks.tick(w.now);
    w.now += 0u - Asks::FRESH_MS;
    CHECK(!(w.button(kTell).state & kStateHeard));
  }
  // A bad link between the receiver and the motor unit, with questions in between the orders: never
  // two starts for one press, and never "off" while it runs
  int proved = 0, wrong = 0;
  for (int i = 0; i < 1000; i++) {
    World w;
    w.now = 0xFFFFF000u - dice() % 60000;
    w.now -= w.now % 10;
    w.chance = 30;
    w.report();
    w.button(kStart);
    bool seen = false;
    for (int k = 0; k < 15; k++) {
      w.run(2000);
      const UnitReply r = w.button(kTell);
      if (is(r, kStateHeard | kStateRunning, kStateOnItsWay)) seen = true;
      if (is(r, kStateHeard | kStateRunning, 0) && !w.motor.on) wrong++;
    }
    wrong += w.motor.starts > 1;
    w.button(kStop);
    bool off = false;
    for (int k = 0; k < 15; k++) {
      w.run(2000);
      const UnitReply r = w.button(kTell);
      if (is(r, kStateHeard, kStateRunning | kStateOnItsWay)) { off = true; wrong += w.motor.on; }
    }
    proved += seen && off;
    wrong += w.motor.stops > 1;
  }
  CHECK(proved > 900 && wrong == 0);
  std::printf(failures ? "%d checks failed\n" : "Buttons: all checks passed (%d of 1000 starts and stops proved over a bad link)\n", failures ? failures : proved);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
