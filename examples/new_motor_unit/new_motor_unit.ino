// Starting point for a unit that obeys orders from the receiver, on a Seeed XIAO nRF52840 with a
// Wio-SX1262 radio. As it is, it only switches its own green light, so orders can be tried on the
// table without any motor. It shows how the parts fit together and is NOT a motor control: a real one
// needs the circuit, the proof that the motor runs, and the protection described in its own repository.
//
//   1. Load it, open the serial port, type "key", and enter both numbers on the receiver's page.
//   2. Close the serial port. The unit starts again and reports.
//   3. Press Start or Stop on the page.
#include "order_node.h"

bool on = false;
uint32_t changedAt = 0, heardAt = 0;
bool everOn = false, news = false;

void switchTo(bool wanted) {
  if (on == wanted) return;
  on = wanted;
  news = true;
  changedAt = millis();
  everOn |= on;
  digitalWrite(LED_GREEN, on ? LOW : HIGH);
}

void prepareSensor() {}  // off after every start

uint32_t restLeftS() {
  const uint32_t rested = (millis() - changedAt) / 1000, wanted = setting(sensorlink::kRestS);
  return !on && everOn && rested < wanted ? wanted - rested : 0;
}

void obeyOrder(const sensorlink::UnitOrder& order, sensorlink::UnitReply& reply) {
  if (order.action == sensorlink::kStart) {
    reply.waitS = restLeftS();
    if (on) reply.why = sensorlink::kAlreadyRunning;
    else if (reply.waitS) reply.why = sensorlink::kResting;
    if (on || reply.waitS) return;  // kOrderRefused is filled in already
  }
  switchTo(order.action == sensorlink::kStart);
  reply.result = sensorlink::kOrderTaken;
  reply.why = sensorlink::kNoReason;
}

uint8_t unitState() { return (on ? sensorlink::kStateRunning : 0) | sensorlink::kStateRemote; }

void measure(sensorlink::Report& report, float) {
  report.values.add(sensorlink::kRunning, on);
  report.values.add(sensorlink::kRemoteAllowed, true);
  news = false;
}

bool reportNow() {
  // Without a word from the receiver for too long, it stops.
  const uint32_t most = setting(sensorlink::kLinkLossMin);
  if (on && most && millis() - heardAt > most * 60000UL) switchTo(false);
  return news;
}

void reported(bool delivered) {
  if (delivered) heardAt = millis();
}

void setup() { beginNode(); }
void loop() { runNode(); }
