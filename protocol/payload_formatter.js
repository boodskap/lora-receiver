// Payload formatter for every sensor that speaks sensor_link.h, for The Things Stack and
// ChirpStack 4.
// The Things Stack: End device > Payload formatters > Custom JavaScript formatter, for both
// uplink and downlink. ChirpStack: Device profile > Codec > JavaScript functions.
//
// Settings can be sent to a sensor as JSON, one or more at a time:
//   {"period_minutes": 15}
//   {"empty_mm": 1300, "full_mm": 300}     or any other setting the sensor has
//   {"link": "receiver"}                   go back to the home receiver

// The same codes as in sensor_link.h: name, suffix, decimals, and whether it is a yes or no
var VALUES = {
  1: ["distance", "_mm", 0], 2: ["level", "_percent", 1], 3: ["volume", "_litres", 0], 4: ["temperature", "_c", 1],
  5: ["humidity", "_percent", 1], 6: ["air_pressure", "_hpa", 1], 7: ["weight", "_kg", 3], 8: ["voltage", "_mv", 0],
  9: ["current", "_ma", 0], 10: ["power", "_w", 1], 11: ["energy", "_kwh", 3], 12: ["flow", "_lpm", 2], 13: ["count", "", 0],
  14: ["open", "", 0, true], 15: ["leak", "", 0, true], 16: ["motion", "", 0, true], 17: ["running", "", 0, true],
  18: ["light", "_lux", 0], 19: ["co2", "_ppm", 0], 20: ["pm2_5", "", 1], 21: ["soil_moisture", "_percent", 1], 22: ["ph", "", 2],
  23: ["dissolved_solids", "_ppm", 0], 24: ["rain", "_mm", 1], 25: ["liquid_pressure", "_kpa", 1],
  26: ["running_dry", "", 0, true], 27: ["left_on", "", 0, true], 28: ["run_time", "_min", 0], 29: ["needs_water", "", 0, true],
  30: ["used_24h", "_litres", 0], 31: ["total", "_litres", 0], 32: ["days_left", "", 0], 33: ["gas_left", "_kg", 3],
  34: ["freezer_temperature", "_c", 1], 35: ["warmest", "_c", 1], 36: ["warm", "_min", 0], 37: ["alarm", "", 0, true],
  38: ["uv_index", "", 1], 39: ["wind_speed", "_kmh", 1], 40: ["wind_gust", "_kmh", 1], 41: ["wind_direction", "_degrees", 0], 42: ["noise", "_db", 1],
  43: ["noise_peak", "_db", 1], 44: ["lightning_distance", "_km", 0], 45: ["mains_on", "", 0, true], 46: ["power_cut", "", 0, true],
  47: ["outage", "_min", 0], 48: ["called", "", 0, true], 49: ["full", "", 0, true], 50: ["finished", "", 0, true], 51: ["missed", "", 0, true],
  52: ["disturbed", "", 0, true], 53: ["left_open", "", 0, true], 54: ["water_high", "", 0, true], 55: ["water_low", "", 0, true],
  56: ["refill", "", 0, true], 57: ["mould_risk", "", 0, true], 58: ["stuffy", "", 0, true], 59: ["arrived", "", 0, true],
  60: ["presence", "", 0, true], 61: ["vehicle", "", 0, true], 62: ["hot_water", "", 0, true], 63: ["watering", "", 0, true],
  64: ["water_given", "_ml", 0], 65: ["cooling", "_c", 1], 66: ["rain_24h", "_mm", 1], 67: ["rain_rate", "_mmh", 1], 68: ["pm1", "", 1],
  69: ["pm10", "", 1], 70: ["energy_today", "_kwh", 3], 71: ["latitude", "", 5], 72: ["longitude", "", 5], 73: ["signal_noise", "_db", 0],
  74: ["gas", "_lel_percent", 1], 75: ["gas_leak", "", 0, true], 76: ["smoke", "", 0, true], 77: ["co", "_ppm", 0], 78: ["co_alarm", "", 0, true], 79: ["fallen", "", 0, true], 80: ["pulse", "_bpm", 0], 81: ["oxygen", "_percent", 1], 82: ["breathing", "_per_min", 1], 83: ["in_bed", "", 0, true], 84: ["switched_on", "", 0, true], 85: ["sensor_fault", "", 0, true], 86: ["photos", "", 0], 87: ["position_age", "_min", 0],
  88: ["register_1", "", 3], 89: ["register_2", "", 3], 90: ["register_3", "", 3], 91: ["register_4", "", 3], 92: ["loop_current", "_ma", 2],
  93: ["scaled_value", "", 2], 94: ["rate", "_per_min", 2], 95: ["speed", "_rpm", 1], 96: ["coldest", "_c", 1], 97: ["vibration", "_mms", 2],
  98: ["bearing_vibration", "_g", 3], 99: ["learning", "", 0, true], 100: ["pressure_difference", "_pa", 1], 101: ["clogged", "", 0, true], 102: ["tilt", "_degrees", 2],
  103: ["tilt_change", "_degrees", 2], 104: ["depth_1", "_c", 1], 105: ["depth_2", "_c", 1], 106: ["depth_3", "_c", 1], 107: ["depth_4", "_c", 1],
  108: ["depth_5", "_c", 1], 109: ["gap", "_mm", 2], 110: ["gap_change", "_mm", 2], 111: ["core_temperature", "_c", 1], 112: ["surface_temperature", "_c", 1],
  113: ["temperature_difference", "_c", 1], 114: ["rising", "_mmh", 0], 115: ["shock", "_g", 1], 116: ["stored", "", 0], 117: ["reading_age", "_min", 0],
  118: ["moving", "", 0, true], 119: ["checked_in", "", 0, true], 120: ["card", "", 0], 121: ["round_missed", "", 0, true], 122: ["run_hours", "_h", 1],
  123: ["service_due", "", 0, true], 124: ["lamp_on", "", 0, true], 125: ["lamp_fault", "", 0, true], 126: ["pipe_potential", "_mv", 0], 127: ["conductivity", "_us_cm", 0],
  128: ["orp", "_mv", 0], 129: ["turbidity", "_ntu", 1], 130: ["voc_index", "", 0], 131: ["nox_index", "", 0], 132: ["people_in", "", 0],
  133: ["people_out", "", 0], 134: ["inside", "", 0], 135: ["crowded", "", 0, true], 136: ["dissolved_oxygen", "_mg_l", 2], 137: ["oxygen_saturation", "_percent", 1],
  138: ["activity", "_percent", 1], 139: ["still", "_min", 0], 140: ["ammonia", "_ppm", 1], 141: ["hydrogen_sulfide", "_ppm", 1], 142: ["chlorine", "_ppm", 2],
  143: ["air_oxygen", "_percent", 1], 144: ["fuel", "_percent", 1], 145: ["engine_temperature", "_c", 1], 146: ["fault_codes", "", 0], 147: ["engine_warning", "", 0, true],
  148: ["trip", "_km", 1], 149: ["tyre_1", "_kpa", 0], 150: ["tyre_2", "_kpa", 0], 151: ["tyre_3", "_kpa", 0], 152: ["tyre_4", "_kpa", 0],
  153: ["tyre_5", "_kpa", 0], 154: ["tyre_6", "_kpa", 0], 155: ["tyre_low", "", 0, true], 156: ["tyre_temperature_1", "_c", 0], 157: ["tyre_temperature_2", "_c", 0],
  158: ["tyre_temperature_3", "_c", 0], 159: ["tyre_temperature_4", "_c", 0], 160: ["tyre_temperature_5", "_c", 0], 161: ["tyre_temperature_6", "_c", 0], 162: ["phase_1", "_a", 1],
  163: ["phase_2", "_a", 1], 164: ["phase_3", "_a", 1], 165: ["tag_1", "_dbm", 0], 166: ["tag_2", "_dbm", 0], 167: ["tag_3", "_dbm", 0],
  168: ["tag_4", "_dbm", 0], 169: ["tag_5", "_dbm", 0], 170: ["tag_6", "_dbm", 0], 171: ["lean_x", "_degrees", 2], 172: ["lean_y", "_degrees", 2],
  173: ["remote_allowed", "", 0, true], 174: ["tripped", "", 0, true], 175: ["not_obeyed", "", 0, true], 176: ["refused", "", 0], 177: ["starts_24h", "", 0],
  178: ["supply_fault", "", 0, true], 179: ["speed", "_percent", 1], 180: ["direction", "", 0], 181: ["ask_motor", "", 0], 182: ["at_end", "", 0],
  183: ["jammed", "", 0, true]
};
var SETTINGS = {
  period_s: [1, 60, 43200], empty_mm: [2, 31, 100000], full_mm: [3, 30, 99999], capacity_litres: [4, 1, 1000000],
  offset: [5, -1000000, 1000000], scale_per_mille: [6, 1, 1000000], threshold: [7, -1000000, 1000000],
  buzzer: [8, 0, 1], normal_ma: [9, 0, 100000], dry_percent: [10, 10, 95], max_run_min: [11, 1, 1440], dry_mv: [12, 0, 3300],
  wet_mv: [13, 0, 3300], quiet_minutes: [14, 20, 720], run_litres: [15, 10, 100000], empty_weight_g: [16, 1000, 60000],
  full_gas_g: [17, 500, 50000], pulses_per_kwh: [18, 0, 100000], mains_volts: [19, 100, 480], clamp_1_percent: [20, 1, 200],
  clamp_2_percent: [21, 1, 200], clamp_3_percent: [22, 1, 200],
  fridge_high_c: [23, -30, 30], fridge_low_c: [24, -30, 30], freezer_high_c: [25, -40, 10], alarm_delay_min: [26, 1, 720],
  door_delay_min: [27, 0, 120],
  rain_um_per_tip: [28, 50, 2000], wind_mm_per_turn: [29, 100, 20000], height_m: [30, 0, 6000], co2_high_ppm: [31, 400, 5000], hold_min: [32, 1, 240],
  empty_container_g: [33, 0, 100000], full_container_g: [34, 100, 200000], refill_g: [35, 0, 100000], expected_hours: [36, 1, 72], hot_c: [37, 30, 80],
  high_c: [38, -40, 125], low_c: [39, -40, 125], least_cooling_c: [40, 1, 25], sensitivity: [41, 1, 10], low_mv: [42, 0, 100000],
  low_kpa: [43, 0, 2000], high_ppm: [44, 0, 5000], water_seconds: [45, 1, 3600], water_below_percent: [46, 0, 100], still_min: [47, 1, 60],
  switch_on: [48, 0, 1], high_gas_percent: [49, 1, 50], high_co_ppm: [50, 10, 400], low_pulse: [51, 20, 200], high_pulse: [52, 40, 250], low_oxygen_percent: [53, 50, 100],
  register_1: [54, 0, 49965535], register_2: [55, 0, 49965535], register_3: [56, 0, 49965535], register_4: [57, 0, 49965535], modbus_address: [58, 1, 247],
  modbus_baud: [59, 1200, 115200], modbus_parity: [60, 0, 2], value_at_4ma: [61, -100000000, 100000000], value_at_20ma: [62, -100000000, 100000000], low_value: [63, -100000000, 100000000],
  high_value: [64, -100000000, 100000000], warm_up_s: [65, 1, 60], pulses_per_unit: [66, 1, 1000000], pulses_per_turn: [67, 0, 10000], debounce_ms: [68, 0, 1000],
  probe_type: [69, 1, 20], probe_high_c: [70, -270, 1800], probe_low_c: [71, -270, 1800], high_vibration: [72, 0, 10000], warn_percent: [73, 110, 1000],
  learn: [74, 0, 1], zero_again: [75, 0, 1000], clogged_pa: [76, 0, 500], low_pa: [77, 0, 500], high_humidity_percent: [78, 10, 100],
  high_tilt: [79, 1, 9000], high_gap_um: [80, 10, 100000], high_difference_c: [81, 1, 60], high_water_mm: [82, 30, 100000], high_rise_mmh: [83, 10, 100000],
  high_shock_g: [84, 1, 400], round_min: [85, 10, 10080], service_hours: [86, 1, 20000], clamp_amps: [87, 5, 5000], high_amps: [88, 1, 5000],
  dark_lux: [89, 1, 10000], lamp_ma: [90, 1, 100000], protected_mv: [91, -5000, 0], overprotected_mv: [92, -5000, 0], most_inside: [93, 1, 10000],
  low_water_oxygen: [94, 1, 200], salinity_ppt: [95, 0, 45], still_alarm_min: [96, 10, 10080], gas_type: [97, 1, 4], high_gas_ppb: [98, 10, 1000000],
  low_air_oxygen: [99, 100, 209], high_air_oxygen: [100, 209, 300], tag_number_1: [101, 0, 16777215], tag_number_2: [102, 0, 16777215], tag_number_3: [103, 0, 16777215],
  tag_number_4: [104, 0, 16777215], tag_number_5: [105, 0, 16777215], tag_number_6: [106, 0, 16777215], calibrate_ph: [107, 0, 1400], calibrate_us_cm: [108, 0, 200000],
  calibrate_orp_mv: [109, -1000, 1000], calibrate: [110, 0, 1000000], cell_pa_per_ppm: [111, 1, 10000000], expansion: [112, 0, 50],
  rest_s: [113, 0, 7200], most_starts: [114, 1, 500], link_loss_min: [115, 0, 1440], proof_s: [116, 1, 120], speed_set: [117, 0, 1000],
  direction_set: [118, -1, 1], motor_ma: [119, 0, 2000000], motor_number: [120, 0, 65535], reverse_pause_s: [121, 1, 600]
};

