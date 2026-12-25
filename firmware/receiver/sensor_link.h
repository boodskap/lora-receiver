// The radio language between battery sensors and the home receiver, for every sensor product.
// The same file is in the receiver and in each sensor, and must stay the same in all of them.
// It uses no Arduino code, so it can also be tested on a computer. PROTOCOL.md explains it.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace sensorlink {

constexpr uint8_t kReportMagic = 0x53;
constexpr uint8_t kAnswerMagic = 0x41;
constexpr uint8_t kVersion = 1;
constexpr size_t kMaxValues = 12;
constexpr size_t kMaxSettings = 8;

// ---------- What can be measured and set ----------
// New products use these codes, and add a line when something is missing. Never change the
// meaning of a code that is in use. A receiver that does not know a code yet still shows it
// and passes it on, as "value_<code>".

struct ValueKind {
  uint8_t code;
  const char* name;      // in Boodskap and in the API: name + suffix
  const char* suffix;    // the unit, as Boodskap reads it
  const char* label;     // on the web page
  const char* unit;
  uint8_t decimals;      // the value travels as a whole number: 21.53 with 2 decimals is 2153
  bool yesNo;
  bool alarm;            // a yes means trouble: the receiver warns without any limit being set
};

static const ValueKind kValueKinds[] = {
    {1, "distance", "_mm", "Distance", "mm", 0, false, false},
    {2, "level", "_percent", "Level", "%", 1, false, false},
    {3, "volume", "_litres", "Volume", "litres", 0, false, false},
    {4, "temperature", "_c", "Temperature", "°C", 1, false, false},
    {5, "humidity", "_percent", "Humidity", "%", 1, false, false},
    {6, "air_pressure", "_hpa", "Air pressure", "hPa", 1, false, false},
    {7, "weight", "_kg", "Weight", "kg", 3, false, false},
    {8, "voltage", "_mv", "Voltage", "mV", 0, false, false},
    {9, "current", "_ma", "Current", "mA", 0, false, false},
    {10, "power", "_w", "Power", "W", 1, false, false},
    {11, "energy", "_kwh", "Energy", "kWh", 3, false, false},
    {12, "flow", "_lpm", "Flow", "litres/min", 2, false, false},
    {13, "count", "", "Count", "", 0, false, false},
    {14, "open", "", "Open", "", 0, true, false},
    {15, "leak", "", "Leak", "", 0, true, true},
    {16, "motion", "", "Motion", "", 0, true, false},
    {17, "running", "", "Running", "", 0, true, false},
    {18, "light", "_lux", "Light", "lux", 0, false, false},
    {19, "co2", "_ppm", "CO2", "ppm", 0, false, false},
    {20, "pm2_5", "", "PM2.5", "ug/m3", 1, false, false},
    {21, "soil_moisture", "_percent", "Soil moisture", "%", 1, false, false},
    {22, "ph", "", "pH", "", 2, false, false},
    {23, "dissolved_solids", "_ppm", "Dissolved solids", "ppm", 0, false, false},
    {24, "rain", "_mm", "Rain", "mm", 1, false, false},
    {25, "liquid_pressure", "_kpa", "Liquid pressure", "kPa", 1, false, false},
    {26, "running_dry", "", "Running dry", "", 0, true, true},
    {27, "left_on", "", "Left on", "", 0, true, true},
    {28, "run_time", "_min", "Run time", "minutes", 0, false, false},
    {29, "needs_water", "", "Needs water", "", 0, true, true},
    {30, "used_24h", "_litres", "Used in 24 hours", "litres", 0, false, false},
    {31, "total", "_litres", "Meter total", "litres", 0, false, false},
    {32, "days_left", "", "Days left", "days", 0, false, false},
    {33, "gas_left", "_kg", "Gas left", "kg", 3, false, false},
    {34, "freezer_temperature", "_c", "Freezer", "°C", 1, false, false},
    {35, "warmest", "_c", "Warmest", "°C", 1, false, false},
    {36, "warm", "_min", "Too warm for", "minutes", 0, false, false},
    {37, "alarm", "", "Alarm", "", 0, true, true},
};
enum ValueCode : uint8_t {
  kDistance = 1, kLevel, kVolume, kTemperature, kHumidity, kAirPressure, kWeight, kVoltage, kCurrent, kPower, kEnergy, kFlow, kCount,
  kOpen, kLeak, kMotion, kRunning, kLight, kCo2, kPm25, kSoilMoisture, kPh, kDissolvedSolids, kRain, kLiquidPressure,
  kRunningDry, kLeftOn, kRunTime, kNeedsWater, kUsed24h, kTotalLitres, kDaysLeft, kGasLeft,
  kFreezerTemperature, kWarmest, kWarmMinutes, kAlarm,
};

