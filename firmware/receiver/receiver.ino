// Home receiver for battery sensors: Heltec WiFi LoRa 32 V3 (ESP32-S3, SX1262, 0.96" OLED).
// Hears every sensor that speaks sensor_link.h by LoRa, whatever it measures, answers it, shows
// its values on the display and on a web page, and passes them on to Boodskap if that is set up.
#include <Arduino.h>
#include <Preferences.h>
#include <RadioLib.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_random.h>
#include <esp_task_wdt.h>
#include <nvs_flash.h>

#include "asks.h"
#include "boodskap_sender.h"
#include "config.h"
#include "home_key.h"
#include "motors.h"
#include "order_link.h"
#include "orders.h"
#include "sensor_link.h"
#include "sensors.h"
#include "warner.h"
#include "web_page.h"

// Pins fixed on the Heltec V3 board
constexpr int LORA_CS_PIN = 8, LORA_IRQ_PIN = 14, LORA_RESET_PIN = 12, LORA_BUSY_PIN = 13;
constexpr int LORA_SCK_PIN = 9, LORA_MISO_PIN = 11, LORA_MOSI_PIN = 10;
constexpr int OLED_SDA_PIN = 17, OLED_SCL_PIN = 18, OLED_RESET_PIN = 21, OLED_POWER_PIN = 36;
constexpr int BUTTON_PIN = 0;
// Pins of the receiver board, which is optional: LOW switches the buzzer on, HIGH the light
constexpr int BUZZER_PIN = 47, LIGHT_PIN = 48;

SX1262 radio = new Module(LORA_CS_PIN, LORA_IRQ_PIN, LORA_RESET_PIN, LORA_BUSY_PIN);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(DISPLAY_TURNED ? U8G2_R2 : U8G2_R0, OLED_RESET_PIN, OLED_SCL_PIN, OLED_SDA_PIN);
WebServer server(80);
Preferences store;
Sensors sensors;
BoodskapSender boodskap;
Warner warner;
Orders orders;
Asks asks;
Motors motors;

struct Settings {
  String homeSsid, homePass, apPass;
  bool boodskapOn;
  String spaceAddress;
  uint8_t homeKey[sensorlink::kKeySize];  // this home's own key, see home_key.h
  bool homeOnly;                          // take no new sensor that speaks with LINK_KEY
} settings;

volatile bool packetWaiting = false;
bool radioReady = false;
uint32_t radioTriedAt = 0, radioHeardAt = 0;
constexpr uint32_t RADIO_RETRY_MS = 60 * 1000;       // after a failed start
constexpr uint32_t RADIO_QUIET_MS = 15 * 60 * 1000;  // nothing heard for so long: start it again, in case it stopped listening
constexpr uint32_t WATCHDOG_MS = 120 * 1000;         // longer than the slowest web page takes
constexpr int WIFI_SCREEN = -1;
int screen = WIFI_SCREEN;       // a place in sensors, or WIFI_SCREEN
uint32_t screenChangedAt = 0;
uint32_t holdScreenMs = 120000;  // before the display moves on by itself
uint16_t turnedAway = 0;         // sensors heard when all places were taken
uint16_t strangerId = 0;         // the last new sensor that was turned away because of its key
const char* const AP_NAME = "SensorReceiver";
const char* const WEB_USER = "receiver";
constexpr uint32_t CLOUD_START_MS = 10 * 1000;  // an older start from Boodskap is refused

void IRAM_ATTR onPacket() { packetWaiting = true; }
void handlePacket();
void sendOrders();

void loadSettings() {
  store.begin("receiver", false);
  settings.homeSsid = store.getString("ssid", "");
  settings.homePass = store.getString("pass", "");
  settings.apPass = store.getString("appass", "");
  settings.boodskapOn = store.getBool("cloud", false);
  settings.spaceAddress = store.getString("space", "");
  settings.homeOnly = store.getBool("homeonly", false);
}

bool saveHomeKey(const uint8_t (&key)[sensorlink::kKeySize]) {
  if (store.putBytes("homekey", key, sizeof(key)) != sizeof(key)) return false;
  memcpy(settings.homeKey, key, sizeof(key));
  return true;
}

// Made at the first start, and like the password only once the radio gives real random numbers.
void makeHomeKey() {
  if (store.isKey("homekey") && store.getBytes("homekey", settings.homeKey, sizeof(settings.homeKey)) == sizeof(settings.homeKey)) return;
  uint8_t key[sensorlink::kKeySize];
  esp_fill_random(key, sizeof(key));
  memcpy(settings.homeKey, key, sizeof(key));
  if (!saveHomeKey(key)) Serial.println("The home key could not be kept in the flash");
}

void makeApPassword() {
  if (settings.apPass.length() >= 8) return;
  // Each receiver makes its own password on first start and shows it on the display.
  // This runs after Wi-Fi has started, because the chip's random numbers need the radio.
  const char letters[] = "abcdefghjkmnpqrstuvwxyz23456789";
  String made;
  for (int i = 0; i < 10; i++) made += letters[esp_random() % (sizeof(letters) - 1)];
  settings.apPass = made;
  store.putString("appass", made);
}

