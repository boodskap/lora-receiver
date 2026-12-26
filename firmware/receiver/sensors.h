// The sensors this receiver knows: what is kept about them, their last report and their history.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <esp_timer.h>

#include "config.h"
#include "product_guide.h"
#include "sensor_link.h"

using SettingItems = sensorlink::Items<sensorlink::kMaxSettings>;

// What is kept when the power goes. id 0 means that the place is free.
struct SavedSensor {
  uint8_t version;
  uint16_t id;
  uint16_t product;
  uint8_t mainCode;                // the value that the display, the chart and the limits are about
  char name[33];
  bool warnBelow, warnAbove;       // on the main value
  float lowLimit, highLimit;
  SettingItems wanted;             // settings on their way to the sensor
};
constexpr uint8_t SAVED_SENSOR_VERSION = 1;
constexpr size_t MAX_TOKEN = 256;
constexpr size_t HISTORY = 144;  // a day of 10-minute reports
constexpr uint8_t SETTINGS_TRIES = 5;
constexpr uint32_t USUAL_PERIOD_S = 3600;  // for a sensor that has not told its settings yet

inline float asNumber(const sensorlink::Item& item) {
  const sensorlink::ValueKind* k = sensorlink::valueKind(item.code);
  float v = item.value;
  for (int d = k ? k->decimals : 0; d > 0; d--) v /= 10;
  return v;
}

struct Sensor {
  SavedSensor saved = {};
  bool usesHome = false;       // it has the home key, and is not believed with another one any more
  bool fellBack = false;       // since then something spoke in its name with the shared key
  bool hasKey = false;         // it speaks only with its own key, and may be given orders
  uint8_t key[16] = {};
  String thingToken;           // this sensor's Thing token in Boodskap, or empty
  sensorlink::Report latest;
  SettingItems settings;       // as the sensor last told them
  bool heard = false;
  int64_t heardAtUs = 0;       // millis() starts again after 49 days: a silent sensor would look fresh
  float rssiDbm = 0, snrDb = 0;
  uint32_t lastSequence = 0;   // the newest one accepted, also from before a restart
  uint32_t savedSequence = 0;
  uint16_t refused = 0;        // genuine but old messages: a replay, or a sensor that was wiped
  uint8_t settingsSent = 0;    // reports answered with the wanted settings
  bool settingsRefused = false;
  bool wantLorawan = false;    // ask the sensor to move to a LoRaWAN gateway
  bool askedLorawan = false;   // kept when the power goes
  bool keptAsked = false;
  uint32_t keptPeriodS = 0;    // the time between its reports, from before a restart
  uint16_t askedInRestart = 0;
  float history[HISTORY] = {};
  size_t historyCount = 0, historyNext = 0;