struct SettingKind {
  uint8_t code;
  const char* name;
  const char* label;
  const char* unit;
  int32_t lowest, highest;
  uint8_t sameAsValue;  // a reading that can be copied into this setting, or 0
};

static const SettingKind kSettingKinds[] = {
    {1, "period_s", "Time between readings", "s", 60, 43200, 0},
    {2, "empty_mm", "Sensor to surface when empty", "mm", 31, 10000, 1},
    {3, "full_mm", "Sensor to surface when full", "mm", 30, 9999, 1},
    {4, "capacity_litres", "Size", "litres", 1, 1000000, 0},
    {5, "offset", "Added to the reading", "", -1000000, 1000000, 0},
    {6, "scale_per_mille", "Reading multiplied by", "/1000", 1, 1000000, 0},
    {7, "threshold", "Threshold", "", -1000000, 1000000, 0},
    {8, "buzzer", "Beep on alarm (0 or 1)", "", 0, 1, 0},
    {9, "normal_ma", "Current when pumping normally", "mA", 0, 100000, 9},
    {10, "dry_percent", "Dry when below this share of normal", "%", 10, 95, 0},
    {11, "max_run_min", "Longest normal run", "minutes", 1, 1440, 0},
    {12, "dry_mv", "Probe voltage in dry soil", "mV", 0, 3300, 8},
    {13, "wet_mv", "Probe voltage in wet soil", "mV", 0, 3300, 8},
    {14, "quiet_minutes", "Quiet time expected each day", "minutes", 20, 720, 0},
    {15, "run_litres", "Warn when one use passes", "litres", 10, 100000, 0},
    {16, "empty_weight_g", "Empty weight, stamped on the cylinder", "g", 1000, 60000, 0},
    {17, "full_gas_g", "Gas in a full one", "g", 500, 50000, 0},
    {18, "pulses_per_kwh", "Meter flashes per kWh", "", 0, 100000, 0},
    {19, "mains_volts", "Mains voltage", "V", 100, 480, 0},
    {20, "clamp_1_percent", "Clamp 1 power factor", "%", 1, 200, 0},
    {21, "clamp_2_percent", "Clamp 2 power factor", "%", 1, 200, 0},
    {22, "clamp_3_percent", "Clamp 3 power factor", "%", 1, 200, 0},
    {23, "fridge_high_c", "Fridge too warm above", "°C", -30, 30, 0},
    {24, "fridge_low_c", "Fridge too cold below", "°C", -30, 30, 0},
    {25, "freezer_high_c", "Freezer too warm above", "°C", -40, 10, 0},
    {26, "alarm_delay_min", "Warn after", "minutes", 1, 720, 0},
    {27, "door_delay_min", "Warn when the door is open for", "minutes", 0, 120, 0},
};
enum SettingCode : uint8_t {
  kPeriodS = 1, kEmptyMm, kFullMm, kCapacityLitres, kOffset, kScale, kThreshold, kBuzzer, kNormalMa, kDryPercent, kMaxRunMin,
  kDryMv, kWetMv, kQuietMinutes, kRunLitres, kEmptyWeightG, kFullGasG, kPulsesPerKwh, kMainsVolts, kClamp1Percent, kClamp2Percent, kClamp3Percent,
  kFridgeHighC, kFridgeLowC, kFreezerHighC, kAlarmDelayMin, kDoorDelayMin,
};