bool usesPublicKey() {
  // The key that this program is published with. Everybody knows it.
  const uint8_t known[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D, 0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
  return memcmp(LINK_KEY, known, sizeof(known)) == 0;
}

// ---------- Display ----------

void drawCentred(const char* text, int y) {
  display.drawUTF8((128 - display.getUTF8Width(text)) / 2, y, text);
}

void drawWifi() {
  char line[48];
  display.setFont(u8g2_font_6x12_tf);
  display.drawStr(0, 12, "Wi-Fi: SensorReceiver");
  snprintf(line, sizeof(line), "Pass: %s", settings.apPass.c_str());
  display.drawStr(0, 27, line);
  display.drawStr(0, 42, WiFi.softAPIP().toString().c_str());
  if (WiFi.status() == WL_CONNECTED) snprintf(line, sizeof(line), "Home %s", WiFi.localIP().toString().c_str());
  else snprintf(line, sizeof(line), settings.homeSsid.isEmpty() ? "Home Wi-Fi not set" : "Home Wi-Fi: no link");
  display.drawStr(0, 57, line);
}

// "72%", "21.5 °C", "Yes": a value as people read it.
String valueText(const sensorlink::Item& item, bool withUnit) {
  const sensorlink::ValueKind* k = sensorlink::valueKind(item.code);
  if (k && k->yesNo) return item.value ? "Yes" : "No";
  String text(asNumber(item), static_cast<unsigned int>(k ? k->decimals : 0));
  if (k && withUnit && k->unit[0]) text += k->unit[0] == '%' ? String("%") : String(" ") + k->unit;
  return text;
}

void drawSensor(const Sensor& s) {
  const sensorlink::Item* main = s.mainValue();
  const sensorlink::ValueKind* kind = main ? sensorlink::valueKind(main->code) : nullptr;
  // Something in percent gets a picture at the left, filled to the level
  const bool picture = kind && kind->unit[0] == '%';
  const int left = picture ? 36 : 0;
  if (picture) {
    const int fill = static_cast<int>(constrain(asNumber(*main), 0.0f, 100.0f) * 0.54f + 0.5f);
    display.drawRFrame(0, 2, 28, 60, 4);
    display.drawBox(3, 59 - fill, 22, fill);
  }
  display.setFont(u8g2_font_6x12_tf);
  display.drawUTF8(left, 10, s.saved.name);

  String big = main ? valueText(*main, false) : String("--");
  if (picture) big = String(static_cast<int>(asNumber(*main) + 0.5f)) + "%";
  display.setFont(u8g2_font_logisoso20_tf);
  display.drawStr(left, 35, big.c_str());
  const int afterBig = left + display.getStrWidth(big.c_str()) + 4;
  display.setFont(u8g2_font_6x12_tf);
  if (kind && !picture) display.drawUTF8(afterBig, 35, kind->unit);
  const sensorlink::Item* second = main && main == s.latest.values.list && s.latest.values.count > 1 ? main + 1 : nullptr;
  // The second value, or what the only one is
  if (second) display.drawUTF8(left, 48, valueText(*second, true).c_str());
  else if (kind) display.drawUTF8(left, 48, s.nameOf(main));

  const sensorlink::Item* alarm = s.alarm();
  String state;
  if (!s.heard) state = s.isMissing() ? "NO SIGNAL" : "Waiting...";
  else if (s.isStale()) state = "NO SIGNAL";
  else if (alarm) state = s.nameOf(alarm);
  else if (!main) state = "No reading";
  else if (s.isLow()) state = "LOW";
  else if (s.isHigh()) state = "HIGH";
  else if (s.latest.flags & sensorlink::kBatteryLow) state = "LOW BATTERY";
  else {
    if (s.latest.batteryMv) state = String(s.latest.batteryMv / 1000.0f, 2) + "V ";
    state += s.ageSeconds() < 60 ? String("now") : String(s.ageSeconds() / 60) + "m";
  }
  display.drawStr(left, 61, state.c_str());
}

void draw() {
  display.clearBuffer();
  if (!radioReady) {
    display.setFont(u8g2_font_6x12_tf);
    drawCentred("LoRa radio fault", 36);
  } else if (screen != WIFI_SCREEN && sensors[screen].used()) {
    drawSensor(sensors[screen]);
  } else {
    drawWifi();
  }
  display.sendBuffer();
}

// The next sensor, and after the last one the Wi-Fi details if they are wanted.
void nextScreen(bool withWifi) {
  for (int i = screen + 1; i < static_cast<int>(MAX_SENSORS); i++) {
    if (sensors[i].used()) {
      screen = i;
      return;
    }
  }
  screen = WIFI_SCREEN;
  if (!withWifi && sensors.count() > 0) nextScreen(true);
}

// ---------- Boodskap ----------

// A value's name in Boodskap and in the API, such as temperature_c. The second temperature of a
// sensor is temperature_2_c, so that the unit stays at the end.
String valueName(const sensorlink::Report& report, size_t index) {
  const uint8_t code = report.values.list[index].code;
  int which = 1;
  for (size_t i = 0; i < index; i++) which += report.values.list[i].code == code;
  const sensorlink::ValueKind* k = sensorlink::valueKind(code);
  String name = k ? String(k->name) : String("value_") + code;
  if (which > 1) name += String("_") + which;
  return k ? name + k->suffix : name;
}

String valueJson(const sensorlink::Item& item) {
  const sensorlink::ValueKind* k = sensorlink::valueKind(item.code);
  if (k && k->yesNo) return item.value ? "true" : "false";
  return k && k->decimals ? String(asNumber(item), static_cast<unsigned int>(k->decimals)) : String(item.value);
}

const char* yesNo(bool b) { return b ? "true" : "false"; }

// The message for one sensor. Every name becomes a Signal of its Thing in Boodskap.
String messageFor(const Sensor& s) {
  const sensorlink::Report& r = s.latest;
  String m = "{";
  for (size_t i = 0; i < r.values.count; i++) m += "\"" + valueName(r, i) + "\":" + valueJson(r.values.list[i]) + ",";
  if (r.batteryMv) {
    m += "\"battery_mv\":" + String(r.batteryMv);
    m += String(",\"charging\":") + yesNo(r.flags & sensorlink::kCharging);
    m += String(",\"battery_low\":") + yesNo(r.flags & sensorlink::kBatteryLow) + ",";
  }
  return m + "\"signal_dbm\":" + String(static_cast<int>(s.rssiDbm)) + "}";
}

// done: the command from Boodskap that was carried out, or empty.
void sendMessage(size_t place, const String& message, const String& done) {
  const Sensor& s = sensors[place];
  const bool on = settings.boodskapOn && s.used() && !s.thingToken.isEmpty();
  boodskap.send({place, on ? settings.spaceAddress : String(), on ? s.thingToken : String(), on ? message : String(),
                 on && s.takesOrders() && motors[place].cloud != MotorPlace::kNothing, done});
}

void sendToBoodskap(size_t place) { sendMessage(place, sensors[place].heard ? messageFor(sensors[place]) : String(), String()); }

String jsonText(const String& text) {
  String out = "\"";
  for (const char c : text) {
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (static_cast<uint8_t>(c) < 0x20) { char code[8]; snprintf(code, sizeof(code), "\\u%04x", c); out += code; }
    else out += c;
  }
  return out + "\"";
}

// ---------- Motors ----------

// A person asks for a start or a stop: on the page, with a button, or in Boodskap. Returns why not,
// or kNoReason when the order is on its way. A stop is always tried.
uint8_t askMotor(size_t place, bool start, uint8_t asker, const sensorlink::Items<sensorlink::kMaxOrderItems>& with) {
  const Sensor& s = sensors[place];
  MotorPlace& m = motors[place];
  if (start) {
    // Only when it is known how things stand
    if (!s.heard || s.isStale()) return sensorlink::kMotorSilent;
    if (m.keeper.enough(m.rule)) return sensorlink::kRuleSaysEnough;
  }
  if (!orders.give(place, start ? sensorlink::kStart : sensorlink::kStop, asker, with, millis(), esp_random())) return sensorlink::kStillStopping;
  asks.given(place);
  motors.hold(place, !start);  // after a person's stop the rule waits for a person
  if (start) m.keeper.startedByPerson(millis());
  return sensorlink::kNoReason;
}

// Starts and stops the motors that have an automatic rule. Called about every second.
void followRules() {
  for (size_t i = 0; i < MAX_SENSORS; i++) {
    const Sensor& s = sensors[i];
    MotorPlace& m = motors[i];
    if (!m.rule.on || !s.takesOrders()) continue;
    const sensorlink::Item* running = s.latest.values.find(sensorlink::kRunning);
    const sensorlink::Item* remote = s.latest.values.find(sensorlink::kRemoteAllowed);
    RuleKeeper::Motor motor;
    motor.fresh = s.heard && !s.isStale();
    // Not known counts as running: it is not started, but stopped. Without its supply the unit's contact
    // reads open, whatever the motor does.
    motor.running = !running || running->value || !s.latest.values.get(sensorlink::kMainsOn, 1);
    motor.trouble = s.alarm() || (remote && !remote->value);
    motor.ordering = orders.status(i).state == OrderStatus::kSending;
    const RuleKeeper::Do what = m.keeper.look(m.rule, motor, millis());
    if (what == RuleKeeper::kNothing) continue;
    asks.given(i);
    orders.give(i, what == RuleKeeper::kDoStart ? sensorlink::kStart : sensorlink::kStop, sensorlink::kByRule, {}, millis(), esp_random());
    Serial.printf("%s: the rule says %s\n", s.saved.name, what == RuleKeeper::kDoStart ? "start" : "stop");
  }
}

// Hands a sensor's new report to the rules that go by it.
void tellRules(const Sensor& source) {
  for (size_t i = 0; i < MAX_SENSORS; i++) {
    MotorPlace& m = motors[i];
    if (!m.rule.on || m.rule.source != source.saved.id) continue;
    const sensorlink::Item* value = source.latest.values.find(m.rule.code);
    const uint32_t periodS = source.settings.get(sensorlink::kPeriodS, source.keptPeriodS ? source.keptPeriodS : USUAL_PERIOD_S);
    m.keeper.report(value, value ? asNumber(*value) : 0, periodS > 86400 ? 86400000UL : periodS * 1000, millis());
  }
}

// Tells the motor's Thing what became of an order from Boodskap.
void tellCloud(size_t place, uint8_t action, const char* result, const String& done) {
  Serial.printf("%s: %s from Boodskap: %s\n", sensors[place].saved.name, action == sensorlink::kStart ? "start" : "stop", result);
  sendMessage(place, String("{\"last_order\":\"") + (action == sensorlink::kStart ? "start" : "stop") + "\",\"last_order_result\":" + jsonText(result) + "}", done);
}

void followCloudOrders() {
  BoodskapSender::CloudOrder order;
  while (boodskap.nextOrder(order)) {
    const Sensor& s = sensors[order.place];
    MotorPlace& m = motors[order.place];
    // The page may have changed since it was asked for
    if (!settings.boodskapOn || !s.takesOrders() || s.thingToken != order.token || m.cloud == MotorPlace::kNothing) continue;
    const CloudWish& wish = order.command.wish;
    const bool start = wish.what == CloudWish::kStart;
    const uint8_t action = start ? sensorlink::kStart : sensorlink::kStop;
    if (start && m.cloud != MotorPlace::kStartAndStop) {
      tellCloud(order.place, action, "Refused: the receiver allows only a stop from here", "");
      continue;
    }
    // Boodskap keeps a command for an hour. A start must never come late.
    if (start && (!order.command.ageKnown || millis() - order.command.sinceMs > CLOUD_START_MS)) {
      tellCloud(order.place, action, "Refused: it came too late, or the receiver was just connected. Press again", "");
      continue;
    }
    sensorlink::Items<sensorlink::kMaxOrderItems> with;
    if (wish.hasSpeed) with.add(sensorlink::kSpeedSet, wish.speed);
    if (wish.hasDirection) with.add(sensorlink::kDirectionSet, wish.direction);
    const uint8_t why = askMotor(order.place, start, sensorlink::kByBoodskap, with);
    if (why != sensorlink::kNoReason) tellCloud(order.place, action, (String("Refused: ") + sensorlink::whyText(why)).c_str(), "");
    else m.cloudCommand = order.command.id;
  }
  for (size_t i = 0; i < MAX_SENSORS; i++) {
    MotorPlace& m = motors[i];
    if (m.cloudCommand.isEmpty()) continue;
    const OrderStatus& o = orders.status(i);
    if (o.asker == sensorlink::kByBoodskap && o.state == OrderStatus::kSending) continue;
    const String command = m.cloudCommand;
    m.cloudCommand = "";
    if (o.asker != sensorlink::kByBoodskap) continue;  // another order took its place
    if (o.state == OrderStatus::kTaken && o.runsOnLocal) tellCloud(i, o.action, "THE MOTOR RUNS ON. Its selector is not on Remote, so stop it at the motor", "");
    else if (o.state == OrderStatus::kTaken) tellCloud(i, o.action, "Taken. The next report says whether the motor obeyed", command);
    else if (o.state == OrderStatus::kRefused) tellCloud(i, o.action, (String("Refused: ") + sensorlink::whyText(o.why)).c_str(), "");
    else if (o.state == OrderStatus::kNoAnswer) tellCloud(i, o.action, "NO ANSWER from the motor unit. Nobody knows what the motor does", "");
  }
}

// ---------- Web page ----------

// How the last order to a motor unit went, for the web page.
String orderJson(size_t place) {
  const OrderStatus& o = orders.status(place);
  const char* const names[] = {"none", "sending", "taken", "refused", "no_answer"};
  String body = String("{\"state\":\"") + names[o.state] + "\",\"action\":\"" + (o.action == sensorlink::kStart ? "start" : "stop");
  const char* const askers[] = {"page", "button", "rule", "boodskap"};
  body += String("\",\"by\":\"") + askers[o.asker & 3] + "\",\"why\":" + jsonText(sensorlink::whyText(o.why)) + ",\"waitS\":" + o.waitS + ",\"runsOnLocal\":" + yesNo(o.runsOnLocal);
  return body + ",\"ageS\":" + (o.state == OrderStatus::kNone ? 0UL : static_cast<unsigned long>((millis() - o.changedAtMs) / 1000)) + "}";
}

String ruleJson(const SavedRule& r) {
  String body = String("{\"on\":") + yesNo(r.on) + ",\"held\":" + yesNo(r.held) + ",\"source\":" + r.source + ",\"code\":" + r.code;
  return body + ",\"startAt\":" + String(r.startAt, 2) + ",\"stopAt\":" + String(r.stopAt, 2) + "}";
}

String sensorJson(size_t place) {
  const Sensor& s = sensors[place];
  const sensorlink::Report& r = s.latest;
  const BoodskapSender::Status& cloud = boodskap.status(place);
  char part[480];
  snprintf(part, sizeof(part),
           "{\"id\":%u,\"product\":%u,\"mainCode\":%u,\"heard\":%s,\"stale\":%s,\"low\":%s,\"high\":%s,\"ageS\":%lu,\"batteryMv\":%u,\"charging\":%s,\"batteryLow\":%s,"
           "\"rssiDbm\":%d,\"powerDbm\":%d,\"refused\":%u,\"lorawanReady\":%s,\"wantLorawan\":%s,\"askedLorawan\":%s,\"settingsRefused\":%s,"
           "\"tokenSet\":%s,\"cloud\":{\"tried\":%s,\"code\":%d,\"waiting\":%d,\"planLimit\":%s},",
           s.saved.id, s.saved.product, s.saved.mainCode, yesNo(s.heard), yesNo(s.heard ? s.isStale() : s.isMissing()), yesNo(s.isLow()), yesNo(s.isHigh()),
           static_cast<unsigned long>(s.heard ? s.ageSeconds() : 0), r.batteryMv, yesNo(r.flags & sensorlink::kCharging), yesNo(r.flags & sensorlink::kBatteryLow),
           static_cast<int>(s.rssiDbm), r.powerDbm, s.refused, yesNo(r.flags & sensorlink::kLorawanReady), yesNo(s.wantLorawan), yesNo(s.askedLorawan),
           yesNo(s.settingsRefused), yesNo(!s.thingToken.isEmpty()), yesNo(cloud.tried), cloud.code, cloud.waiting, yesNo(cloud.planLimit));
  String body = part;
  body += "\"name\":" + jsonText(s.saved.name);
  body += String(",\"key\":\"") + (s.hasKey ? "own" : s.usesHome ? "home" : "shared") + "\",\"fellBack\":" + yesNo(s.fellBack);
  body += ",\"warnBelow\":" + (s.saved.warnBelow ? String(s.saved.lowLimit, 2) : String("null"));
  body += ",\"warnAbove\":" + (s.saved.warnAbove ? String(s.saved.highLimit, 2) : String("null"));
  body += ",\"order\":" + (s.takesOrders() ? orderJson(place) : String("null"));
  body += ",\"rule\":" + (s.takesOrders() ? ruleJson(motors[place].rule) : String("null")) + ",\"cloudOrders\":" + motors[place].cloud;
  body += ",\"values\":[";
  for (size_t i = 0; s.heard && i < r.values.count; i++) {
    const sensorlink::Item& v = r.values.list[i];
    const sensorlink::ValueKind* k = sensorlink::valueKind(v.code);
    if (i) body += ',';
    body += "{\"code\":" + String(v.code) + ",\"name\":" + jsonText(valueName(r, i)) + ",\"label\":" + jsonText(k ? String(s.nameOf(&v)) : String("Value ") + v.code);
    body += ",\"unit\":" + jsonText(k ? k->unit : "") + ",\"value\":" + valueJson(v) + (guide::said(v) ? ",\"said\":" + jsonText(guide::said(v)) : String()) + "}";
  }
  const sensorlink::Item* alarm = s.alarm();
  body += "],\"alarm\":" + (alarm ? jsonText(s.nameOf(alarm)) : String("null")) + ",\"settings\":[";
  for (size_t i = 0; i < s.settings.count; i++) {
    const sensorlink::Item& item = s.settings.list[i];
    const sensorlink::Item* wanted = s.saved.wanted.find(item.code);
    if (i) body += ',';
    body += "{\"code\":" + String(item.code) + ",\"value\":" + String(wanted ? wanted->value : item.value) + ",\"onItsWay\":" + yesNo(wanted) + "}";
  }
  body += "],\"history\":[";
  const sensorlink::ValueKind* k = sensorlink::valueKind(s.saved.mainCode);
  for (size_t i = 0; i < s.historyCount; i++) {
    if (i) body += ',';
    body += String(s.history[(s.historyNext + HISTORY - s.historyCount + i) % HISTORY], static_cast<unsigned int>(k ? k->decimals : 0));
  }
  return body + "]}";
}

// What a sensor is and what its settings mean. The page asks once for each sensor.
void sendGuide() {
  const int place = sensors.find(static_cast<uint16_t>(server.arg("id").toInt()));
  if (place < 0) return server.send(404, "text/plain", "This sensor is not known any more.");
  const Sensor& s = sensors[place];
  const guide::Product* p = guide::product(s.saved.product);
  String body = "{\"repository\":" + (p && p->repository ? jsonText(p->repository) : String("null")) + ",\"first\":" + (p && p->first ? jsonText(p->first) : String("null")) + ",\"settings\":[";
  for (size_t i = 0; i < s.settings.count; i++) {
    const uint8_t code = s.settings.list[i].code;
    const sensorlink::SettingKind* k = sensorlink::settingKind(code);
    const guide::Setting g = guide::setting(s.saved.product, code);
    if (i) body += ',';
    body += "{\"code\":" + String(code) + ",\"name\":" + jsonText(k ? k->name : "") + ",\"label\":" + jsonText(k ? String(g.label) : String("Setting ") + code);
    body += ",\"unit\":" + jsonText(g.unit) + ",\"per\":" + String(g.per) + ",\"lowest\":" + String(g.lowest) + ",\"highest\":" + String(g.highest);
    body += ",\"hint\":" + jsonText(g.hint ? g.hint : "") + ",\"choices\":" + jsonText(g.choices ? g.choices : "") + ",\"sameAsValue\":" + String(k ? k->sameAsValue : 0) + "}";
  }
  server.send(200, "application/json", body + "]}");
}

// Sent piece by piece: with many sensors the whole of it would be a large text in memory.
void sendSensors() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  String head = "{\"homeWifi\":" + jsonText(settings.homeSsid);
  head += ",\"homeAddress\":" + jsonText(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String());
  head += String(",\"boodskapOn\":") + yesNo(settings.boodskapOn) + ",\"spaceAddress\":" + jsonText(settings.spaceAddress);
  head += String(",\"publicKey\":") + yesNo(usesPublicKey()) + ",\"homeOnly\":" + yesNo(settings.homeOnly) + ",\"stranger\":" + strangerId;
  head += String(",\"places\":") + MAX_SENSORS + ",\"hasRoom\":" + yesNo(sensors.hasRoom()) + ",\"freeMemory\":" + ESP.getFreeHeap() + ",\"turnedAway\":" + turnedAway + ",\"sensors\":[";
  server.send(200, "application/json", head);
  bool first = true;
  for (size_t i = 0; i < MAX_SENSORS; i++) {
    if (packetWaiting) handlePacket();  // a sensor waits only a second for its answer
    sendOrders();
    if (!sensors[i].used()) continue;
    server.sendContent((first ? "" : ",") + sensorJson(i));
    first = false;
  }
  server.sendContent("]}");
  server.sendContent("");
}

