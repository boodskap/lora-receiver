// A key of its own for a unit that gives or obeys orders. Goes with sensor_node.h, and is the same in
// all of them. The unit makes the key, and shows it only over USB.
#pragma once
#include "order_link.h"
#include "sensor_node.h"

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
