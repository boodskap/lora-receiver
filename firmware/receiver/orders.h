// Sends orders to motor units, repeats them when no reply comes, and gives up in time.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "config.h"
#include "order_link.h"

struct OrderStatus {
  enum State : uint8_t { kNone, kSending, kTaken, kRefused, kNoAnswer };
  State state = kNone;
  uint8_t action = 0, asker = 0, why = 0;
  uint16_t waitS = 0;
  uint32_t changedAtMs = 0;
};

class Orders {
 public:
  static constexpr uint32_t REPLY_WAIT_MS = 1200;     // after an order, before anything else is sent
  static constexpr uint32_t START_TRY_MS = 12 * 1000; // a start that did not get through is dropped, never sent later
  static constexpr uint32_t STOP_TRY_MS = 60 * 1000;

  const OrderStatus& status(size_t place) const { return all_[place].status; }

  // False: a stop is still on its way, and a start does not overtake it.
  bool give(size_t place, uint8_t action, uint8_t asker, const sensorlink::Items<sensorlink::kMaxOrderItems>& with, uint32_t nowMs, uint32_t random) {
    Desk& d = all_[place];
    if (d.status.state == OrderStatus::kSending && d.status.action == sensorlink::kStop && action != sensorlink::kStop) return false;
    d.status = OrderStatus();
    d.status.state = OrderStatus::kSending;
    d.status.action = action;
    d.status.changedAtMs = nowMs;
    d.status.asker = asker;
    d.with = with;
    d.nonce = random;
    d.givenAt = d.nextAt = nowMs;
    d.tries = 0;
    return true;
  }

  void forget(size_t place) {
    all_[place] = Desk();
    if (onAir_ == static_cast<int>(place)) onAir_ = -1;
  }

  // Asked all the time. True: send this order now, to the unit in this place, then call sent().
  // Stops go first, and after that the one that has waited longest.
  bool due(uint32_t nowMs, uint32_t random, size_t& place, sensorlink::UnitOrder& out) {
    for (size_t i = 0; i < MAX_SENSORS; i++) {
      Desk& d = all_[i];
      if (d.status.state != OrderStatus::kSending) continue;
      const uint32_t most = d.status.action == sensorlink::kStop ? STOP_TRY_MS : START_TRY_MS;
      if (nowMs - d.givenAt > most && (onAir_ != static_cast<int>(i) || nowMs - sentAt_ >= REPLY_WAIT_MS)) finish(d, OrderStatus::kNoAnswer, nowMs);
    }
    if (onAir_ >= 0) {
      if (nowMs - sentAt_ < REPLY_WAIT_MS) return false;
      // No reply. The same order again after a random wait, as two units may have spoken at once.
      Desk& d = all_[onAir_];
      const uint32_t step = d.tries < 4 ? 300 : 2000;
      d.nextAt = nowMs + step / 2 + random % step;
      onAir_ = -1;
    }
    int best = -1;
    for (size_t i = 0; i < MAX_SENSORS; i++) {
      const Desk& d = all_[i];
      if (d.status.state != OrderStatus::kSending || static_cast<int32_t>(nowMs - d.nextAt) < 0) continue;
      if (best < 0 || rank(d) > rank(all_[best]) || (rank(d) == rank(all_[best]) && static_cast<int32_t>(all_[best].nextAt - d.nextAt) > 0)) best = i;
    }
    if (best < 0) return false;
    const Desk& d = all_[best];
    place = best;
    out = sensorlink::UnitOrder();
    out.ticket = d.ticket;
    out.nonce = d.nonce;
    out.action = d.status.action;
    out.asker = d.status.asker;
    out.with = d.with;
    return true;
  }
  void sent(size_t place, uint32_t nowMs) {
    onAir_ = place;
    sentAt_ = nowMs;
    if (all_[place].tries < UINT8_MAX) all_[place].tries++;
  }

  // A genuine reply from the unit in this place. True if it ends the order.
  bool replied(size_t place, const sensorlink::UnitReply& reply, uint32_t nowMs, uint32_t random) {
    Desk& d = all_[place];
    if (d.status.state != OrderStatus::kSending || reply.nonce != d.nonce) return false;  // an old one
    if (onAir_ == static_cast<int>(place)) onAir_ = -1;
    d.ticket = reply.ticket;
    if (reply.result == sensorlink::kUseNewTicket) {
      d.nonce = random;
      d.nextAt = nowMs + 60;  // the unit needs a moment to listen again
      return false;
    }
    d.status.why = reply.why;
    d.status.waitS = reply.waitS;
    finish(d, reply.result == sensorlink::kOrderRefused ? OrderStatus::kRefused : OrderStatus::kTaken, nowMs);
    return true;
  }

 private:
  struct Desk {
    OrderStatus status;
    uint8_t tries = 0;
    sensorlink::Items<sensorlink::kMaxOrderItems> with;
    uint32_t ticket = 0, nonce = 0, givenAt = 0, nextAt = 0;
  };
  static int rank(const Desk& d) { return d.status.action == sensorlink::kStop; }
  static void finish(Desk& d, OrderStatus::State state, uint32_t nowMs) {
    d.status.state = state;
    d.status.changedAtMs = nowMs;
  }
  Desk all_[MAX_SENSORS];
  int onAir_ = -1;  // the unit whose reply is awaited
  uint32_t sentAt_ = 0;
};