void refuse(const char* why) { server.send(400, "text/plain", why); }

// Who may change settings: anybody on the receiver's own Wi-Fi, which has a password, and on the
// home Wi-Fi only with that same password. The extra header keeps other web sites out: a browser
// does not let them send it.
bool mayChange() {
  if (server.header("X-Receiver") != "1") {
    server.send(403, "text/plain", "Use the receiver's own page.");
    return false;
  }
  if (server.client().localIP() == WiFi.softAPIP()) return true;
  if (server.authenticate(WEB_USER, settings.apPass.c_str())) return true;
  server.requestAuthentication(BASIC_AUTH, "Sensor receiver");
  return false;
}

int placeFromRequest() {
  const int place = sensors.find(static_cast<uint16_t>(server.arg("id").toInt()));
  if (place < 0) refuse("This sensor is not known any more.");
  return place;
}

bool isPlainToken(const String& token) {
  for (const char c : token) {
    if (c <= ' ' || c > '~') return false;
  }
  return true;
}

// Reads a whole number that must be the entire text.
bool readWhole(const String& text, int32_t& out) {
  char* end;
  errno = 0;
  const long v = strtol(text.c_str(), &end, 10);
  if (text.isEmpty() || *end || errno) return false;
  out = v;
  return true;
}

// Reads an optional limit. Blank means none.
bool readLimit(const String& text, bool& used, float& out) {
  used = !text.isEmpty();
  if (!used) return true;
  char* end;
  const float v = strtof(text.c_str(), &end);
  if (*end || !isfinite(v)) return false;
  out = v;
  return true;
}