struct ProductKind {
  uint16_t code;
  const char* name;
};
// Only for a friendly first name. An unknown product is called "Sensor".
static const ProductKind kProducts[] = {{1, "Tank"}, {2, "Flow"}, {3, "Pump"}, {4, "LPG scale"}, {5, "Leak"}, {6, "Fridge"}, {7, "Soil"}, {8, "Power"}};
enum ProductCode : uint16_t {
  kUnknownProduct = 0, kTankProduct, kFlowProduct, kPumpProduct, kGasProduct, kLeakProduct, kFridgeProduct, kSoilProduct, kPowerProduct,
};

inline const ValueKind* valueKind(uint8_t code) {
  for (const ValueKind& k : kValueKinds) if (k.code == code) return &k;
  return nullptr;
}
inline const SettingKind* settingKind(uint8_t code) {
  for (const SettingKind& k : kSettingKinds) if (k.code == code) return &k;
  return nullptr;
}
inline const SettingKind* settingKind(const char* name) {
  for (const SettingKind& k : kSettingKinds) if (!strcmp(k.name, name)) return &k;
  return nullptr;
}
inline const char* productName(uint16_t code) {
  for (const ProductKind& k : kProducts) if (k.code == code) return k.name;
  return "Sensor";
}
inline bool settingInRange(uint8_t code, int32_t value) {
  const SettingKind* k = settingKind(code);
  return !k || (value >= k->lowest && value <= k->highest);
}

// ---------- Messages ----------

struct Item {
  uint8_t code;
  int32_t value;
};

template <size_t N>
struct Items {
  uint8_t count = 0;
  Item list[N] = {};

  bool add(uint8_t code, int32_t value) {
    if (count >= N) return false;
    list[count].code = code;
    list[count++].value = value;
    return true;
  }
  const Item* find(uint8_t code) const {
    for (size_t i = 0; i < count; i++) if (list[i].code == code) return &list[i];
    return nullptr;
  }
  int32_t get(uint8_t code, int32_t otherwise) const {
    const Item* item = find(code);
    return item ? item->value : otherwise;
  }
  // Changes the value of a code that is there. Returns false if it is not.
  bool change(uint8_t code, int32_t value) {
    for (size_t i = 0; i < count; i++) {
      if (list[i].code != code) continue;
      list[i].value = value;
      return true;
    }
    return false;
  }
};

enum Flags : uint8_t {
  kCharging = 1 << 0,      // the battery is being charged
  kBatteryLow = 1 << 1,    // the sensor reports less often to save the battery
  kRestarted = 1 << 2,     // first reports after power-up
  kLorawanReady = 1 << 3,  // has LoRaWAN keys, so it can be switched to a gateway
};

struct Report {
  uint16_t nodeId = 0;
  uint32_t sequence = 0;
  uint16_t product = kUnknownProduct;
  uint8_t flags = 0;
  int8_t powerDbm = 0;
  uint16_t batteryMv = 0;      // 0: no battery
  Items<kMaxValues> values;    // the most important one first
  Items<kMaxSettings> settings;  // after a restart, a change, or when the receiver asked
};

enum Command : uint8_t { kNoCommand = 0, kUseLorawan = 1, kUseReceiver = 2 };

struct Answer {
  uint16_t nodeId = 0;
  uint32_t sequence = 0;  // copied from the report that it answers
  int8_t snrDb = 0;       // how well the receiver heard that report
  uint8_t command = kNoCommand;
  bool describe = false;  // please send all settings with the next report
  Items<kMaxSettings> settings;  // the ones to change
};