  bool used() const { return saved.id != 0; }
  uint32_t ageSeconds() const { return (esp_timer_get_time() - heardAtUs) / 1000000; }
  const sensorlink::Item* mainValue() const { return heard ? latest.values.find(saved.mainCode) : nullptr; }
  bool isLow() const { return saved.warnBelow && mainValue() && asNumber(*mainValue()) < saved.lowLimit; }
  bool isHigh() const { return saved.warnAbove && mainValue() && asNumber(*mainValue()) > saved.highLimit; }
  // A value that means trouble, such as a leak, whether it is the main one or not
  const sensorlink::Item* alarm() const {
    for (size_t i = 0; heard && i < latest.values.count; i++) {
      const sensorlink::ValueKind* k = sensorlink::valueKind(latest.values.list[i].code);
      if (k && k->alarm && latest.values.list[i].value) return &latest.values.list[i];
    }
    return nullptr;
  }
  // What people call one of its values, or null for none
  const char* nameOf(const sensorlink::Item* value) const {
    return value ? guide::reading(saved.product, latest, value - latest.values.list) : nullptr;
  }
  bool isStale() const {
    // Until the sensor has told its settings, and while it saves its battery: an hour. A motor unit saves
    // nothing while its supply is there.
    uint32_t period = settings.get(sensorlink::kPeriodS, keptPeriodS ? keptPeriodS : USUAL_PERIOD_S);
    const bool saves = (latest.flags & sensorlink::kBatteryLow) && !(takesOrders() && latest.values.get(sensorlink::kMainsOn, 0));
    if (saves && period < USUAL_PERIOD_S) period = USUAL_PERIOD_S;
    return heard && ageSeconds() > period * 3 + 60;
  }
  // A motor unit. A button has a key of its own as well, but it gives orders
  bool takesOrders() const { return hasKey && saved.product != sensorlink::kMotorButtonProduct; }
  // A unit with a key is added before it is known what it is. Its first name goes along with that.
  void becomes(uint16_t product) {
    char first[sizeof(saved.name)];
    snprintf(first, sizeof(first), "%s %04X", sensorlink::productName(saved.product), saved.id);
    if (!strcmp(saved.name, first)) snprintf(saved.name, sizeof(saved.name), "%s %04X", sensorlink::productName(product), saved.id);
    saved.product = product;
  }
  // Only speaks when somebody uses it, or travels out of reach, so silence means nothing.
  bool comesAndGoes() const {
    switch (saved.product) {
      case sensorlink::kRangeProduct:
      case sensorlink::kPulseProduct:
      case sensorlink::kShipmentProduct:
      case sensorlink::kVehicleHealthProduct:
      case sensorlink::kTyreProduct: return true;
      default: return false;
    }
  }
  // Silent for so long that somebody should look at it. A sensor that has not been heard since the
  // receiver started gets three hours, or more if it reports seldom. Not the ones that were sent to
  // a LoRaWAN gateway, and not the ones that come and go.
  bool isMissing() const {
    if (!used() || askedLorawan || comesAndGoes()) return false;
    if (heard) return isStale();
    const uint32_t period = keptPeriodS > USUAL_PERIOD_S ? keptPeriodS : USUAL_PERIOD_S;
    return esp_timer_get_time() / 1000000 > static_cast<int64_t>(period) * 3 + 60;
  }
  // Whether people count on it to call for help or to tell of danger. Its silence beeps as well.
  bool looksAfterPeople() const {
    switch (saved.product) {
      case sensorlink::kGasLeakProduct:
      case sensorlink::kSmokeProduct:
      case sensorlink::kCoProduct:
      case sensorlink::kGasCellProduct:
      case sensorlink::kFallProduct:
      case sensorlink::kCallProduct:
      case sensorlink::kLeakProduct:
      case sensorlink::kFloodProduct: return true;
      default: return false;
    }
  }

  // The first value of a report is the main one. A sensor leaves it out when it could not measure
  // it, and then the next best value must not take its place. Returns true if it changed.
  bool chooseMain() {
    if (!latest.values.count) return false;
    const uint8_t first = latest.values.list[0].code;
    if (first == saved.mainCode || (saved.mainCode && !latest.values.find(saved.mainCode))) return false;
    saved.mainCode = first;
    historyCount = historyNext = 0;
    return true;
  }

  void remember() {
    if (!mainValue()) return;
    history[historyNext] = asNumber(*mainValue());
    historyNext = (historyNext + 1) % HISTORY;
    if (historyCount < HISTORY) historyCount++;
  }

  // The sensor told its settings. Returns true if what is kept changed.
  bool learn(const SettingItems& told) {
    settings = told;
    SettingItems open;
    for (size_t i = 0; i < saved.wanted.count; i++) {
      const sensorlink::Item& w = saved.wanted.list[i];
      const sensorlink::Item* has = told.find(w.code);
      if (has && has->value != w.value) open.add(w.code, w.value);
    }
    // A sensor that keeps saying no is not asked for ever.
    if (open.count && settingsSent >= SETTINGS_TRIES) {
      open.count = 0;
      settingsRefused = true;
    }
    const bool changed = open.count != saved.wanted.count;
    saved.wanted = open;
    return changed;
  }
};

class Sensors {
 public:
  void begin() {
    // A part of the flash of its own, because the usual one is too small for so many. If the program was
    // loaded without it, the usual one has to do.
    ownPart_ = store_.begin("sensors", false, "sensors");
    if (!ownPart_) store_.begin("sensors", false);
    for (size_t i = 0; i < MAX_SENSORS; i++) {
      Sensor& s = all_[i];
      // Asking for a key that is not there writes an error to the log each time.
      if (!store_.isKey(key("s", i).c_str())) continue;
      SavedSensor saved;
      if (store_.getBytes(key("s", i).c_str(), &saved, sizeof(saved)) != sizeof(saved) || saved.version != SAVED_SENSOR_VERSION) continue;
      saved.name[sizeof(saved.name) - 1] = 0;
      s.saved = saved;
      if (store_.isKey(key("t", i).c_str())) s.thingToken = store_.getString(key("t", i).c_str());
      s.hasKey = store_.isKey(key("k", i).c_str()) && store_.getBytes(key("k", i).c_str(), s.key, sizeof(s.key)) == sizeof(s.key);
      if (store_.isKey(key("n", i).c_str())) s.lastSequence = s.savedSequence = store_.getULong(key("n", i).c_str());
      if (store_.isKey(key("p", i).c_str())) s.keptPeriodS = store_.getULong(key("p", i).c_str());
      s.usesHome = store_.isKey(key("h", i).c_str());
      s.askedLorawan = s.keptAsked = store_.isKey(key("g", i).c_str());
    }
  }