void saveSensor() {
  if (!mayChange()) return;
  const int place = placeFromRequest();
  if (place < 0) return;
  Sensor& s = sensors[place];
  SavedSensor next = s.saved;
  String name = server.arg("name"), token = server.arg("token");
  name.trim();
  token.trim();
  if (name.isEmpty() || name.length() >= sizeof(next.name)) return refuse("The name must have 1 to 32 letters.");
  if (token.length() > MAX_TOKEN || !isPlainToken(token)) return refuse("That does not look like a Thing token.");
  if (!readLimit(server.arg("below"), next.warnBelow, next.lowLimit) || !readLimit(server.arg("above"), next.warnAbove, next.highLimit)) return refuse("The limits must be numbers.");

  int32_t cloud = motors[place].cloud;
  if (s.takesOrders() && server.hasArg("cloudorders")) {
    if (!readWhole(server.arg("cloudorders"), cloud) || cloud < MotorPlace::kNothing || cloud > MotorPlace::kStartAndStop) return refuse("Choose which orders from Boodskap are obeyed.");
    if (cloud && !motors[place].cloud && motors.withCloud() >= Motors::MOST_WITH_CLOUD) return refuse("Boodskap can give orders to four motors of one receiver. More would make it slow.");
  }

  // The sensor's own settings arrive as "setting_<code>". Only real changes are sent to it.
  SettingItems wanted;
  for (size_t i = 0; i < s.settings.count; i++) {
    const sensorlink::Item& has = s.settings.list[i];
    const String field = String("setting_") + has.code;
    if (!server.hasArg(field)) continue;
    int32_t value;
    const guide::Setting g = guide::setting(s.saved.product, has.code);
    if (!readWhole(server.arg(field), value)) return refuse("The settings must be numbers.");
    if (value == has.value) continue;
    if (value < g.lowest || value > g.highest || !sensorlink::settingInRange(has.code, value)) {
      return server.send(400, "text/plain", String("Out of range: ") + g.label);
    }
    wanted.add(has.code, value);
  }
  const auto setTo = [&](uint8_t code) { return wanted.get(code, s.settings.get(code, 0)); };
  if (s.settings.find(sensorlink::kEmptyMm) && s.settings.find(sensorlink::kFullMm) && setTo(sensorlink::kEmptyMm) <= setTo(sensorlink::kFullMm)) {
    return refuse("The empty distance must be larger than the full one.");
  }
  // A motor unit counts from the last answer it got, so one lost report must not stop the motor
  const int32_t lossS = setTo(sensorlink::kLinkLossMin) * 60;
  if (lossS && lossS < setTo(sensorlink::kPeriodS) * 3) {
    return refuse("The motor would stop by itself between two reports. Stopping without the receiver has to take at least 3 times the time between reports.");
  }
  if (s.settings.count) next.wanted = wanted;
  strlcpy(next.name, name.c_str(), sizeof(next.name));

  s.saved = next;
  s.settingsSent = 0;
  s.settingsRefused = false;
  s.wantLorawan = server.arg("link") == "lorawan" && (s.latest.flags & sensorlink::kLorawanReady);
  s.askedLorawan = s.askedLorawan && s.wantLorawan;
  sensors.keepHabits(place);
  bool kept = sensors.save(place);
  kept = motors.saveCloud(place, cloud) && kept;
  if (server.arg("notoken") == "1") kept = sensors.saveToken(place, "") && kept;
  else if (!token.isEmpty()) kept = sensors.saveToken(place, token) && kept;
  if (!kept) return server.send(500, "text/plain", "The receiver could not keep these settings.");
  sendToBoodskap(place);
  server.send(200, "text/plain", next.wanted.count || s.wantLorawan ? "Saved. The sensor gets its part at its next report." : "Saved.");
  draw();
}

