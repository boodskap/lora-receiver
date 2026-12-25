// Buzzer and warning light of the receiver board. They tell about sensors whose value means trouble.
// Without that board nothing is connected to the two pins, and this does nothing.
#pragma once
#include <stdint.h>

class Warner {
 public:
  bool buzzer = false, light = false;  // what the pins should do now

  // troubled has one bit for each sensor's place.
  void update(uint32_t troubled, uint32_t nowMs) {
    const uint32_t before = troubled_;
    troubled_ = troubled;
    silenced_ &= troubled;  // trouble that ends and comes back beeps again
    if (troubled & ~before) startedAt_ = nowMs;
    light = troubled != 0;
    buzzer = false;
    if (!(troubled & ~silenced_)) return;
    // Three short beeps every 10 seconds, and after 5 minutes every minute
    const uint32_t since = nowMs - startedAt_;
    if (since > LOUD_MS) calm_ = true;
    if (troubled & ~before) calm_ = false;
    const uint32_t part = since % (calm_ ? 60000 : 10000);
    buzzer = part < 900 && part % 300 < 150;
  }

  // Until another sensor is in trouble
  void silence() { silenced_ = troubled_; }

 private:
  static constexpr uint32_t LOUD_MS = 5 * 60 * 1000;
  uint32_t troubled_ = 0, silenced_ = 0, startedAt_ = 0;
  bool calm_ = false;
};