  Sensor& operator[](size_t i) { return all_[i]; }

  int find(uint16_t id) const {
    for (size_t i = 0; i < MAX_SENSORS; i++) {
      if (id != 0 && all_[i].saved.id == id) return i;
    }
    return -1;
  }

  // Whether the flash has the room for MAX_SENSORS
  bool hasRoom() const { return ownPart_; }

  size_t count() const {
    size_t n = 0;
    for (const Sensor& s : all_) n += s.used();
    return n;
  }

  // Makes a place for a sensor heard for the first time. Returns -1 when there is none left.
  int add(uint16_t id, uint16_t product) {
    for (size_t i = 0; i < MAX_SENSORS; i++) {
      if (all_[i].used()) continue;
      all_[i] = Sensor();
      SavedSensor& s = all_[i].saved;
      s.version = SAVED_SENSOR_VERSION;
      s.id = id;
      s.product = product;
      snprintf(s.name, sizeof(s.name), "%s %04X", sensorlink::productName(product), id);
      save(i);
      return i;
    }
    return -1;
  }

  bool save(size_t i) { return store_.putBytes(key("s", i).c_str(), &all_[i].saved, sizeof(SavedSensor)) == sizeof(SavedSensor); }

  bool saveToken(size_t i, const String& token) {
    if (token == all_[i].thingToken) return true;
    all_[i].thingToken = token;
    return token.isEmpty() ? store_.remove(key("t", i).c_str()) : store_.putString(key("t", i).c_str(), token) == token.length();
  }

  // It spoke with the home key. From now on the shared one does not count for it.
  void saveHome(size_t i) {
    all_[i].usesHome = true;
    store_.putULong(key("h", i).c_str(), 1);
  }

  size_t withHome() const {
    size_t n = 0;
    for (const Sensor& s : all_) n += s.used() && s.usesHome;
    return n;
  }

  // From now on only messages with this key count for this unit.
  bool saveKey(size_t i, const uint8_t (&unitKey)[16]) {
    Sensor& s = all_[i];
    if (store_.putBytes(key("k", i).c_str(), unitKey, sizeof(unitKey)) != sizeof(unitKey)) return false;
    memcpy(s.key, unitKey, sizeof(s.key));
    s.hasKey = true;
    return true;
  }

  void forget(size_t i) {
    for (const char* what : {"s", "t", "n", "p", "g", "k", "h"}) {
      if (store_.isKey(key(what, i).c_str())) store_.remove(key(what, i).c_str());
    }
    all_[i] = Sensor();
  }

  // Keeps the newest sequence number, but not every time, to spare the flash.
  void accept(size_t i, uint32_t sequence) {
    Sensor& s = all_[i];
    s.lastSequence = sequence;
    if (s.savedSequence != 0 && sequence - s.savedSequence < 32) return;
    s.savedSequence = sequence;
    store_.putULong(key("n", i).c_str(), sequence);
  }

  // Keeps what is needed to notice after a restart that a sensor is silent: how often it reports,
  // and whether it was sent to a gateway. Writes only what changed.
  void keepHabits(size_t i) {
    Sensor& s = all_[i];
    const uint32_t period = s.settings.get(sensorlink::kPeriodS, s.keptPeriodS);
    if (period != s.keptPeriodS) {
      s.keptPeriodS = period;
      store_.putULong(key("p", i).c_str(), period);
    }
    if (s.askedLorawan != s.keptAsked) {
      s.keptAsked = s.askedLorawan;
      if (s.askedLorawan) store_.putULong(key("g", i).c_str(), 1);
      else store_.remove(key("g", i).c_str());
    }
  }

 private:
  static String key(const char* what, size_t i) { return String(what) + i; }
  Preferences store_;
  bool ownPart_ = false;
  Sensor all_[MAX_SENSORS];
};