void forgetSensor() {
  if (!mayChange()) return;
  const int place = placeFromRequest();
  if (place < 0) return;
  // A rule must not go on with whatever has this number later
  for (size_t i = 0; i < MAX_SENSORS; i++) {
    if (!motors[i].rule.on || motors[i].rule.source != sensors[place].saved.id) continue;
    motors[i].rule.on = false;
    motors.saveRule(i);
  }
  sensors.forget(place);
  orders.forget(place);
  asks.forget(place);
  motors.forget(place);
  sendToBoodskap(place);
  turnedAway = 0;
  if (screen == place) screen = WIFI_SCREEN;
  server.send(200, "text/plain", "Forgotten. It comes back as a new one if it reports again.");
  draw();
}

// Adds a unit that has a key of its own, such as a motor unit or a button, or gives a known one its new key.
void addUnit() {
  if (!mayChange()) return;
  // The key goes through the air as it is, so only by way of the receiver's own Wi-Fi.
  if (server.client().localIP() != WiFi.softAPIP()) return refuse("For this, join the receiver's own Wi-Fi, SensorReceiver.");
  int32_t id;
  uint8_t key[sensorlink::kKeySize];
  if (!readWhole(server.arg("id"), id) || id < 1 || id > 65535) return refuse("The number must be from 1 to 65535.");
  if (!sensorlink::parseHex(server.arg("key").c_str(), key, sizeof(key))) return refuse("The key must have 32 digits, from 0 to 9 and A to F.");
  int place = sensors.find(id);
  if (place >= 0 && !sensors[place].hasKey) return refuse("A sensor has this number already. Forget it first, or give the unit another number.");
  if (place >= 0) {
    // A new key belongs to a unit that was wiped, and then its numbers start again.
    const String name = sensors[place].saved.name;
    sensors.forget(place);
    orders.forget(place);
    asks.forget(place);
    motors.forget(place);
    place = sensors.add(id, sensorlink::kMotorProduct);
    if (place >= 0) {
      strlcpy(sensors[place].saved.name, name.c_str(), sizeof(sensors[place].saved.name));
      sensors.save(place);
    }
    sendToBoodskap(place);
  } else {
    place = sensors.add(id, sensorlink::kMotorProduct);
  }
  if (place < 0) return refuse("There is no room for another unit.");
  if (!sensors.saveKey(place, key)) {
    sensors.forget(place);
    return server.send(500, "text/plain", "The receiver could not keep the key.");
  }
  server.send(200, "text/plain", "Added. It can be used after its next report.");
}

