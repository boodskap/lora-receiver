// Rules that run a motor by what a sensor says, such as a pump by the level in a tank.
#pragma once
#include <math.h>
#include <stdint.h>

// What is kept when the power goes, for each motor unit.
struct SavedRule {
  uint8_t version;
  bool on;
  bool held;         // a person pressed Stop: no start until a person presses Start or Continue
  uint8_t code;      // the reading that counts
  uint16_t source;   // the sensor's number
  // Filling a tank: starts at 30 or less, stops at 90 or more. Emptying a pit: the other way round,
  // with startAt above stopAt.
  float startAt, stopAt;
};
constexpr uint8_t SAVED_RULE_VERSION = 1;

inline bool ruleMakesSense(float startAt, float stopAt) { return isfinite(startAt) && isfinite(stopAt) && startAt != stopAt; }

class RuleKeeper {
 public:
  enum Do { kNothing, kDoStart, kDoStop };
  static constexpr uint32_t OLDEST_MS = 30 * 60 * 1000;     // no reading is trusted for longer
  static constexpr uint32_t START_AGAIN_MS = 150 * 1000;    // longer than a motor may take to prove a start
  static constexpr uint32_t STOP_AGAIN_MS = 60 * 1000;
  static constexpr uint32_t PERSON_MS = 180 * 1000;
  static constexpr uint8_t STOPS_TO_A_SILENT_ONE = 10;

  struct Motor {
    bool fresh;     // heard lately
    bool running;   // as it last said
    bool trouble;   // an alarm, or remote control not allowed
    bool ordering;  // an order is on its way
  };

  // The sensor reported. has: with the reading that counts. periodMs: the time between its reports.
  void report(bool has, float value, uint32_t periodMs, uint32_t nowMs) {
    const uint32_t two = periodMs >= OLDEST_MS / 2 ? OLDEST_MS : periodMs * 2 + 60 * 1000;
    goodForMs_ = two > OLDEST_MS ? OLDEST_MS : two;
    if (!has || !isfinite(value)) return;
    value_ = value;
    seenAt_ = nowMs;
    seen_ = news_ = true;
  }

  // A person, on the page or with a button, started the motor. Then a silent sensor does not stop it.
  void startedByPerson(uint32_t nowMs) {
    byPerson_ = true;
    personAt_ = nowMs;
  }

  // Whether the sensor says now that the motor has done its work.
  bool enough(const SavedRule& rule) const { return rule.on && seen_ && toStop(rule, rule.stopAt) >= 0; }

  // Asked about every second.
  Do look(const SavedRule& rule, const Motor& motor, uint32_t nowMs) {
    if (seen_ && nowMs - seenAt_ > goodForMs_) seen_ = false;
    if (!seen_ && !lost_) lostAt_ = nowMs;
    lost_ = !seen_;
    if (byPerson_ && !motor.running && motor.fresh && nowMs - personAt_ > PERSON_MS) byPerson_ = false;
    const bool news = news_;
    news_ = false;
    if (!rule.on) return kNothing;

    // After a restart of the receiver the sensor gets the usual time to report.
    const bool silent = lost_ && nowMs - lostAt_ > (everSeen_ ? 0 : goodForMs_);
    everSeen_ |= seen_;
    const bool full = enough(rule);
    if (motor.fresh) stopsToSilent_ = 0;
    if (motor.running && (full || (silent && !byPerson_))) {
      if (motor.ordering || (stopped_ && nowMs - stopAt_ < STOP_AGAIN_MS) || stopsToSilent_ >= STOPS_TO_A_SILENT_ONE) return kNothing;
      if (!motor.fresh) stopsToSilent_++;
      stopped_ = true;
      stopAt_ = nowMs;
      return kDoStop;
    }
    const bool needed = seen_ && news && toStop(rule, rule.startAt) <= 0;
    if (!needed || rule.held || !motor.fresh || motor.running || motor.trouble || motor.ordering) return kNothing;
    if (started_ && nowMs - startedAt_ < START_AGAIN_MS) return kNothing;
    started_ = true;
    startedAt_ = nowMs;
    byPerson_ = false;
    return kDoStart;
  }

 private:
  // Above 0 when the reading is past this limit on its way from startAt to stopAt, below 0 when it is short of it
  float toStop(const SavedRule& rule, float limit) const { return rule.stopAt > rule.startAt ? value_ - limit : limit - value_; }
  float value_ = 0;
  uint32_t seenAt_ = 0, goodForMs_ = OLDEST_MS, lostAt_ = 0, startedAt_ = 0, stopAt_ = 0, personAt_ = 0;
  bool seen_ = false, news_ = false, lost_ = false, everSeen_ = false, started_ = false, stopped_ = false, byPerson_ = false;
  uint8_t stopsToSilent_ = 0;
};
