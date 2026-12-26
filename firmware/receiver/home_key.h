// Which key a sensor speaks with. The receiver makes a key for this home, which people type into their
// sensors over USB, so that nobody has to change a program. Until then a sensor speaks with LINK_KEY.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "sensor_link.h"
#include "sensors.h"

struct LinkKeys {
  const uint8_t (&home)[16];
  const uint8_t (&shared)[16];  // LINK_KEY
  bool homeOnly;                                  // take no new sensor that speaks with the shared one
};

enum class Heard {
  kNothing,    // not from one of our sensors, or damaged
  kWithHome,
  kWithShared,
  kFellBack,   // from a sensor that has the home key, but with the shared one: wiped, or not real
  kStranger,   // a new sensor with the shared key, and only the home key counts
};

// For all sensors except units with a key of their own. known: the sensor with the number in the
// message, or null.
inline Heard hearReport(const uint8_t* data, size_t size, const Sensor* known, const LinkKeys& keys, sensorlink::Report& report) {
  if (sensorlink::decode(data, size, keys.home, report)) return Heard::kWithHome;
  if (!sensorlink::decode(data, size, keys.shared, report)) return Heard::kNothing;
  if (known && known->usesHome) return Heard::kFellBack;
  return !known && keys.homeOnly ? Heard::kStranger : Heard::kWithShared;
}