constexpr size_t kMaxItemSize = 6;
constexpr size_t kReportHead = 15, kAnswerHead = 12, kTagSize = 4;
constexpr size_t kMaxReportSize = kReportHead + (kMaxValues + kMaxSettings) * kMaxItemSize + kTagSize;
constexpr size_t kMaxAnswerSize = kAnswerHead + kMaxSettings * kMaxItemSize + kTagSize;

// SipHash-2-4, a short keyed checksum. It rejects damaged packets and
// packets from anyone who does not have the key.
inline uint64_t siphash24(const uint8_t key[16], const uint8_t* data, size_t length) {
  auto rotl = [](uint64_t x, int b) { return (x << b) | (x >> (64 - b)); };
  auto load = [](const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) v = (v << 8) | p[i];
    return v;
  };
  const uint64_t k0 = load(key), k1 = load(key + 8);
  uint64_t v0 = k0 ^ 0x736f6d6570736575ULL, v1 = k1 ^ 0x646f72616e646f6dULL;
  uint64_t v2 = k0 ^ 0x6c7967656e657261ULL, v3 = k1 ^ 0x7465646279746573ULL;
  auto mix = [&]() {
    v0 += v1; v1 = rotl(v1, 13); v1 ^= v0; v0 = rotl(v0, 32);
    v2 += v3; v3 = rotl(v3, 16); v3 ^= v2;
    v0 += v3; v3 = rotl(v3, 21); v3 ^= v0;
    v2 += v1; v1 = rotl(v1, 17); v1 ^= v2; v2 = rotl(v2, 32);
  };
  const size_t whole = length - length % 8;
  for (size_t i = 0; i < whole; i += 8) {
    const uint64_t m = load(data + i);
    v3 ^= m; mix(); mix(); v0 ^= m;
  }
  uint64_t last = static_cast<uint64_t>(length & 0xFF) << 56;
  for (size_t i = whole; i < length; i++) last |= static_cast<uint64_t>(data[i]) << (8 * (i - whole));
  v3 ^= last; mix(); mix(); v0 ^= last;
  v2 ^= 0xFF;
  mix(); mix(); mix(); mix();
  return v0 ^ v1 ^ v2 ^ v3;
}

// Writes bytes one after the other. Whole numbers go lowest byte first.
class Writer {
 public:
  Writer(uint8_t* out, size_t size) : out_(out), size_(size) {}
  void u8(uint8_t v) {
    if (at_ < size_) out_[at_] = v;
    at_++;
  }
  void number(uint32_t v, int bytes) {
    for (; bytes > 0; bytes--, v >>= 8) u8(v & 0xFF);
  }
  // Small numbers take one or two bytes, also negative ones: 7 bits at a time, sign in the lowest.
  void item(const Item& item) {
    u8(item.code);
    uint32_t v = (static_cast<uint32_t>(item.value) << 1) ^ (item.value < 0 ? 0xFFFFFFFFu : 0u);
    while (v >= 0x80) {
      u8(static_cast<uint8_t>(v) | 0x80);
      v >>= 7;
    }
    u8(static_cast<uint8_t>(v));
  }
  template <size_t N>
  void items(const Items<N>& all) {
    for (size_t i = 0; i < all.count; i++) item(all.list[i]);
  }
  size_t size() const { return at_ <= size_ ? at_ : 0; }  // 0: it did not fit

 private:
  uint8_t* out_;
  size_t size_, at_ = 0;
};

