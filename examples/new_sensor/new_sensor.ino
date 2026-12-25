// Starting point for a new sensor product on a Seeed XIAO nRF52840 with a Wio-SX1262 radio.
// As it is, it reports the temperature of its own chip, so it needs no other part.
//
// To make a product of it:
//   1. config.h: give it a name and the settings it needs, and your own LINK_KEY.
//   2. prepareSensor(): set up the pins of your sensor.
//   3. measure(): read your sensor and add what it says, with a code from sensor_link.h.
// The receiver shows and passes on whatever arrives. It does not have to be changed.
#include "sensor_node.h"

void prepareSensor() {}

void measure(sensorlink::Report& report, float chipC) {
  // One decimal, so 21.5 °C is sent as 215.
  report.values.add(sensorlink::kTemperature, lroundf(chipC * 10) + setting(sensorlink::kOffset));
}

void setup() { beginNode(); }
void loop() { runNode(); }