// The key of this home: shows it, takes another one, or says whether new sensors need it.
void changeHomeKey() {
  if (!mayChange()) return;
  const String action = server.arg("action");
  if (action == "only" || action == "any") {
    if (action == "only" && usesPublicKey()) {
      for (size_t i = 0; i < MAX_SENSORS; i++) {
        const Sensor& s = sensors[i];
        if (s.used() && !s.hasKey && !s.usesHome) return server.send(400, "text/plain", String("First give the home key to ") + s.saved.name + ", or forget it.");
      }
    }
    settings.homeOnly = action == "only";
    strangerId = 0;
    store.putBool("homeonly", settings.homeOnly);
    return server.send(200, "text/plain", settings.homeOnly ? "From now on a new sensor needs the home key." : "New sensors are taken with either key.");
  }
  // The key goes through the air as it is, so only by way of the receiver's own Wi-Fi.
  if (server.client().localIP() != WiFi.softAPIP()) return refuse("For this, join the receiver's own Wi-Fi, SensorReceiver.");
  if (action == "use") {
    uint8_t key[sensorlink::kKeySize];
    if (!sensorlink::parseHex(server.arg("key").c_str(), key, sizeof(key))) return refuse("The key must have 32 digits, from 0 to 9 and A to F.");
    if (sensors.withHome() > 0) return refuse("Some sensors use the present home key already, and would be lost. Forget them here first.");
    if (!saveHomeKey(key)) return server.send(500, "text/plain", "The receiver could not keep the key.");
  } else if (action != "show") {
    return refuse("Choose what to do.");
  }
  String text;
  for (const uint8_t b : settings.homeKey) {
    char two[3];
    snprintf(two, sizeof(two), "%02X", b);
    text += two;
  }
  server.send(200, "text/plain", text);
}

void giveOrder() {
  if (!mayChange()) return;
  const int place = placeFromRequest();
  if (place < 0) return;
  const String action = server.arg("action");
  if (!sensors[place].takesOrders()) return refuse("This sensor does not take orders.");
  if (action != "start" && action != "stop") return refuse("The order must be start or stop.");
  const bool start = action == "start";
  sensorlink::Items<sensorlink::kMaxOrderItems> with;
  for (const uint8_t code : {sensorlink::kSpeedSet, sensorlink::kDirectionSet}) {
    const String field = sensorlink::settingKind(code)->name;
    if (!start || !server.hasArg(field)) continue;
    int32_t value;
    if (!readWhole(server.arg(field), value) || !sensorlink::settingInRange(code, value)) return refuse("The speed or the direction is out of range.");
    with.add(code, value);
  }
  const uint8_t why = askMotor(place, start, sensorlink::kByPerson, with);
  if (why != sensorlink::kNoReason) return refuse(sensorlink::whyText(why));
  server.send(202, "text/plain", start ? "Starting..." : "Stopping...");
}

// The rule that lets a sensor start and stop a motor.
void changeRule() {
  if (!mayChange()) return;
  const int place = placeFromRequest();
  if (place < 0) return;
  if (!sensors[place].takesOrders()) return refuse("This sensor does not take orders.");
  MotorPlace& m = motors[place];
  const String action = server.arg("action");
  if (action == "continue") {
    motors.hold(place, false);
    return server.send(200, "text/plain", "The rule goes on. The motor can start at the sensor's next report.");
  }
  if (action == "off") {
    m.rule.on = false;
    if (!motors.saveRule(place)) return server.send(500, "text/plain", "The receiver could not keep this.");
    return server.send(200, "text/plain", "Off. If the motor runs now, it goes on until somebody stops it.");
  }
  if (action != "save") return refuse("Choose what to do.");
  if (sensors[place].saved.product == sensorlink::kReversingProduct) return refuse("This motor needs a direction for each start, which a rule cannot give.");

  SavedRule next = {};
  int32_t id, code;
  bool hasStart, hasStop;
  if (!readWhole(server.arg("source"), id) || !readWhole(server.arg("code"), code)) return refuse("Choose a sensor first.");
  const int source = sensors.find(static_cast<uint16_t>(id));
  const sensorlink::ValueKind* kind = sensorlink::valueKind(static_cast<uint8_t>(code));
  if (id < 1 || id > 65535 || source < 0 || sensors[source].hasKey || code < 1 || code > 255 || !kind || kind->yesNo) return refuse("The rule cannot go by that reading.");
  if (!readLimit(server.arg("start"), hasStart, next.startAt) || !readLimit(server.arg("stop"), hasStop, next.stopAt) || !hasStart || !hasStop) return refuse("Fill in both numbers.");
  if (!ruleMakesSense(next.startAt, next.stopAt)) return refuse("The two numbers must be different.");
  if (server.arg("agree") != "1") return refuse("Tick that you know that the motor then starts by itself.");
  if (usesPublicKey() && !sensors[source].usesHome) return refuse("First give this sensor the home key, see \"Add a sensor\" below. With the published key anybody nearby could pose as this sensor and start the motor.");
  next.on = true;
  next.source = id;
  next.code = code;
  m.rule = next;
  m.keeper = RuleKeeper();
  if (!motors.saveRule(place)) return server.send(500, "text/plain", "The receiver could not keep this.");
  server.send(200, "text/plain", "On. It begins with the sensor's next report.");
}

void saveReceiver() {
  if (!mayChange()) return;
  const String ssid = server.arg("ssid"), pass = server.arg("pass");
  String address = server.arg("space");
  const bool on = server.arg("boodskap") == "1";
  address.trim();
  while (address.endsWith("/")) address.remove(address.length() - 1);
  if (ssid.length() > 32 || pass.length() > 63 || (pass.length() > 0 && pass.length() < 8)) return refuse("The Wi-Fi password must have 8 to 63 letters.");
  if (address.length() > 200 || !isPlainToken(address)) return refuse("That does not look like a Space address.");
  if (!address.isEmpty() && !address.startsWith("https://")) return refuse("The Space address must begin with https://");
  if (on && address.isEmpty()) return refuse("Fill in the Space address first.");

  String said = "Saved.";
  if (address != settings.spaceAddress) {
    // Tokens belong to one Space. Without this, a wrong address would be handed the old Space's tokens.
    bool hadTokens = false;
    for (size_t i = 0; i < MAX_SENSORS; i++) {
      if (!sensors[i].used() || sensors[i].thingToken.isEmpty()) continue;
      hadTokens = true;
      sensors.saveToken(i, "");
      motors.saveCloud(i, MotorPlace::kNothing);
    }
    if (hadTokens) said += " The Space is a different one, so fill in each sensor's Thing token again.";
    settings.spaceAddress = address;
    store.putString("space", address);
  }
  if (on != settings.boodskapOn) {
    settings.boodskapOn = on;
    store.putBool("cloud", on);
  }
  for (size_t i = 0; i < MAX_SENSORS; i++) sendToBoodskap(i);

  const bool newWifi = ssid != settings.homeSsid || pass.length() > 0;
  if (newWifi) {
    settings.homeSsid = ssid;
    settings.homePass = pass;
    store.putString("ssid", ssid);
    store.putString("pass", pass);
  }
  server.send(200, "text/plain", said);
  if (newWifi) {
    delay(200);  // let the answer leave first
    WiFi.disconnect();
    if (!ssid.isEmpty()) WiFi.begin(ssid.c_str(), pass.c_str());
  }
}