// Reads a code and its value, 7 bits at a time, from b at position i. Returns null if it is cut off.
function readItem(b, i) {
  var code = b[i++];
  var v = 0;
  for (var k = 1; ; k *= 128) {
    if (i >= b.length || k > 268435456) return null;
    v += (b[i] & 127) * k;
    if (b[i++] < 128) break;
  }
  return { code: code, value: v % 2 === 1 ? -(v + 1) / 2 : v / 2, next: i };
}

function writeItem(bytes, code, value) {
  bytes.push(code);
  var v = value < 0 ? -value * 2 - 1 : value * 2;
  while (v >= 128) {
    bytes.push((v % 128) + 128);
    v = Math.floor(v / 128);
  }
  bytes.push(v);
}

function decodeUplink(input) {
  var b = input.bytes;
  if (b.length < 4 || b[0] !== 1) return { errors: ["Not a message of these sensors"] };
  var data = {};
  var seen = {};
  for (var i = 4; i < b.length; ) {
    var item = readItem(b, i);
    if (!item) return { errors: ["The message is cut off"] };
    i = item.next;
    var kind = VALUES[item.code] || ["value_" + item.code, "", 0];
    seen[item.code] = (seen[item.code] || 0) + 1;
    var name = kind[0] + (seen[item.code] > 1 ? "_" + seen[item.code] : "") + kind[1];
    data[name] = kind[3] ? item.value !== 0 : item.value / Math.pow(10, kind[2]);
  }
  var battery = b[2] + b[3] * 256;
  if (battery > 0) {
    data.battery_mv = battery;
    data.charging = (b[1] & 1) !== 0;
    data.battery_low = (b[1] & 2) !== 0;
  }
  return { data: data };
}

