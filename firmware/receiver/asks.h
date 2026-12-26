// The receiver's side of the wireless buttons for motors: answers their questions, passes their starts
// and stops on, and tells them what the motor really did. PROTOCOL.md explains it, in "Buttons".
// No Arduino code, so that tests/test_asks.cpp can run it on a computer.
#pragma once
#include "orders.h"

class Asks {
 public:
  static constexpr uint32_t FRESH_MS = 3000;          // older news of a motor proves nothing to a button
  static constexpr uint32_t LOOK_AFTER_MS = 1200;     // older than this: ask the motor unit again
  static constexpr int kNoMotor = -1;

  // ---------- What the motor units say ----------

  void reported(size_t motor, const sensorlink::Report& report, uint32_t nowMs) {
    View& v = views_[motor];
    // A unit that can't tell whether its motor runs leaves that out. Without its supply its contact
    // reads open, whatever the motor does.
    const bool running = report.values.get(sensorlink::kRunning, 0);
    v.canTell = report.values.find(sensorlink::kRunning) && (running || report.values.get(sensorlink::kMainsOn, 1));
    v.state = (running ? sensorlink::kStateRunning : 0) |
              (report.values.get(sensorlink::kRemoteAllowed, 0) ? sensorlink::kStateRemote : 0) |
              (report.values.get(sensorlink::kTripped, 0) ? sensorlink::kStateTripped : 0) |
              (report.values.get(sensorlink::kNotObeyed, 0) ? sensorlink::kStateNotObeyed : 0);
    heardNow(v, nowMs);
  }
  // Only with a reply that Orders::isAwaited() knows: an old one, sent again by somebody else, is
  // genuine too, and would show a state of long ago.
  void replied(size_t motor, const sensorlink::UnitReply& reply, uint32_t nowMs) {
    constexpr uint8_t fromUnit = sensorlink::kStateRunning | sensorlink::kStateRemote | sensorlink::kStateTripped;
    View& v = views_[motor];
    if (!v.canTell) return;  // a reply has no way to say so, so wait for a report
    v.state = (v.state & sensorlink::kStateNotObeyed) | (reply.state & fromUnit);
    heardNow(v, nowMs);
  }
  // The motor was given an order, by whomever. What it did before proves nothing any more.
  void given(size_t motor) {
    views_[motor].sinceOrder = false;
    views_[motor].state &= ~sensorlink::kStateNotObeyed;
  }

  // ---------- What a button asks ----------

  // Fills in the reply to a genuine message of the button in this place. motor: the place of the unit
  // that the button is for, or kNoMotor. lately: that unit's reports still come.
  // give(motor, action) gives the order, and returns kNoReason or why it can't.
  template <class Give>
  sensorlink::UnitReply take(size_t button, const sensorlink::UnitOrder& ask, int motor, bool lately, const Orders& orders,
                             uint32_t nowMs, uint32_t random, Give give) {
    Desk& d = desks_[button];
    sensorlink::UnitReply reply;
    if (d.desk.take(ask, nowMs, random, reply)) {
      const bool start = ask.action == sensorlink::kStart;
      if (motor < 0) reply.why = sensorlink::kNoMotorChosen;
      // A start only when it is known how things stand, and never later. A stop is always tried.
      else if (start && !lately) reply.why = sensorlink::kMotorSilent;
      else reply.why = give(motor, ask.action);
      reply.result = reply.why ? sensorlink::kOrderRefused : sensorlink::kOrderTaken;
      d.motor = reply.why ? kNoMotor : motor;
      if (!reply.why) d.number = orders.status(motor).number;
      d.start = start;
      d.desk.done(reply);
    } else if (ask.action == sensorlink::kTell) {
      if (motor < 0) reply.why = sensorlink::kNoMotorChosen;
      else if (d.motor == motor) outcome(d, orders.status(motor), nowMs, reply);
    }
    // Always the state of now, also when an older reply is said again
    if (motor >= 0) reply.state = stateOf(motor, lately, orders.status(motor), nowMs);
    return reply;
  }

  // Whether the news of this motor is old enough to ask it again
  bool wantsNews(size_t motor, uint32_t nowMs) const {
    const View& v = views_[motor];
    return !v.sinceOrder || nowMs - v.atMs > LOOK_AFTER_MS;
  }

  // Asked all the time, so that news stays old when the clock starts again after seven weeks
  void tick(uint32_t nowMs) {
    for (View& v : views_) {
      if (v.fresh && nowMs - v.atMs > FRESH_MS) v.fresh = false;
    }
  }

  void forget(size_t place) {
    desks_[place] = Desk();
    views_[place] = View();
  }

 private:
  struct View {
    bool canTell = false;     // the unit has told whether its motor runs
    bool fresh = false;       // and not long ago
    bool sinceOrder = false;  // and after the last order
    uint8_t state = 0;
    uint32_t atMs = 0;
  };
  struct Desk {
    sensorlink::OrderDesk desk;
    int motor = kNoMotor;  // of its last order that was passed on
    uint32_t number = 0;   // of that order, see OrderStatus
    bool start = false;
  };

  static void heardNow(View& v, uint32_t nowMs) {
    v.fresh = v.sinceOrder = true;
    v.atMs = nowMs;
  }

  uint8_t stateOf(size_t motor, bool lately, const OrderStatus& order, uint32_t nowMs) const {
    const View& v = views_[motor];
    const bool fresh = v.canTell && v.fresh && nowMs - v.atMs <= FRESH_MS;
    uint8_t state = 0;
    if (v.canTell && (lately || fresh)) state = v.state | sensorlink::kStateKnown;
    if (fresh && v.sinceOrder) state |= sensorlink::kStateHeard;
    if (order.state == OrderStatus::kSending) state |= sensorlink::kStateOnItsWay;
    return state;
  }

  // What became of the button's last order
  static void outcome(const Desk& d, const OrderStatus& order, uint32_t nowMs, sensorlink::UnitReply& reply) {
    if (order.number != d.number) {
      // Somebody else gave a later one. A stop puts an end to this button's start.
      if (d.start && order.action == sensorlink::kStop) reply.why = sensorlink::kStillStopping;
    } else if (order.state == OrderStatus::kRefused) {
      reply.why = order.why ? order.why : static_cast<uint8_t>(sensorlink::kCannotDoThat);
      const uint32_t since = (nowMs - order.changedAtMs) / 1000;
      reply.waitS = order.waitS > since ? order.waitS - since : 0;
    } else if (order.state == OrderStatus::kNoAnswer) {
      reply.why = sensorlink::kMotorNoAnswer;
    }
  }

  View views_[MAX_SENSORS];
  Desk desks_[MAX_SENSORS];
};