// ---------- LoRa ----------

void answer(Sensor& s, const sensorlink::Report& report) {
  sensorlink::Answer a;
  a.nodeId = report.nodeId;
  a.sequence = report.sequence;
  a.snrDb = static_cast<int8_t>(constrain(s.snrDb, -30.0f, 30.0f));
  a.command = s.wantLorawan ? sensorlink::kUseLorawan : sensorlink::kNoCommand;
  a.settings = s.saved.wanted;
  a.describe = s.settings.count == 0;  // not told since this receiver started
  uint8_t out[sensorlink::kMaxAnswerSize];
  const size_t size = sensorlink::encode(a, s.hasKey ? s.key : s.usesHome ? settings.homeKey : LINK_KEY, out);
  delay(40);  // the sensor needs a moment to start listening
  radio.transmit(out, size);
  if (s.wantLorawan) {
    s.askedLorawan = true;
    s.askedInRestart = report.sequence >> 16;
  }
}

void handleReport(const sensorlink::Report& report, bool withHome) {
  int place = sensors.find(report.nodeId);
  if (place < 0) {
    place = sensors.add(report.nodeId, report.product);
    if (place < 0) {
      if (turnedAway < UINT16_MAX) turnedAway++;
      return;
    }
    if (sensors.count() == 1) screen = place;
  }
  Sensor& s = sensors[place];
  const sensorlink::Order order = sensorlink::orderOf(report.sequence, s.lastSequence);
  if (order == sensorlink::Order::kOld) {
    if (s.refused < UINT16_MAX) s.refused++;
    return;
  }
  s.rssiDbm = radio.getRSSI();
  s.snrDb = radio.getSNR();
  const bool isNew = order == sensorlink::Order::kNew;
  bool changed = false;
  if (isNew) {
    // A sensor that was asked to move restarts to do so. If it reports here after that restart, it
    // came back, so it is not sent away again.
    if (s.askedLorawan && (report.sequence >> 16) != s.askedInRestart) s.wantLorawan = s.askedLorawan = false;
    if (report.settings.count) changed = s.learn(report.settings);
    if (s.saved.wanted.count && s.settingsSent < UINT8_MAX) s.settingsSent++;
  }
  // From its first message with the home key on, the shared one does not count any more
  const bool firstWithHome = withHome && !s.usesHome;
  if (withHome) {
    s.usesHome = true;
    s.fellBack = false;
  }
  // Answered before anything slow. The sensor repeats a report whose answer it missed: it is
  // answered again, but counted once.
  answer(s, report);
  if (firstWithHome) sensors.saveHome(place);
  sensors.keepHabits(place);
  if (!isNew) return;

  sensors.accept(place, report.sequence);
  s.latest = report;
  s.heard = true;
  if (s.hasKey && s.saved.product != report.product) {
    s.becomes(report.product);
    changed = true;
  }
  if (s.takesOrders()) asks.reported(place, report, millis());
  if (s.chooseMain() || changed) sensors.save(place);
  s.heardAtUs = esp_timer_get_time();
  s.refused = 0;
  s.remember();
  tellRules(s);
  sendToBoodskap(place);
  Serial.printf("%s #%lu %s\n", s.saved.name, static_cast<unsigned long>(report.sequence), messageFor(s).c_str());
  draw();
}

// A wireless button asks how its motor is, or for a start or a stop.
void handleAsk(size_t button, const sensorlink::UnitOrder& ask) {
  // A number that was changed on the page counts at once, not only when the button has fetched it
  const int32_t number = sensors[button].saved.wanted.get(sensorlink::kMotorNumber, ask.with.get(sensorlink::kMotorNumber, 0));
  int motor = number > 0 && number <= UINT16_MAX ? sensors.find(number) : -1;
  if (motor < 0 || !sensors[motor].takesOrders()) motor = Asks::kNoMotor;
  const bool lately = motor >= 0 && sensors[motor].heard && !sensors[motor].isStale();
  const auto give = [](size_t place, uint8_t action) {
    return askMotor(place, action == sensorlink::kStart, sensorlink::kByButton, sensorlink::Items<sensorlink::kMaxOrderItems>());
  };
  const sensorlink::UnitReply reply = asks.take(button, ask, motor, lately, orders, millis(), esp_random(), give);
  uint8_t out[sensorlink::kReplySize];
  const size_t size = sensorlink::encode(reply, sensors[button].key, out);
  delay(40);  // the button needs a moment to start listening
  radio.transmit(out, size);
  if (motor >= 0 && asks.wantsNews(motor, millis())) orders.look(motor, esp_random());
}

void handlePacket() {
  packetWaiting = false;
  radioHeardAt = millis();
  uint8_t data[sensorlink::kMaxReportSize];
  const size_t size = radio.getPacketLength();
  if (size > 0 && size <= sizeof(data) && radio.readData(data, size) == RADIOLIB_ERR_NONE) {
    // A unit with a key of its own is only believed with that key.
    const int place = sensors.find(sensorlink::claimedNode(data, size));
    const bool ownKey = place >= 0 && sensors[place].hasKey;
    sensorlink::Report report;
    sensorlink::UnitReply reply;
    sensorlink::UnitOrder ask;
    if (!ownKey) {
      const LinkKeys keys = {settings.homeKey, LINK_KEY, settings.homeOnly};
      switch (hearReport(data, size, place < 0 ? nullptr : &sensors[place], keys, report)) {
        case Heard::kWithHome: handleReport(report, true); break;
        case Heard::kWithShared: handleReport(report, false); break;
        case Heard::kFellBack: sensors[place].fellBack = true; break;
        case Heard::kStranger: strangerId = report.nodeId; break;
        case Heard::kNothing: break;
      }
    } else if (sensorlink::decode(data, size, sensors[place].key, report)) {
      handleReport(report, false);
    } else if (sensors[place].saved.product == sensorlink::kMotorButtonProduct) {
      if (sensorlink::decode(data, size, sensors[place].key, ask)) handleAsk(place, ask);
    } else if (sensorlink::decode(data, size, sensors[place].key, reply) && orders.isAwaited(place, reply)) {
      asks.replied(place, reply, millis());
      orders.replied(place, reply, millis(), esp_random());
    }
  }
  packetWaiting = false;  // sending the answer also raises the interrupt
  radioReady = radio.startReceive() == RADIOLIB_ERR_NONE;
}