class Reader {
 public:
  Reader(const uint8_t* data, size_t size) : data_(data), size_(size) {}
  uint8_t u8() {
    if (at_ >= size_) {
      good_ = false;
      return 0;
    }
    return data_[at_++];
  }
  uint32_t number(int bytes) {
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v |= static_cast<uint32_t>(u8()) << (8 * i);
    return v;
  }
  Item item() {
    Item item;
    item.code = u8();
    uint32_t v = 0;
    for (int shift = 0;; shift += 7) {
      const uint8_t b = u8();
      if (shift > 28 || (shift == 28 && (b & 0x70))) good_ = false;
      if (!good_) break;
      v |= static_cast<uint32_t>(b & 0x7F) << shift;
      if (!(b & 0x80)) break;
    }
    item.value = static_cast<int32_t>((v >> 1) ^ (v & 1 ? 0xFFFFFFFFu : 0u));
    return item;
  }
  template <size_t N>
  void items(Items<N>& all, size_t count) {
    if (count > N) good_ = false;
    for (size_t i = 0; i < count && good_; i++) {
      const Item one = item();
      if (good_) all.add(one.code, one.value);
    }
  }
  bool good() const { return good_; }
  bool atEnd() const { return good_ && at_ == size_; }

 private:
  const uint8_t* data_;
  size_t size_, at_ = 0;
  bool good_ = true;
};

// Adds the tag to size bytes and returns the new size.
inline size_t seal(uint8_t* data, size_t size, const uint8_t key[16]) {
  const uint32_t tag = static_cast<uint32_t>(siphash24(key, data, size));
  for (int i = 0; i < 4; i++) data[size + i] = static_cast<uint8_t>(tag >> (8 * i));
  return size + kTagSize;
}
// Checks and takes off the tag. Returns the size without it, or 0 if it is not genuine.
inline size_t unseal(const uint8_t* data, size_t size, const uint8_t key[16]) {
  if (size <= kTagSize) return 0;
  size -= kTagSize;
  uint32_t tag = 0;
  for (int i = 0; i < 4; i++) tag |= static_cast<uint32_t>(data[size + i]) << (8 * i);
  return tag == static_cast<uint32_t>(siphash24(key, data, size)) ? size : 0;
}

inline size_t encode(const Report& r, const uint8_t key[16], uint8_t out[kMaxReportSize]) {
  Writer w(out, kMaxReportSize - kTagSize);
  w.u8(kReportMagic);
  w.u8(kVersion);
  w.number(r.nodeId, 2);
  w.number(r.sequence, 4);
  w.number(r.product, 2);
  w.u8(r.flags);
  w.u8(static_cast<uint8_t>(r.powerDbm));
  w.number(r.batteryMv, 2);
  w.u8(static_cast<uint8_t>(r.values.count << 4 | r.settings.count));
  w.items(r.values);
  w.items(r.settings);
  return w.size() ? seal(out, w.size(), key) : 0;
}

inline bool decode(const uint8_t* data, size_t size, const uint8_t key[16], Report& out) {
  size = unseal(data, size, key);
  Reader in(data, size);
  if (!size || in.u8() != kReportMagic || in.u8() != kVersion) return false;
  Report r;
  r.nodeId = in.number(2);
  r.sequence = in.number(4);
  r.product = in.number(2);
  r.flags = in.u8();
  r.powerDbm = static_cast<int8_t>(in.u8());
  r.batteryMv = in.number(2);
  const uint8_t counts = in.u8();
  in.items(r.values, counts >> 4);
  in.items(r.settings, counts & 0x0F);
  if (!in.atEnd() || r.nodeId == 0) return false;
  out = r;
  return true;
}

inline size_t encode(const Answer& a, const uint8_t key[16], uint8_t out[kMaxAnswerSize]) {
  Writer w(out, kMaxAnswerSize - kTagSize);
  w.u8(kAnswerMagic);
  w.u8(kVersion);
  w.number(a.nodeId, 2);
  w.number(a.sequence, 4);
  w.u8(static_cast<uint8_t>(a.snrDb));
  w.u8(a.command);
  w.u8(a.describe);
  w.u8(a.settings.count);
  w.items(a.settings);
  return w.size() ? seal(out, w.size(), key) : 0;
}

inline bool decode(const uint8_t* data, size_t size, const uint8_t key[16], Answer& out) {
  size = unseal(data, size, key);
  Reader in(data, size);
  if (!size || in.u8() != kAnswerMagic || in.u8() != kVersion) return false;
  Answer a;
  a.nodeId = in.number(2);
  a.sequence = in.number(4);
  a.snrDb = static_cast<int8_t>(in.u8());
  a.command = in.u8();
  a.describe = in.u8() != 0;
  const uint8_t count = in.u8();
  in.items(a.settings, count);
  if (!in.atEnd()) return false;
  out = a;
  return true;
}

