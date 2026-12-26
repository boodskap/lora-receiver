// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../protocol/sensor_link.h"

using namespace sensorlink;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

int main() {
  uint8_t key[16], data[15];
  for (int i = 0; i < 16; i++) key[i] = i;
  for (int i = 0; i < 15; i++) data[i] = i;
  CHECK(siphash24(key, data, 15) == 0xa129ca6149be45e5ULL);  // from the SipHash paper

  Report r;
  r.nodeId = 513; r.sequence = 0x01020304; r.product = kTankProduct; r.flags = kCharging; r.powerDbm = -3; r.batteryMv = 4021;
  r.values.add(kLevel, 488); r.values.add(kDistance, 812); r.values.add(kTemperature, -35); r.values.add(250, INT32_MIN); r.values.add(251, INT32_MAX);
  r.settings.add(kPeriodS, 600);
  uint8_t sent[kMaxReportSize];
  size_t size = encode(r, key, sent);
  Report got;
  CHECK(size > 0 && decode(sent, size, key, got));
  CHECK(got.nodeId == 513 && got.sequence == 0x01020304 && got.product == kTankProduct && got.flags == kCharging && got.powerDbm == -3 && got.batteryMv == 4021);
  CHECK(got.values.count == 5 && got.values.get(kTemperature, 0) == -35 && got.values.get(250, 0) == INT32_MIN && got.values.get(251, 0) == INT32_MAX);
  CHECK(got.settings.count == 1 && got.settings.get(kPeriodS, 0) == 600);
  for (size_t bit = 0; bit < size * 8; bit++) {  // any single damaged bit is caught
    sent[bit / 8] ^= 1 << (bit % 8);
    CHECK(!decode(sent, size, key, got));
    sent[bit / 8] ^= 1 << (bit % 8);
  }
  for (size_t cut = 0; cut < size; cut++) CHECK(!decode(sent, cut, key, got));
  uint8_t other[16] = {9};
  CHECK(!decode(sent, size, other, got));
  Answer a;
  CHECK(!decode(sent, size, key, a));  // a report is not an answer

  // A wrong length inside a message that has a genuine tag
  uint8_t odd[kMaxReportSize];
  memcpy(odd, sent, size);
  odd[14] = 0xF1;
  size_t resealed = seal(odd, size - kTagSize, key);
  CHECK(!decode(odd, resealed, key, got));

  // The biggest messages fit
  Report big;
  big.nodeId = 1;
  for (size_t i = 0; i < kMaxValues; i++) CHECK(big.values.add(i, INT32_MIN));
  CHECK(!big.values.add(99, 1));
  for (size_t i = 0; i < kMaxSettings; i++) big.settings.add(i, INT32_MAX);
  CHECK(encode(big, key, sent) == kMaxReportSize && decode(sent, kMaxReportSize, key, got) && got.settings.count == kMaxSettings);

  a.nodeId = 513; a.sequence = 7; a.snrDb = -12; a.command = kUseLorawan; a.describe = true; a.settings.add(kEmptyMm, 1300);
  uint8_t back[kMaxAnswerSize];
  size = encode(a, key, back);
  Answer b;
  CHECK(decode(back, size, key, b) && b.snrDb == -12 && b.command == kUseLorawan && b.describe && b.settings.get(kEmptyMm, 0) == 1300 && b.sequence == 7);
  CHECK(!decode(back, size, key, got));

  // Sequence numbers: newer ones count, the same one is a repeat, older ones are replays,
  // and a restart always moves on.
  CHECK(orderOf(8, 7) == Order::kNew);
  CHECK(orderOf(7, 7) == Order::kRepeat);
  CHECK(orderOf(6, 7) == Order::kOld);
  CHECK(orderOf(firstSequence(4) + 1, firstSequence(3) + 65535) == Order::kNew);
  for (uint32_t i = 0; i < 100000; i++) {
    const uint32_t ms = spreadMs(600, i * 7919u);
    CHECK(ms >= 570000 && ms <= 630000);
  }
  CHECK(spreadMs(43200, 0xFFFFFFFFu) <= 45360000u);

  // LoRaWAN. test_payload_formatter.js has the same bytes.
  Report small;
  small.flags = kCharging; small.batteryMv = 4021;
  small.values.add(kLevel, 488); small.values.add(kDistance, 812); small.values.add(kVolume, 488); small.values.add(kTemperature, -35);
  uint8_t up[kMaxUplinkSize];
  const uint8_t wanted[] = {1, 1, 0xB5, 0x0F, 2, 0xD0, 0x07, 1, 0xD8, 0x0C, 3, 0xD0, 0x07, 4, 0x45};
  CHECK(encodeUplink(small, up, sizeof(up)) == sizeof(wanted) && memcmp(up, wanted, sizeof(wanted)) == 0);
  const uint8_t down[] = {2, 1, 0x88, 0x0E, 2, 0xA8, 0x14};
  CHECK(decodeDownlink(down, sizeof(down), b) && b.command == kUseReceiver && b.settings.count == 2 && b.settings.get(kPeriodS, 0) == 900 && b.settings.get(kEmptyMm, 0) == 1300);
  for (size_t cut : {0, 2, 3, 5, 6}) CHECK(!decodeDownlink(down, cut, b));
  const uint8_t strange[] = {9};
  CHECK(!decodeDownlink(strange, 1, b));

  uint8_t hex[4] = {};
  CHECK(parseHex("0xDE, 0xad, 0xBE, 0xef", hex, 4) && hex[0] == 0xDE && hex[3] == 0xEF);
  CHECK(parseHex("00010203", hex, 4) && hex[0] == 0 && hex[3] == 3);
  for (const char* wrong : {"DEADBE", "DEADBEEF01", "DEADBEEG"}) CHECK(!parseHex(wrong, hex, 4));
  CHECK(hex[3] == 3);  // a wrong one changes nothing

  int8_t p = 14;
  for (int i = 0; i < 20; i++) p = nextPower(p, true, 12, 2, 20);
  CHECK(p == 2);
  p = nextPower(p, false, 0, 2, 20); CHECK(p == 8);
  for (int i = 0; i < 5; i++) p = nextPower(p, false, 0, 2, 20);
  CHECK(p == 20 && nextPower(10, true, 4, 2, 20) == 10);

  // The tables: codes match their names and none is there twice
  for (const ValueKind& k : kValueKinds) CHECK(valueKind(k.code) == &k);
  for (const SettingKind& k : kSettingKinds) CHECK(settingKind(k.code) == &k && settingKind(k.name) == &k && k.lowest < k.highest);
  uint16_t product = 0;
  for (const ProductKind& k : kProducts) CHECK(k.code == ++product);
  CHECK(product == kHeavyMotorProduct && valueKind(kAskMotor) == &kValueKinds[sizeof(kValueKinds) / sizeof(kValueKinds[0]) - 1]);
  CHECK(settingKind(kMotorNumber) == &kSettingKinds[sizeof(kSettingKinds) / sizeof(kSettingKinds[0]) - 1]);
  CHECK(!strcmp(valueKind(kLiquidPressure)->name, "liquid_pressure") && !strcmp(settingKind(kThreshold)->name, "threshold") && !strcmp(valueKind(kSoilMoisture)->name, "soil_moisture"));

  std::printf(failures ? "%d checks failed\n" : "Sensor link: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