// Sends the next order that is due, if there is one.
void sendOrders() {
  size_t place;
  sensorlink::UnitOrder order;
  asks.tick(millis());
  if (!radioReady || packetWaiting || !orders.due(millis(), esp_random(), place, order)) return;
  order.nodeId = sensors[place].saved.id;
  uint8_t out[sensorlink::kMaxOrderSize];
  const size_t size = sensorlink::encode(order, sensors[place].key, out);
  radio.transmit(out, size);
  orders.sent(place, millis());
  packetWaiting = false;  // sending raises the interrupt as well
  radioReady = radio.startReceive() == RADIOLIB_ERR_NONE;
}

// Starts the radio, or starts it again from the beginning, and listens.
void startRadio() {
  radioTriedAt = radioHeardAt = millis();
  ConfigLoRa_t lora;
  lora.frequency = LORA_HZ;
  lora.bandwidth = LORA_BANDWIDTH_HZ;
  lora.spreadingFactor = LORA_SPREADING;
  lora.codingRate = LORA_CODING;
  lora.syncWord = LORA_SYNC;
  lora.preambleLength = LORA_PREAMBLE;
  lora.power = ANSWER_POWER_DBM;
  radio.tcxoVoltage = RadioLibTCXOVoltage_t::Voltage1V8;
  int state = radio.begin(lora);
  if (state == RADIOLIB_ERR_NONE) {
    radio.setDio2AsRfSwitch(true);
    radio.setCRC(2);
    radio.setRxBoostedGainMode(true);
    radio.setIrqAction(onPacket);
    packetWaiting = false;
    state = radio.startReceive();
  }
  radioReady = state == RADIOLIB_ERR_NONE;
  if (!radioReady) Serial.printf("Radio fault, error %d\n", state);
}

void lookAfterRadio() {
  if (!radioReady ? millis() - radioTriedAt > RADIO_RETRY_MS : !packetWaiting && millis() - radioHeardAt > RADIO_QUIET_MS) startRadio();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, HIGH);
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(OLED_POWER_PIN, OUTPUT);
  digitalWrite(OLED_POWER_PIN, LOW);  // LOW switches the display on
  delay(50);
  display.begin();
  loadSettings();
  // Another program may have left something else in this part of the flash
  const esp_err_t part = nvs_flash_init_partition("sensors");
  if (part == ESP_ERR_NVS_NO_FREE_PAGES || part == ESP_ERR_NVS_NEW_VERSION_FOUND) nvs_flash_erase_partition("sensors");
  sensors.begin();
  motors.begin();

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  makeApPassword();
  makeHomeKey();
  WiFi.softAP(AP_NAME, settings.apPass.c_str());
  WiFi.setAutoReconnect(true);
  if (!settings.homeSsid.isEmpty()) WiFi.begin(settings.homeSsid.c_str(), settings.homePass.c_str());
  configTime(0, 0, "pool.ntp.org", "time.google.com");  // the date is needed to check who Boodskap's server is
  boodskap.begin();
  for (size_t i = 0; i < MAX_SENSORS; i++) {
    if (motors[i].cloud) sendToBoodskap(i);  // ask for orders from the beginning
  }

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/api/sensors", HTTP_GET, sendSensors);
  server.on("/api/guide", HTTP_GET, sendGuide);
  server.on("/api/homekey", HTTP_POST, changeHomeKey);
  server.on("/api/sensor", HTTP_POST, saveSensor);
  server.on("/api/forget", HTTP_POST, forgetSensor);
  server.on("/api/unit", HTTP_POST, addUnit);
  server.on("/api/order", HTTP_POST, giveOrder);
  server.on("/api/rule", HTTP_POST, changeRule);
  server.on("/api/receiver", HTTP_POST, saveReceiver);
  const char* wanted[] = {"X-Receiver"};
  server.collectHeaders(wanted, 1);
  server.begin();

  SPI.begin(LORA_SCK_PIN, LORA_MISO_PIN, LORA_MOSI_PIN, LORA_CS_PIN);
  startRadio();
  draw();

  // If the loop ever hangs, the chip starts again. Sending to Boodskap has a task of its own and may
  // take longer.
  const esp_task_wdt_config_t watchdog = {.timeout_ms = WATCHDOG_MS, .idle_core_mask = 0, .trigger_panic = true};
  if (esp_task_wdt_reconfigure(&watchdog) != ESP_OK) esp_task_wdt_init(&watchdog);
  esp_task_wdt_add(nullptr);
}

// What to beep about, for the Warner: each sensor in trouble, and each silent sensor that looks after
// people. The last word of a sensor that has gone silent still counts.
// someMissing: any sensor is silent.
Warner::Bits troubledSensors(bool& someMissing) {
  static_assert(MAX_SENSORS <= 64, "one bit for each sensor");
  Warner::Bits bits;
  someMissing = false;
  for (size_t i = 0; i < MAX_SENSORS; i++) {
    const Sensor& s = sensors[i];
    if (!s.used()) continue;
    if (s.alarm() || s.isLow() || s.isHigh()) bits.trouble |= 1ULL << i;
    if (!s.isMissing()) continue;
    someMissing = true;
    if (s.looksAfterPeople()) bits.silence |= 1ULL << i;
  }
  return bits;
}

void loop() {
  esp_task_wdt_reset();
  if (packetWaiting) handlePacket();
  followCloudOrders();
  static uint32_t rulesAt = 0;
  if (millis() - rulesAt >= 1000) {
    rulesAt = millis();
    followRules();
  }
  sendOrders();
  lookAfterRadio();
  server.handleClient();

  static bool wasPressed = false;
  static uint32_t changedAt = 0;
  const bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed != wasPressed && millis() - changedAt > 40) {
    changedAt = millis();
    wasPressed = pressed;
    if (pressed) {
      warner.silence();
      nextScreen(true);
      screenChangedAt = millis();
      holdScreenMs = 60000;
      draw();
    }
  }

  bool someMissing;
  const Warner::Bits troubled = troubledSensors(someMissing);
  warner.update(troubled, someMissing || !radioReady, millis());
  digitalWrite(BUZZER_PIN, warner.buzzer && BEEP_ON_WARNING ? LOW : HIGH);
  digitalWrite(LIGHT_PIN, warner.light ? HIGH : LOW);

  static uint32_t drawnAt = 0;
  if (sensors.count() > 0 && millis() - screenChangedAt > holdScreenMs) {
    // Left alone, the display goes round the sensors.
    nextScreen(false);
    screenChangedAt = millis();
    holdScreenMs = 6000;
    drawnAt = 0;
  }
  if (millis() - drawnAt > 5000) {
    drawnAt = millis();
    draw();
  }
  delay(2);
}
