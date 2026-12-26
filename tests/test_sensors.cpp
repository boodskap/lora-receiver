// The receiver's memory of its sensors. Runs on a computer: tests/run.sh
#include <cstdlib>
#include "../firmware/receiver/home_key.h"
#include "../firmware/receiver/sensors.h"

using namespace sensorlink;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static void hear(Sensor& s, std::initializer_list<Item> values) {
  s.latest = Report();
  for (const Item& v : values) s.latest.values.add(v.code, v.value);
  s.heard = true;
  s.heardAtUs = esp_timer_get_time();
  s.chooseMain();
  s.remember();
}

int main() {
  static Sensors all;
  all.begin();
  CHECK(all.count() == 0 && all.find(0) == -1);
  const int a = all.add(0x3F2A, kTankProduct), b = all.add(7, 999);
  CHECK(!strcmp(all[a].saved.name, "Tank 3F2A") && !strcmp(all[b].saved.name, "Sensor 0007"));

  // A unit with a key turns out to be a button: it takes no orders, and its first name goes along
  Sensor unit;
  unit.saved.id = 0xAB1;
  strcpy(unit.saved.name, "Motor 0AB1");
  unit.saved.product = kMotorProduct;
  CHECK(!unit.takesOrders());
  unit.hasKey = true;
  CHECK(unit.takesOrders());
  unit.becomes(kMotorButtonProduct);
  CHECK(!unit.takesOrders() && !strcmp(unit.saved.name, "Motor button 0AB1"));
  strcpy(unit.saved.name, "Mine");
  unit.becomes(kPumpStarterProduct);
  CHECK(unit.takesOrders() && !strcmp(unit.saved.name, "Mine"));

  // The main value stays the same when it could not be measured
  Sensor& s = all[a];
  hear(s, {{kTemperature, 310}});
  CHECK(s.mainValue()->code == kTemperature);
  hear(s, {{kLevel, 725}, {kTemperature, 310}});  // a better one takes over
  CHECK(s.mainValue()->code == kLevel && asNumber(*s.mainValue()) == 72.5f && s.historyCount == 1);
  hear(s, {{kTemperature, 310}});
  CHECK(!s.mainValue() && s.historyCount == 1 && !s.isLow());
  s.saved.warnBelow = true; s.saved.lowLimit = 20;
  hear(s, {{kLevel, 199}});
  CHECK(s.isLow() && !s.isHigh());
  CHECK(!s.alarm());
  hear(s, {{kLevel, 500}, {kLeak, 0}});
  CHECK(!s.alarm());
  hear(s, {{kLevel, 500}, {kRunning, 1}, {kLeak, 1}});  // trouble, although it is not the main value
  CHECK(s.alarm() && s.alarm()->code == kLeak && !s.isLow());
  for (int i = 0; i < 200; i++) hear(s, {{kLevel, i}});
  CHECK(s.historyCount == HISTORY);

  // Settings on their way to the sensor
  SettingItems told;
  told.add(kPeriodS, 600); told.add(kEmptyMm, 1300);
  s.learn(told);
  s.saved.wanted.add(kEmptyMm, 1500);
  CHECK(!s.learn(told) && s.saved.wanted.count == 1);  // not taken yet
  told.change(kEmptyMm, 1500);
  CHECK(s.learn(told) && s.saved.wanted.count == 0 && !s.settingsRefused);
  s.saved.wanted.add(kPeriodS, 60);
  s.settingsSent = SETTINGS_TRIES;
  CHECK(s.learn(told) && s.saved.wanted.count == 0 && s.settingsRefused);  // given up

  // Late reports
  fakeMillis() += 1859 * 1000;
  CHECK(!s.isStale());
  fakeMillis() += 2000;
  CHECK(s.isStale());
  s.latest.flags = kBatteryLow;
  CHECK(!s.isStale());
  fakeMillis() += 1ULL << 32;  // 49.7 days, when millis() starts again
  CHECK(s.isStale());

  // Silence that is worth a warning
  CHECK(s.isMissing() && !s.looksAfterPeople());
  s.askedLorawan = true;
  CHECK(!s.isMissing());
  s.askedLorawan = false;
  s.saved.product = kRangeProduct;
  CHECK(!s.isMissing());
  s.saved.product = kLeakProduct;
  CHECK(s.isMissing() && s.looksAfterPeople());
  s.saved.product = kTankProduct;
  SettingItems seldom;
  seldom.add(kPeriodS, 43200);
  all[b].learn(seldom);
  all[b].askedLorawan = true;
  all.keepHabits(b);

  // After a power cut everything that matters is still there, and no old message gets in
  all.accept(a, 100); all.accept(a, 110); all.accept(a, 140);
  all.saveToken(a, "token-1");
  strcpy(s.saved.name, "Roof");
  CHECK(all.save(a));
  static Sensors again;
  again.begin();
  CHECK(again.count() == 2 && !strcmp(again[a].saved.name, "Roof") && again[a].thingToken == "token-1" && again[a].lastSequence == 140);
  CHECK(again[a].saved.mainCode == kLevel && again[b].saved.id == 7 && again[b].thingToken.isEmpty());

  // Not heard since the start: three hours, or three of its long periods, are allowed
  CHECK(again[b].askedLorawan && again[b].keptPeriodS == 43200);
  fakeMillis() = 3 * 3600 * 1000;
  CHECK(!again[a].isMissing());
  fakeMillis() += 62 * 1000;
  CHECK(again[a].isMissing() && !again[a].isStale());
  again[b].askedLorawan = false;
  again.keepHabits(b);
  CHECK(!again[b].isMissing());
  fakeMillis() = 36ULL * 3600 * 1000 + 62 * 1000;
  CHECK(again[b].isMissing());
  static Sensors third;
  third.begin();
  CHECK(!third[b].askedLorawan);

  again.forget(a);
  CHECK(again.count() == 1 && again.find(0x3F2A) == -1);
  static Sensors last;
  last.begin();
  CHECK(last.count() == 1 && last.find(7) == b && last.add(9, 1) == a && last[a].thingToken.isEmpty() && last[a].lastSequence == 0);
  for (int id = 100; last.count() < MAX_SENSORS; id++) CHECK(last.add(id, 0) >= 0);
  CHECK(last.add(5000, 0) == -1);

  // A low battery makes a sensor report hourly, but not a motor unit that has its supply
  {
    Sensor u;
    u.saved.id = 5;
    u.settings.add(kPeriodS, 60);
    hear(u, {{kRunning, 1}, {kMainsOn, 1}});
    u.latest.flags = kBatteryLow;
    u.heardAtUs -= 600 * 1000000LL;
    CHECK(!u.isStale());
    u.hasKey = true;
    u.saved.product = kMotorProduct;
    CHECK(u.isStale());
    u.latest.values.change(kMainsOn, 0);
    CHECK(!u.isStale());
  }

  // The home key. A sensor is taken with the shared key until it speaks with the home key once
  {
    static Sensors home;
    const uint8_t homeKey[16] = {1, 2, 3}, otherKey[16] = {9};
    const LinkKeys any = {homeKey, LINK_KEY, false}, only = {homeKey, LINK_KEY, true};
    Report r, got;
    r.nodeId = 0x77;
    r.sequence = 65537;
    r.product = kTankProduct;
    uint8_t withShared[kMaxReportSize], withHome[kMaxReportSize], withOther[kMaxReportSize];
    const size_t size = encode(r, LINK_KEY, withShared);
    encode(r, homeKey, withHome);
    encode(r, otherKey, withOther);
    CHECK(hearReport(withShared, size, nullptr, any, got) == Heard::kWithShared && got.nodeId == 0x77);
    CHECK(hearReport(withShared, size, nullptr, only, got) == Heard::kStranger);
    CHECK(hearReport(withHome, size, nullptr, only, got) == Heard::kWithHome);
    CHECK(hearReport(withOther, size, nullptr, any, got) == Heard::kNothing);
    const int at = home.add(0x77, kTankProduct);
    CHECK(hearReport(withShared, size, &home[at], only, got) == Heard::kWithShared);  // it was there before
    CHECK(hearReport(withHome, size, &home[at], any, got) == Heard::kWithHome);
    CHECK(home.withHome() == 0);
    home.saveHome(at);
    CHECK(home.withHome() == 1);
    CHECK(hearReport(withShared, size, &home[at], any, got) == Heard::kFellBack);
    static Sensors later;  // after a restart
    later.begin();
    CHECK(later.find(0x77) >= 0 && later[later.find(0x77)].usesHome);
    home.forget(at);
    CHECK(home.withHome() == 0 && !home[at].usesHome);
    const int again = home.add(0x77, kTankProduct);
    CHECK(!home[again].usesHome);
  }
  {
    // Up to the last place
    static Sensors full;
    for (size_t i = full.count(); i < MAX_SENSORS; i++) CHECK(full.add(1000 + i, kTankProduct) >= 0);
    CHECK(MAX_SENSORS == 64 && full.count() == 64 && full.add(5000, kTankProduct) == -1);
  }

  std::printf(failures ? "%d checks failed\n" : "Receiver memory: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
