// What the receiver keeps about each motor unit beside its readings: its automatic rule, and what
// Boodskap may ask of it.
#pragma once
#include <Arduino.h>
#include <Preferences.h>

#include "config.h"
#include "rules.h"

struct MotorPlace {
  enum Cloud : uint8_t { kNothing, kStopOnly, kStartAndStop };
  SavedRule rule = {};
  RuleKeeper keeper;
  uint8_t cloud = kNothing;  // which orders from Boodskap are obeyed
  String cloudCommand;       // the command from Boodskap that is on its way to the unit, or empty
};

class Motors {
 public:
  static constexpr size_t MOST_WITH_CLOUD = 4;  // each is asked for every few seconds, one after the other

  void begin() {
    if (!store_.begin("motors", false, "sensors")) store_.begin("motors", false);  // see Sensors::begin()
    for (size_t i = 0; i < MAX_SENSORS; i++) {
      MotorPlace& m = all_[i];
      SavedRule rule;
      if (store_.isKey(key("r", i).c_str()) && store_.getBytes(key("r", i).c_str(), &rule, sizeof(rule)) == sizeof(rule) && rule.version == SAVED_RULE_VERSION) m.rule = rule;
      if (store_.isKey(key("c", i).c_str())) m.cloud = store_.getUChar(key("c", i).c_str());
    }
  }
  MotorPlace& operator[](size_t i) { return all_[i]; }

  bool saveRule(size_t i) {
    all_[i].rule.version = SAVED_RULE_VERSION;
    return store_.putBytes(key("r", i).c_str(), &all_[i].rule, sizeof(SavedRule)) == sizeof(SavedRule);
  }
  // Holds the rule after a person's stop, or lets it go on.
  void hold(size_t i, bool held) {
    if (!all_[i].rule.on || all_[i].rule.held == held) return;
    all_[i].rule.held = held;
    saveRule(i);
  }
  bool saveCloud(size_t i, uint8_t cloud) {
    if (all_[i].cloud == cloud) return true;
    all_[i].cloud = cloud;
    return store_.putUChar(key("c", i).c_str(), cloud) == 1;
  }
  size_t withCloud() const {
    size_t n = 0;
    for (const MotorPlace& m : all_) n += m.cloud != MotorPlace::kNothing;
    return n;
  }
  void forget(size_t i) {
    for (const char* what : {"r", "c"}) {
      if (store_.isKey(key(what, i).c_str())) store_.remove(key(what, i).c_str());
    }
    all_[i] = MotorPlace();
  }

 private:
  static String key(const char* what, size_t i) { return String(what) + i; }
  Preferences store_;
  MotorPlace all_[MAX_SENSORS];
};
