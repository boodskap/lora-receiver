// For units that obey orders from the receiver, such as motor units. Goes with sensor_node.h, and is
// the same in all of them. It keeps the unit's own key, listens between the reports, and checks
// that an order is genuine and not an old one. Whether the motor may start is up to the product.
// Needs in config.h: a SLEEP_STEP_MS of 20 or less, and a supply that never sleeps.
#pragma once
#include "order_link.h"
#include "sensor_node.h"

// ---------- What the product's sketch has to give ----------

// Does an order, or refuses it. Fill in reply.result (kOrderTaken or kOrderRefused), reply.why and
// reply.waitS. Must return within some milliseconds: start or stop here, and prove it later. Never
// refuse a stop. The same order comes only once, however often it is repeated on the air.
void obeyOrder(const sensorlink::UnitOrder& order, sensorlink::UnitReply& reply);
// StateFlags as of now
uint8_t unitState();

// ---------- The unit's own key ----------

struct SavedKey {
  uint8_t key[sensorlink::kKeySize];
  uint32_t check;
};
constexpr const char* KEY_FILE = "/unitkey";
uint8_t unitKey[sensorlink::kKeySize];
bool unitKeyReady = false;

// 32 bits from the chip's noise source, which nobody can guess. Not with Bluetooth on.
uint32_t trueRandom() {
  NRF_RNG->CONFIG = RNG_CONFIG_DERCEN_Msk;  // evens out ones and zeros
  NRF_RNG->EVENTS_VALRDY = 0;
  NRF_RNG->TASKS_START = 1;
  uint32_t v = 0;
  for (int i = 0; i < 4; i++) {
    while (!NRF_RNG->EVENTS_VALRDY) {}
    NRF_RNG->EVENTS_VALRDY = 0;
    v = v << 8 | (NRF_RNG->VALUE & 0xFF);
  }
  NRF_RNG->TASKS_STOP = 1;
  return v;
}

uint32_t checkOfKey(const uint8_t key[16]) {
  const uint8_t what[] = {'u', 'n', 'i', 't'};
  return static_cast<uint32_t>(sensorlink::siphash24(key, what, sizeof(what)));
}

bool makeUnitKey() {
  SavedKey saved;
  for (size_t i = 0; i < sizeof(saved.key); i += 4) {
    const uint32_t v = trueRandom();
    memcpy(saved.key + i, &v, 4);
  }
  saved.check = checkOfKey(saved.key);
  if (!writeFile(KEY_FILE, &saved, sizeof(saved))) return false;
  memcpy(unitKey, saved.key, sizeof(unitKey));
  return true;
}

// Each unit makes its key at its first start. It never leaves the unit by radio.
const uint8_t* ownKey() {
  if (unitKeyReady) return unitKey;
  SavedKey saved;
  if (readFile(KEY_FILE, &saved, sizeof(saved)) && saved.check == checkOfKey(saved.key)) {
    memcpy(unitKey, saved.key, sizeof(unitKey));
  } else if (!makeUnitKey()) {
    // The flash failed. A key that nobody knows, so that the unit obeys nobody
    for (size_t i = 0; i < sizeof(unitKey); i += 4) {
      const uint32_t v = trueRandom();
      memcpy(unitKey + i, &v, 4);
    }
    LOG("The key could not be kept in the flash\n");
  }
  unitKeyReady = true;
  return unitKey;
}

void showUnitKey() {
  const uint8_t* key = ownKey();
  Serial.printf("On the receiver's page, under \"Add a motor unit\":\nnumber    %u\nkey       ", settings.nodeId);
  for (size_t i = 0; i < sensorlink::kKeySize; i++) Serial.printf("%02X", key[i]);
  Serial.println();
}

bool obeyToo(const char* word, char* value) {
  if (!strcmp(word, "key")) {
    showUnitKey();
    return true;
  }
  if (!strcmp(word, "newkey") && !strcmp(value, "yes")) {
    if (!makeUnitKey()) return false;
    showUnitKey();
    return true;
  }
  return false;
}

void helpToo() {
  Serial.println("key                  the number and the key for the receiver's page");
  Serial.println("newkey yes           make a new key. The receiver needs it again");
}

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
