// Buzzer and warning light of the receiver board. They tell about sensors whose value means trouble,
// and about sensors that have gone silent.
// Without that board nothing is connected to the two pins, and this does nothing.
#pragma once
#include <stdint.h>

class Warner {
 public:
  bool buzzer = false, light = false;  // what the pins should do now

  // What to beep about, with one bit for each sensor's place. Trouble and silence are kept apart, so a
  // leak that was silenced beeps again when the leak sensor stops reporting.
  struct Bits {
    uint64_t trouble = 0, silence = 0;
    bool any() const { return trouble || silence; }
    Bits without(const Bits& b) const { return {trouble & ~b.trouble, silence & ~b.silence}; }
    Bits both(const Bits& b) const { return {trouble & b.trouble, silence & b.silence}; }
  };

  // lightOnly: something else is wrong that is not worth a noise.
  void update(const Bits& now, bool lightOnly, uint32_t nowMs) {
    const bool more = now.without(now_).any();
    now_ = now;
    silenced_ = silenced_.both(now);  // trouble that ends and comes back beeps again
    if (more) startedAt_ = nowMs;
    light = now.any() || lightOnly;
    buzzer = false;
    if (!now.without(silenced_).any()) return;
    // Three short beeps every 10 seconds, and after 5 minutes every minute
    const uint32_t since = nowMs - startedAt_;
    if (since > LOUD_MS) calm_ = true;
    if (more) calm_ = false;
    const uint32_t part = since % (calm_ ? 60000 : 10000);
    buzzer = part < 900 && part % 300 < 150;
  }

  // Until there is other trouble
  void silence() { silenced_ = now_; }

 private:
  static constexpr uint32_t LOUD_MS = 5 * 60 * 1000;
  Bits now_, silenced_;
  uint32_t startedAt_ = 0;
  bool calm_ = false;
};
