// Runs on a computer: tests/run.sh
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");

const read = (name) => fs.readFileSync(path.join(__dirname, "../protocol", name), "utf8");
const { decodeUplink, encodeDownlink, decodeDownlink, VALUES, SETTINGS, readItem, writeItem } = new Function(
  read("payload_formatter.js") + "; return { decodeUplink, encodeDownlink, decodeDownlink, VALUES, SETTINGS, readItem, writeItem };",
)();

// The tables say the same as sensor_link.h
const header = read("sensor_link.h");
const table = (name) => header.match(new RegExp(name + "\\[\\] = \\{([\\s\\S]*?)\\n\\};"))[1];
const values = [...table("kValueKinds").matchAll(/\{(\d+), "([^"]*)", "([^"]*)", "[^"]*", "[^"]*", (\d+), (true|false), (?:true|false)\}/g)];
assert.strictEqual(values.length, Object.keys(VALUES).length);
for (const [, code, name, suffix, decimals, yesNo] of values) {
  assert.deepStrictEqual([...VALUES[code].slice(0, 3), !!VALUES[code][3]], [name, suffix, +decimals, yesNo === "true"]);
}
const settings = [...table("kSettingKinds").matchAll(/\{(\d+), "([^"]*)", "[^"]*", "[^"]*", (-?\d+), (-?\d+), \d+\}/g)];
assert.strictEqual(settings.length, Object.keys(SETTINGS).length);
for (const [, code, name, low, high] of settings) assert.deepStrictEqual(SETTINGS[name], [+code, +low, +high]);

// The same bytes as in test_sensor_link.cpp
const up = [1, 1, 0xb5, 0x0f, 2, 0xd0, 0x07, 1, 0xd8, 0x0c, 3, 0xd0, 0x07, 4, 0x45];
assert.deepStrictEqual(decodeUplink({ bytes: up, fPort: 1 }).data, {
  level_percent: 48.8, distance_mm: 812, volume_litres: 488, temperature_c: -3.5, battery_mv: 4021, charging: true, battery_low: false,
});
assert.deepStrictEqual(decodeUplink({ bytes: [1, 0, 0, 0, 4, 2, 4, 4, 15, 2, 250, 6] }).data, { temperature_c: 0.1, temperature_2_c: 0.2, leak: true, value_250: 3 });
assert.ok(decodeUplink({ bytes: up.slice(0, 6) }).errors);
assert.ok(decodeUplink({ bytes: [9, 0, 0, 0] }).errors);

const sent = encodeDownlink({ data: { period_minutes: 15, link: "receiver", empty_mm: 1300 } });
assert.deepStrictEqual(sent, { bytes: [2, 1, 0x88, 0x0e, 2, 0xa8, 0x14], fPort: 1 });
assert.deepStrictEqual(decodeDownlink({ bytes: sent.bytes }).data, { period_s: 900, link: "receiver", empty_mm: 1300 });
for (const wrong of [{}, { period_minutes: 0 }, { period_minutes: "x" }, { empty_mm: 1.5 }, { link: "wifi" }, { colour: 3 }]) {
  assert.ok(encodeDownlink({ data: wrong }).errors, JSON.stringify(wrong));
}
for (const v of [0, 1, -1, 63, 64, -64, -65, 2147483647, -2147483648]) {
  const bytes = [];
  writeItem(bytes, 5, v);
  assert.strictEqual(readItem(bytes, 0).value, v);
  assert.strictEqual(readItem(bytes, 0).next, bytes.length);
}
console.log("Payload formatter: all checks passed");
