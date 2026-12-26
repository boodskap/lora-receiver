// For units that obey orders from the receiver, such as motor units. Goes with sensor_node.h, and is
// the same in all of them. It listens between the reports, and checks that an order is genuine and not
// an old one. Whether the motor may start is up to the product.
// Needs in config.h: a SLEEP_STEP_MS of 20 or less, and a supply that never sleeps.
#pragma once
#include "own_key.h"

// ---------- What the product's sketch has to give ----------

// Does an order, or refuses it. Fill in reply.result (kOrderTaken or kOrderRefused), reply.why and
// reply.waitS. Must return within some milliseconds: start or stop here, and prove it later. Never
// refuse a stop. The same order comes only once, however often it is repeated on the air.
void obeyOrder(const sensorlink::UnitOrder& order, sensorlink::UnitReply& reply);
// StateFlags as of now
uint8_t unitState();

// ---------- Listening for orders ----------

sensorlink::OrderDesk orderDesk;
volatile bool orderWaiting = false;
bool listening = false;

void onOrder() { orderWaiting = true; }

void listenForOrders() {
  orderWaiting = false;
  radio.setDio1Action(onOrder);
  listening = radio.startReceive() == RADIOLIB_ERR_NONE;
}

void handleOrder() {
  uint8_t in[sensorlink::kMaxOrderSize], out[sensorlink::kReplySize];
  const size_t size = radio.getPacketLength();
  sensorlink::UnitOrder order;
  if (size == 0 || size > sizeof(in) || radio.readData(in, size) != RADIOLIB_ERR_NONE) return;
  if (sensorlink::claimedNode(in, size) != settings.nodeId || !sensorlink::decode(in, size, ownKey(), order)) return;
  sensorlink::UnitReply reply;
  const bool doIt = orderDesk.take(order, millis(), trueRandom(), reply);
  if (doIt) {
    reply.result = sensorlink::kOrderRefused;
    reply.why = sensorlink::kCannotDoThat;
    obeyOrder(order, reply);
  }
  // Always the state of now, also when an older reply is said again
  reply.state = unitState();
  if (doIt) orderDesk.done(reply);
  const size_t length = sensorlink::encode(reply, ownKey(), out);
  delay(40);  // the receiver needs a moment to start listening
  radio.setOutputPower(powerDbm);
  radio.transmit(out, length);
}

void whileWaiting(bool first) {
  static uint32_t triedAt = 0;
  if (settings.link != kHomeReceiver || !radioReady) return;  // orders come only by way of the home receiver
  if (first) listening = false;
  if (orderWaiting && listening) {
    handleOrder();
    listening = false;
    triedAt = 0;
  }
  // The radio is told to listen again after each message, and every minute in case it stopped.
  if (listening ? millis() - triedAt > 60000UL : first || triedAt == 0 || millis() - triedAt > 1000UL) {
    listenForOrders();
    triedAt = millis();
  }
}