function encodeDownlink(input) {
  var links = { receiver: 2, lorawan: 1 };
  var bytes = [0];
  var errors = [];
  for (var name in input.data) {
    var value = input.data[name];
    if (name === "link") {
      if (links[value]) bytes[0] = links[value];
      else errors.push('link must be "receiver" or "lorawan"');
      continue;
    }
    if (name === "period_minutes") {
      name = "period_s";
      value = value * 60;
    }
    var kind = SETTINGS[name];
    value = Number(value);
    if (!kind) errors.push("There is no setting called " + name);
    else if (Math.floor(value) !== value || value < kind[1] || value > kind[2]) errors.push(name + " must be a whole number from " + kind[1] + " to " + kind[2]);
    else writeItem(bytes, kind[0], value);
  }
  if (errors.length === 0 && bytes.length === 1 && bytes[0] === 0) errors.push("There is nothing to send");
  if (errors.length > 0) return { bytes: [], errors: errors };
  return { bytes: bytes, fPort: 1 };
}

function decodeDownlink(input) {
  var b = input.bytes;
  var data = {};
  if (b[0] === 1) data.link = "lorawan";
  if (b[0] === 2) data.link = "receiver";
  for (var i = 1; i < b.length; ) {
    var item = readItem(b, i);
    if (!item) return { errors: ["The message is cut off"] };
    i = item.next;
    var name = "setting_" + item.code;
    for (var known in SETTINGS) if (SETTINGS[known][0] === item.code) name = known;
    data[name] = item.value;
  }
  return { data: data };
}
