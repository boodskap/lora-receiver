// What Boodskap asks a motor to do: reads its commands, does none twice, and tells how old each may be.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// What a command from a Board means.
struct CloudWish {
  enum What : uint8_t { kNothing, kStart, kStop };
  What what = kNothing;
  bool hasSpeed = false, hasDirection = false;
  int16_t speed = 0;     // in 1/10 %
  int8_t direction = 0;  // 1 forward, -1 backward

  // "start" and "stop" are buttons, "motor" is a switch. "start" may carry a speed in percent, or
  // "forward" or "backward". Anything that is not clear does nothing.
  static CloudWish read(const char* name, const char* value) {
    CloudWish w;
    const bool on = !strcmp(value, "true"), off = !strcmp(value, "false");
    if (!strcmp(name, "stop")) w.what = off ? kNothing : kStop;
    else if (!strcmp(name, "motor")) w.what = on ? kStart : off ? kStop : kNothing;
    else if (!strcmp(name, "start")) {
      if (on || !*value) {
        w.what = kStart;
      } else if (!strcmp(value, "forward") || !strcmp(value, "backward")) {
        w.what = kStart;
        w.hasDirection = true;
        w.direction = *value == 'f' ? 1 : -1;
      } else {
        char* end;
        const float percent = strtof(value, &end);
        if (*end || !isfinite(percent) || percent < 0 || percent > 100) return w;
        w.what = kStart;
        w.hasSpeed = true;
        w.speed = static_cast<int16_t>(lroundf(percent * 10));
      }
    }
    return w;
  }
};

// Keeps watch over the commands of one Thing. Boodskap keeps a command for an hour while nobody asks
// for it, and hands it out again until it is told that it was done. Its answer does not say when
// somebody pressed. But once an answer brought nothing new, no older command is left over there, so
// whatever comes later was pressed after that asking.
class CommandWatch {
 public:
  static constexpr size_t REMEMBERED = 64;
  static constexpr size_t MOST_AT_ONCE = 8;

  // An answer came. askedAtMs: when it was asked for. commands: how many are in it. After this, ask
  // about each of them with isNew().
  void answered(uint32_t askedAtMs, size_t commands) {
    if (any_ && !broughtNew_) {
      known_ = true;
      since_ = lastAskedAt_;
    }
    any_ = true;
    lastAskedAt_ = askedAtMs;
    broughtNew_ = false;
    // A long answer may be only the first part of what waits there, so more old ones may follow.
    if (commands > MOST_AT_ONCE) {
      known_ = false;
      broughtNew_ = true;
    }
  }
  // Whether this command has not been seen yet. One that is handed out again and again stays remembered.
  bool isNew(const char* id) {
    const uint64_t mark = markOf(id);
    size_t at = 0;
    while (at < REMEMBERED - 1 && seen_[at] != mark) at++;
    const bool isNew = seen_[at] != mark;
    broughtNew_ |= isNew;
    memmove(seen_ + 1, seen_, at * sizeof(seen_[0]));  // the newest is first, the oldest falls out
    seen_[0] = mark;
    return isNew;
  }
  // Whether it is known since when a command of this answer can have waited, and since when.
  bool ageKnown() const { return known_; }
  uint32_t sinceMs() const { return since_; }

 private:
  static uint64_t markOf(const char* id) {
    uint64_t h = 0xCBF29CE484222325ULL;
    for (; *id; id++) h = (h ^ static_cast<uint8_t>(*id)) * 0x100000001B3ULL;
    return h ? h : 1;
  }
  uint64_t seen_[REMEMBERED] = {};
  uint32_t lastAskedAt_ = 0, since_ = 0;
  bool any_ = false, broughtNew_ = false, known_ = false;
};