// ---------- The same over LoRaWAN ----------
// The network encrypts and numbers its messages itself, so only the content is sent.
// payload_formatter.js reads and writes the same bytes.

constexpr size_t kMaxUplinkSize = 4 + kMaxValues * kMaxItemSize;

inline size_t encodeUplink(const Report& r, uint8_t* out, size_t size) {
  Writer w(out, size);
  w.u8(kVersion);
  w.u8(r.flags);
  w.number(r.batteryMv, 2);
  w.items(r.values);
  return w.size();
}

// A downlink is a command (0 for none) and then the settings to change.
inline bool decodeDownlink(const uint8_t* data, size_t size, Answer& out) {
  Reader in(data, size);
  Answer a;
  a.command = in.u8();
  if (a.command > kUseReceiver) return false;
  while (in.good() && !in.atEnd()) {
    if (a.settings.count == kMaxSettings) return false;
    const Item item = in.item();
    if (in.good()) a.settings.add(item.code, item.value);
  }
  if (!in.good()) return false;
  out = a;
  return true;
}

// ---------- Small helpers ----------

// Sequence numbers only go up, also across restarts: the upper half counts restarts and the
// lower half counts readings. So an old message that somebody recorded and replays is found out.
inline uint32_t firstSequence(uint16_t restarts) { return static_cast<uint32_t>(restarts) << 16; }

enum class Order { kNew, kRepeat, kOld };
inline Order orderOf(uint32_t sequence, uint32_t last) {
  if (sequence > last) return Order::kNew;
  return sequence == last ? Order::kRepeat : Order::kOld;
}

// Spreads the readings of many sensors out, so that two of them do not keep talking at the
// same moment. Returns the wait in milliseconds, up to 5% shorter or longer.
inline uint32_t spreadMs(uint32_t periodS, uint32_t random) {
  const uint32_t spread = periodS * 100;  // 10% of the period, in milliseconds
  return periodS * 1000 - spread / 2 + (spread ? random % (spread + 1) : 0);
}

// Transmit power for the next reading: no more than the link needs.
// India's 865-868 MHz rules ask for adaptive power control.
inline int8_t nextPower(int8_t now, bool answered, int8_t snrDb, int8_t lowest, int8_t highest) {
  int next = now;
  if (!answered) next = now + 6;
  else if (snrDb > 8) next = now - 2;
  else if (snrDb < 0) next = now + 3;
  if (next < lowest) next = lowest;
  if (next > highest) next = highest;
  return static_cast<int8_t>(next);
}

// Reads exactly count bytes written as hexadecimal. Spaces, commas, colons, dashes and 0x are skipped.
inline bool parseHex(const char* text, uint8_t* out, size_t count) {
  size_t digits = 0;
  uint8_t value[16] = {};
  if (count > sizeof(value)) return false;
  for (const char* c = text; *c; c++) {
    if (*c == ' ' || *c == ',' || *c == ':' || *c == '-') continue;
    if (*c == '0' && (c[1] == 'x' || c[1] == 'X')) { c++; continue; }
    int digit;
    if (*c >= '0' && *c <= '9') digit = *c - '0';
    else if (*c >= 'a' && *c <= 'f') digit = *c - 'a' + 10;
    else if (*c >= 'A' && *c <= 'F') digit = *c - 'A' + 10;
    else return false;
    if (digits >= count * 2) return false;
    value[digits / 2] = static_cast<uint8_t>(value[digits / 2] << 4 | digit);
    digits++;
  }
  if (digits != count * 2) return false;
  for (size_t i = 0; i < count; i++) out[i] = value[i];
  return true;
}

}  // namespace sensorlink
