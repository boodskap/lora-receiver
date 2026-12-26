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
    {38, "uv_index", "", "UV index", "", 1, false, false},
    {39, "wind_speed", "_kmh", "Wind", "km/h", 1, false, false},
    {40, "wind_gust", "_kmh", "Strongest gust", "km/h", 1, false, false},
    {41, "wind_direction", "_degrees", "Wind from", "°", 0, false, false},
    {42, "noise", "_db", "Noise", "dB", 1, false, false},
    {43, "noise_peak", "_db", "Loudest", "dB", 1, false, false},
    {44, "lightning_distance", "_km", "Lightning distance", "km", 0, false, false},
    {45, "mains_on", "", "Mains power", "", 0, true, false},
    {46, "power_cut", "", "Power cut", "", 0, true, true},
    {47, "outage", "_min", "Last power cut", "minutes", 0, false, false},
    {48, "called", "", "Someone is calling", "", 0, true, true},
    {49, "full", "", "Full", "", 0, true, true},
    {50, "finished", "", "Finished", "", 0, true, true},
    {51, "missed", "", "Not opened in time", "", 0, true, true},
    {52, "disturbed", "", "Moved or knocked", "", 0, true, true},
    {53, "left_open", "", "Left open", "", 0, true, true},
    {54, "water_high", "", "Water is rising", "", 0, true, true},
    {55, "water_low", "", "Water is low", "", 0, true, true},
    {56, "refill", "", "Time to refill", "", 0, true, true},
    {57, "mould_risk", "", "Damp, mould may grow", "", 0, true, true},
    {58, "stuffy", "", "Open a window", "", 0, true, true},
    {59, "arrived", "", "Something arrived", "", 0, true, true},
    {60, "presence", "", "Someone is there", "", 0, true, false},
    {61, "vehicle", "", "Vehicle is there", "", 0, true, false},
    {62, "hot_water", "", "Hot water is ready", "", 0, true, false},
    {63, "watering", "", "Watering", "", 0, true, false},
    {64, "water_given", "_ml", "Water given", "ml", 0, false, false},
    {65, "cooling", "_c", "Air cooled by", "°C", 1, false, false},
    {66, "rain_24h", "_mm", "Rain in 24 hours", "mm", 1, false, false},
    {67, "rain_rate", "_mmh", "Rain rate", "mm/h", 1, false, false},
    {68, "pm1", "", "PM1", "ug/m3", 1, false, false},
    {69, "pm10", "", "PM10", "ug/m3", 1, false, false},
    {70, "energy_today", "_kwh", "Made today", "kWh", 3, false, false},
    {71, "latitude", "", "Latitude", "°", 5, false, false},
    {72, "longitude", "", "Longitude", "°", 5, false, false},
    {73, "signal_noise", "_db", "Signal above noise", "dB", 0, false, false},
    {74, "gas", "_lel_percent", "Gas, share of the explosive level", "%", 1, false, false},
    {75, "gas_leak", "", "Gas leak", "", 0, true, true},
    {76, "smoke", "", "Smoke", "", 0, true, true},
    {77, "co", "_ppm", "Carbon monoxide", "ppm", 0, false, false},
    {78, "co_alarm", "", "Carbon monoxide alarm", "", 0, true, true},
    {79, "fallen", "", "Someone may have fallen", "", 0, true, true},
    {80, "pulse", "_bpm", "Pulse", "beats/min", 0, false, false},
    {81, "oxygen", "_percent", "Blood oxygen", "%", 1, false, false},
    {82, "breathing", "_per_min", "Breathing", "breaths/min", 1, false, false},
    {83, "in_bed", "", "In bed", "", 0, true, false},
    {84, "switched_on", "", "Switched on", "", 0, true, false},
    {85, "sensor_fault", "", "Sensor needs checking", "", 0, true, true},
    {86, "photos", "", "Photos", "", 0, false, false},
    {87, "position_age", "_min", "Position is from", "minutes ago", 0, false, false},
    {88, "register_1", "", "Register 1", "", 3, false, false},
    {89, "register_2", "", "Register 2", "", 3, false, false},
    {90, "register_3", "", "Register 3", "", 3, false, false},
    {91, "register_4", "", "Register 4", "", 3, false, false},
    {92, "loop_current", "_ma", "Loop current", "mA", 2, false, false},
    {93, "scaled_value", "", "Value", "", 2, false, false},
    {94, "rate", "_per_min", "Rate", "per minute", 2, false, false},
    {95, "speed", "_rpm", "Speed", "turns/min", 1, false, false},
    {96, "coldest", "_c", "Coldest", "°C", 1, false, false},
    {97, "vibration", "_mms", "Vibration", "mm/s", 2, false, false},
    {98, "bearing_vibration", "_g", "Bearing vibration", "g", 3, false, false},
    {99, "learning", "", "Learning what is normal", "", 0, true, false},
    {100, "pressure_difference", "_pa", "Pressure difference", "Pa", 1, false, false},
    {101, "clogged", "", "Filter needs changing", "", 0, true, true},
    {102, "tilt", "_degrees", "Tilt", "°", 2, false, false},
    {103, "tilt_change", "_degrees", "Tilted since zero was set", "°", 2, false, false},
    {104, "depth_1", "_c", "Sensor 1, the lowest", "°C", 1, false, false},
    {105, "depth_2", "_c", "Sensor 2", "°C", 1, false, false},
    {106, "depth_3", "_c", "Sensor 3", "°C", 1, false, false},
    {107, "depth_4", "_c", "Sensor 4", "°C", 1, false, false},
    {108, "depth_5", "_c", "Sensor 5", "°C", 1, false, false},
    {109, "gap", "_mm", "Gap", "mm", 2, false, false},
    {110, "gap_change", "_mm", "Opened since zero was set", "mm", 2, false, false},
    {111, "core_temperature", "_c", "Inside", "°C", 1, false, false},
    {112, "surface_temperature", "_c", "Surface", "°C", 1, false, false},
    {113, "temperature_difference", "_c", "Inside warmer by", "°C", 1, false, false},
    {114, "rising", "_mmh", "Rising by", "mm/h", 0, false, false},
    {115, "shock", "_g", "Strongest shock", "g", 1, false, false},
    {116, "stored", "", "Readings still stored", "", 0, false, false},
    {117, "reading_age", "_min", "Measured", "minutes ago", 0, false, false},
    {118, "moving", "", "Moving", "", 0, true, false},
    {119, "checked_in", "", "Checked in", "", 0, true, false},
    {120, "card", "", "Card number", "", 0, false, false},
    {121, "round_missed", "", "Round missed", "", 0, true, true},
    {122, "run_hours", "_h", "Hours run in total", "hours", 1, false, false},
    {123, "service_due", "", "Service is due", "", 0, true, true},
    {124, "lamp_on", "", "Lamp is lit", "", 0, true, false},
    {125, "lamp_fault", "", "Lamp fault", "", 0, true, true},
    {126, "pipe_potential", "_mv", "Pipe to soil", "mV", 0, false, false},
    {127, "conductivity", "_us_cm", "Conductivity", "uS/cm", 0, false, false},
    {128, "orp", "_mv", "ORP", "mV", 0, false, false},
    {129, "turbidity", "_ntu", "Turbidity", "NTU", 1, false, false},
    {130, "voc_index", "", "VOC index", "", 0, false, false},
    {131, "nox_index", "", "NOx index", "", 0, false, false},
    {132, "people_in", "", "Went in", "people", 0, false, false},
    {133, "people_out", "", "Went out", "people", 0, false, false},
    {134, "inside", "", "Inside now, roughly", "people", 0, false, false},
    {135, "crowded", "", "Too many people", "", 0, true, true},
    {136, "dissolved_oxygen", "_mg_l", "Oxygen in the water", "mg/litre", 2, false, false},
    {137, "oxygen_saturation", "_percent", "Oxygen saturation of the water", "%", 1, false, false},
    {138, "activity", "_percent", "Activity", "%", 1, false, false},
    {139, "still", "_min", "Still for", "minutes", 0, false, false},
    {140, "ammonia", "_ppm", "Ammonia", "ppm", 1, false, false},
    {141, "hydrogen_sulfide", "_ppm", "Hydrogen sulfide", "ppm", 1, false, false},
    {142, "chlorine", "_ppm", "Chlorine", "ppm", 2, false, false},
    {143, "air_oxygen", "_percent", "Oxygen in the air", "%", 1, false, false},
    {144, "fuel", "_percent", "Fuel", "%", 1, false, false},
    {145, "engine_temperature", "_c", "Engine coolant", "°C", 1, false, false},
    {146, "fault_codes", "", "Fault codes", "", 0, false, false},
    {147, "engine_warning", "", "Engine warning light", "", 0, true, true},
    {148, "trip", "_km", "This trip", "km", 1, false, false},
    {149, "tyre_1", "_kpa", "Tyre 1", "kPa", 0, false, false},
    {150, "tyre_2", "_kpa", "Tyre 2", "kPa", 0, false, false},
    {151, "tyre_3", "_kpa", "Tyre 3", "kPa", 0, false, false},
    {152, "tyre_4", "_kpa", "Tyre 4", "kPa", 0, false, false},
    {153, "tyre_5", "_kpa", "Tyre 5", "kPa", 0, false, false},
    {154, "tyre_6", "_kpa", "Tyre 6", "kPa", 0, false, false},
    {155, "tyre_low", "", "Tyre pressure is low", "", 0, true, true},
    {156, "tyre_temperature_1", "_c", "Tyre 1, warmth", "°C", 0, false, false},
    {157, "tyre_temperature_2", "_c", "Tyre 2, warmth", "°C", 0, false, false},
    {158, "tyre_temperature_3", "_c", "Tyre 3, warmth", "°C", 0, false, false},
    {159, "tyre_temperature_4", "_c", "Tyre 4, warmth", "°C", 0, false, false},
    {160, "tyre_temperature_5", "_c", "Tyre 5, warmth", "°C", 0, false, false},
    {161, "tyre_temperature_6", "_c", "Tyre 6, warmth", "°C", 0, false, false},
    {162, "phase_1", "_a", "Current, phase 1", "A", 1, false, false},
    {163, "phase_2", "_a", "Current, phase 2", "A", 1, false, false},
    {164, "phase_3", "_a", "Current, phase 3", "A", 1, false, false},
    {165, "tag_1", "_dbm", "Signal of tag 1", "dBm", 0, false, false},
    {166, "tag_2", "_dbm", "Signal of tag 2", "dBm", 0, false, false},
    {167, "tag_3", "_dbm", "Signal of tag 3", "dBm", 0, false, false},
    {168, "tag_4", "_dbm", "Signal of tag 4", "dBm", 0, false, false},
    {169, "tag_5", "_dbm", "Signal of tag 5", "dBm", 0, false, false},
    {170, "tag_6", "_dbm", "Signal of tag 6", "dBm", 0, false, false},
    {171, "lean_x", "_degrees", "Leans along X", "°", 2, false, false},
    {172, "lean_y", "_degrees", "Leans along Y", "°", 2, false, false},
    {173, "remote_allowed", "", "Remote control allowed", "", 0, true, false},
    {174, "tripped", "", "Tripped", "", 0, true, true},
    {175, "not_obeyed", "", "Motor did not do as it was told", "", 0, true, true},
    {176, "refused", "", "Why the last start was refused", "", 0, false, false},
    {177, "starts_24h", "", "Starts in 24 hours", "", 0, false, false},
    {178, "supply_fault", "", "Fault in the supply", "", 0, true, true},
    {179, "speed", "_percent", "Speed", "%", 1, false, false},
    {180, "direction", "", "Direction", "", 0, false, false},
    {181, "ask_motor", "", "Asks the motor to stop (1) or start (2)", "", 0, false, false},
    {182, "at_end", "", "End reached: 1 forward, -1 backward, 0 none", "", 0, false, false},
    {183, "jammed", "", "Motor is jammed", "", 0, true, true},
};
enum ValueCode : uint8_t {
  kDistance = 1, kLevel, kVolume, kTemperature, kHumidity, kAirPressure, kWeight, kVoltage, kCurrent, kPower, kEnergy, kFlow, kCount,
  kOpen, kLeak, kMotion, kRunning, kLight, kCo2, kPm25, kSoilMoisture, kPh, kDissolvedSolids, kRain, kLiquidPressure,
  kRunningDry, kLeftOn, kRunTime, kNeedsWater, kUsed24h, kTotalLitres, kDaysLeft, kGasLeft,
  kFreezerTemperature, kWarmest, kWarmMinutes, kAlarm,
  kUvIndex, kWindSpeed, kWindGust, kWindDirection, kNoise, kNoisePeak, kLightningDistance, kMainsOn, kPowerCut, kOutageMinutes, kCalled, kFull,
  kFinished, kMissed, kDisturbed, kLeftOpen, kWaterHigh, kWaterLow, kRefill, kMouldRisk, kStuffy, kArrived, kPresence, kVehicle, kHotWater, kWatering,
  kWaterGivenMl, kCooling, kRain24h, kRainRate, kPm1, kPm10, kEnergyToday, kLatitude, kLongitude, kSignalNoise,
  kGasLel, kGasLeak, kSmoke, kCo, kCoAlarm, kFallen, kPulse, kOxygen, kBreathing, kInBed, kSwitchedOn, kSensorFault, kPhotos, kPositionAge,
  kRegister1, kRegister2, kRegister3, kRegister4, kLoopCurrent, kScaledValue, kRate,
  kSpeedRpm, kColdest, kVibration, kBearingVibration, kLearning, kPressureDifference, kClogged,
  kTilt, kTiltChange, kDepth1, kDepth2, kDepth3, kDepth4, kDepth5,
  kGap, kGapChange, kCoreTemperature, kSurfaceTemperature, kTemperatureDifference, kRising, kShock,
  kStored, kReadingAge, kMoving, kCheckedIn, kCard, kRoundMissed, kRunHours,
  kServiceDue, kLampOn, kLampFault, kPipePotential, kConductivity, kOrp, kTurbidity,
  kVocIndex, kNoxIndex, kPeopleIn, kPeopleOut, kInside, kCrowded, kDissolvedOxygen,
  kOxygenSaturation, kActivity, kStillFor, kAmmonia, kHydrogenSulfide, kChlorine, kAirOxygen,
  kFuel, kEngineTemperature, kFaultCodes, kEngineWarning, kTrip, kTyre1, kTyre2,
  kTyre3, kTyre4, kTyre5, kTyre6, kTyreLow, kTyreTemperature1, kTyreTemperature2,
  kTyreTemperature3, kTyreTemperature4, kTyreTemperature5, kTyreTemperature6, kPhase1, kPhase2, kPhase3,
  kTagSignal1, kTagSignal2, kTagSignal3, kTagSignal4, kTagSignal5, kTagSignal6, kLeanX,
  kLeanY,
  kRemoteAllowed, kTripped, kNotObeyed, kRefusedWhy, kStarts24h, kSupplyFault, kSpeedPercent,
  kDirection, kAskMotor, kAtEnd, kJammed,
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
    {2, "empty_mm", "Sensor to surface when empty", "mm", 31, 100000, 1},
    {3, "full_mm", "Sensor to surface when full", "mm", 30, 99999, 1},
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
    {28, "rain_um_per_tip", "Rain for one tip", "um", 50, 2000, 0},
    {29, "wind_mm_per_turn", "Wind that passes in one turn", "mm", 100, 20000, 0},
    {30, "height_m", "Height above the sea", "m", 0, 6000, 0},
    {31, "co2_high_ppm", "Open a window above", "ppm", 400, 5000, 0},
    {32, "hold_min", "Stays yes after the last movement", "minutes", 1, 240, 0},
    {33, "empty_container_g", "Weight of the empty container", "g", 0, 100000, 0},
    {34, "full_container_g", "Weight of a full one", "g", 100, 200000, 0},
    {35, "refill_g", "Refill when less than this is left", "g", 0, 100000, 0},
    {36, "expected_hours", "Warn when not opened for", "hours", 1, 72, 0},
    {37, "hot_c", "Water is hot above", "°C", 30, 80, 0},
    {38, "high_c", "Too warm above", "°C", -40, 125, 0},
    {39, "low_c", "Too cold below", "°C", -40, 125, 0},
    {40, "least_cooling_c", "Least cooling to expect", "°C", 1, 25, 0},
    {41, "sensitivity", "Sensitivity, 10 is the highest", "", 1, 10, 0},
    {42, "low_mv", "Too low below", "mV", 0, 100000, 0},
    {43, "low_kpa", "Too low below", "kPa", 0, 2000, 0},
    {44, "high_ppm", "Too high above", "ppm", 0, 5000, 0},
    {45, "water_seconds", "Water for", "s", 1, 3600, 0},
    {46, "water_below_percent", "Water when the soil is below", "%", 0, 100, 0},
    {47, "still_min", "Finished after standing still for", "minutes", 1, 60, 0},
    {48, "switch_on", "Switch on (1) or off (0)", "", 0, 1, 0},
    {49, "high_gas_percent", "Gas alarm above, share of the explosive level", "%", 1, 50, 0},
    {50, "high_co_ppm", "Carbon monoxide alarm above", "ppm", 10, 400, 0},
    {51, "low_pulse", "Pulse too low below", "beats/min", 20, 200, 0},
    {52, "high_pulse", "Pulse too high above", "beats/min", 40, 250, 0},
    {53, "low_oxygen_percent", "Blood oxygen too low below", "%", 50, 100, 0},
    {54, "register_1", "Register 1 to read, as FTSAAAAA (see README), 0 for none", "", 0, 49965535, 0},
    {55, "register_2", "Register 2 to read, as FTSAAAAA (see README), 0 for none", "", 0, 49965535, 0},
    {56, "register_3", "Register 3 to read, as FTSAAAAA (see README), 0 for none", "", 0, 49965535, 0},
    {57, "register_4", "Register 4 to read, as FTSAAAAA (see README), 0 for none", "", 0, 49965535, 0},
    {58, "modbus_address", "Modbus address", "", 1, 247, 0},
    {59, "modbus_baud", "Modbus speed", "baud", 1200, 115200, 0},
    {60, "modbus_parity", "Modbus: 0 no parity, 1 even, 2 none with two stop bits", "", 0, 2, 0},
    {61, "value_at_4ma", "Value at 4 mA, in hundredths", "", -100000000, 100000000, 0},
    {62, "value_at_20ma", "Value at 20 mA, in hundredths", "", -100000000, 100000000, 0},
    {63, "low_value", "Warn below, in hundredths", "", -100000000, 100000000, 0},
    {64, "high_value", "Warn above, in hundredths", "", -100000000, 100000000, 0},
    {65, "warm_up_s", "Time the sender needs after power-up", "s", 1, 60, 0},
    {66, "pulses_per_unit", "Pulses for one unit", "", 1, 1000000, 0},
    {67, "pulses_per_turn", "Pulses for one turn, 0 for no speed", "", 0, 10000, 0},
    {68, "debounce_ms", "Pause needed between two pulses", "ms", 0, 1000, 0},
    {69, "probe_type", "Probe type (see README)", "", 1, 20, 0},
    {70, "probe_high_c", "Probe too hot above", "°C", -270, 1800, 0},
    {71, "probe_low_c", "Probe too cold below", "°C", -270, 1800, 0},
    {72, "high_vibration", "Vibration too high above, 0 for off", "1/100 mm/s", 0, 10000, 0},
    {73, "warn_percent", "Warn above this share of normal", "%", 110, 1000, 0},
    {74, "learn", "Learn what is normal (1 starts it)", "", 0, 1, 0},
    {75, "zero_again", "Change this number to set zero again", "", 0, 1000, 0},
    {76, "clogged_pa", "Filter needs changing above, 0 for off", "Pa", 0, 500, 0},
    {77, "low_pa", "Warn when the difference is below, 0 for off", "Pa", 0, 500, 0},
    {78, "high_humidity_percent", "Too damp above", "%", 10, 100, 0},
    {79, "high_tilt", "Warn when tilted by more than", "1/100 °", 1, 9000, 0},
    {80, "high_gap_um", "Warn when the gap changes by more than", "um", 10, 100000, 0},
    {81, "high_difference_c", "Warn when the inside is warmer by more than", "°C", 1, 60, 0},
    {82, "high_water_mm", "Warn when the surface is nearer than", "mm", 30, 100000, 1},
    {83, "high_rise_mmh", "Warn when rising faster than", "mm/h", 10, 100000, 0},
    {84, "high_shock_g", "Shock too strong above", "g", 1, 400, 0},
    {85, "round_min", "Warn when nobody checks in for", "minutes", 10, 10080, 0},
    {86, "service_hours", "Service after running for", "hours", 1, 20000, 0},
    {87, "clamp_amps", "Rating of the clamps", "A", 5, 5000, 0},
    {88, "high_amps", "Current too high above", "A", 1, 5000, 0},
    {89, "dark_lux", "Dark below", "lux", 1, 10000, 18},
    {90, "lamp_ma", "A lit lamp draws at least", "mA", 1, 100000, 0},
    {91, "protected_mv", "Pipe is protected below", "mV", -5000, 0, 0},
    {92, "overprotected_mv", "Pipe is overprotected below", "mV", -5000, 0, 0},
    {93, "most_inside", "Warn when more people are inside than", "", 1, 10000, 0},
    {94, "low_water_oxygen", "Oxygen in the water too low below", "1/10 mg/litre", 1, 200, 0},
    {95, "salinity_ppt", "Salt in the water", "g/litre", 0, 45, 0},
    {96, "still_alarm_min", "Warn when still for", "minutes", 10, 10080, 0},
    {97, "gas_type", "Gas cell: 1 ammonia, 2 hydrogen sulfide, 3 chlorine, 4 oxygen", "", 1, 4, 0},
    {98, "high_gas_ppb", "Gas alarm above", "ppb", 10, 1000000, 0},
    {99, "low_air_oxygen", "Oxygen in the air too low below", "1/10 %", 100, 209, 0},
    {100, "high_air_oxygen", "Oxygen in the air too high above", "1/10 %", 209, 300, 0},
    {101, "tag_number_1", "Bluetooth number of tag or tyre cap 1, 0 for none", "", 0, 16777215, 0},
    {102, "tag_number_2", "Bluetooth number of tag or tyre cap 2, 0 for none", "", 0, 16777215, 0},
    {103, "tag_number_3", "Bluetooth number of tag or tyre cap 3, 0 for none", "", 0, 16777215, 0},
    {104, "tag_number_4", "Bluetooth number of tag or tyre cap 4, 0 for none", "", 0, 16777215, 0},
    {105, "tag_number_5", "Bluetooth number of tag or tyre cap 5, 0 for none", "", 0, 16777215, 0},
    {106, "tag_number_6", "Bluetooth number of tag or tyre cap 6, 0 for none", "", 0, 16777215, 0},
    {107, "calibrate_ph", "Calibrate: pH x 100 of the liquid the probe is in, 0 for none", "", 0, 1400, 0},
    {108, "calibrate_us_cm", "Calibrate: conductivity of the liquid the probe is in, 0 for none", "uS/cm", 0, 200000, 0},
    {109, "calibrate_orp_mv", "Calibrate: ORP of the liquid the probe is in, 0 for none", "mV", -1000, 1000, 0},
    {110, "calibrate", "Calibrate: true value x 100 where the probe is now, 0 for none", "", 0, 1000000, 0},
    {111, "cell_pa_per_ppm", "Gas cell's output, from its certificate", "pA/ppm", 1, 10000000, 0},
    {112, "expansion", "Heat growth of the gauge", "um/m for 1 °C", 0, 50, 0},
    {113, "rest_s", "Least rest between two starts", "s", 0, 7200, 0},
    {114, "most_starts", "Most starts in 24 hours", "", 1, 500, 0},
    {115, "link_loss_min", "Stop after so long without the receiver, 0 to keep running", "minutes", 0, 1440, 0},
    {116, "proof_s", "Time to prove a start or a stop", "s", 1, 120, 0},
    {117, "speed_set", "Speed", "1/10 %", 0, 1000, 0},
    {118, "direction_set", "Direction: 1 forward, -1 backward, 0 none", "", -1, 1, 0},
    {119, "motor_ma", "Current on the motor's plate", "mA", 0, 2000000, 0},
    {120, "motor_number", "Number of the motor unit it controls, 0 for none", "", 0, 65535, 0},
    {121, "reverse_pause_s", "Pause before turning the other way", "s", 1, 600, 0},
};
enum SettingCode : uint8_t {
  kPeriodS = 1, kEmptyMm, kFullMm, kCapacityLitres, kOffset, kScale, kThreshold, kBuzzer, kNormalMa, kDryPercent, kMaxRunMin,
  kDryMv, kWetMv, kQuietMinutes, kRunLitres, kEmptyWeightG, kFullGasG, kPulsesPerKwh, kMainsVolts, kClamp1Percent, kClamp2Percent, kClamp3Percent,
  kFridgeHighC, kFridgeLowC, kFreezerHighC, kAlarmDelayMin, kDoorDelayMin,
  kRainUmPerTip, kWindMmPerTurn, kHeightM, kCo2HighPpm, kHoldMin, kEmptyContainerG, kFullContainerG, kRefillG, kExpectedHours, kHotC, kHighC, kLowC,
  kLeastCoolingC, kSensitivity, kLowMv, kLowKpa, kHighPpm, kWaterSeconds, kWaterBelowPercent, kStillMin,
  kSwitchOn, kHighGasPercent, kHighCoPpm, kLowPulse, kHighPulse, kLowOxygenPercent,
  kRegisterChoice1, kRegisterChoice2, kRegisterChoice3, kRegisterChoice4, kModbusAddress, kModbusBaud, kModbusParity,
  kValueAt4, kValueAt20, kLowValue, kHighValue, kWarmUpS, kPulsesPerUnit, kPulsesPerTurn,
  kDebounceMs, kProbeType, kProbeHighC, kProbeLowC, kHighVibration, kWarnPercent, kLearn,
  kZeroAgain, kCloggedPa, kLowPa, kHighHumidity, kHighTilt, kHighGapUm, kHighDifferenceC,
  kHighWaterMm, kHighRiseMmh, kHighShockG, kRoundMin, kServiceHours, kClampAmps, kHighAmps,
  kDarkLux, kLampMa, kProtectedMv, kOverprotectedMv, kMostInside, kLowWaterOxygen, kSalinityPpt,
  kStillAlarmMin, kGasType, kHighGasPpb, kLowAirOxygen, kHighAirOxygen, kTagNumber1, kTagNumber2,
  kTagNumber3, kTagNumber4, kTagNumber5, kTagNumber6, kCalibratePh, kCalibrateUsCm, kCalibrateOrpMv,
  kCalibrate, kCellPaPerPpm, kExpansion,
  kRestS, kMostStarts, kLinkLossMin, kProofS, kSpeedSet, kDirectionSet, kMotorMa,
  kMotorNumber, kReversePauseS,
};

struct ProductKind {
  uint16_t code;
  const char* name;
};
// Only for a friendly first name. An unknown product is called "Sensor".
static const ProductKind kProducts[] = {
    {1, "Tank"}, {2, "Flow"}, {3, "Pump"}, {4, "LPG scale"}, {5, "Leak"}, {6, "Fridge"}, {7, "Soil"}, {8, "Power"},
    {9, "Door"}, {10, "Letterbox"}, {11, "Gate"}, {12, "Motion"}, {13, "Room"}, {14, "Car"}, {15, "Call button"}, {16, "Medicine box"}, {17, "Locker"},
    {18, "Room climate"}, {19, "Fresh air"}, {20, "Dust"}, {21, "Noise"}, {22, "Rain gauge"}, {23, "Wind"}, {24, "Weather"}, {25, "Sun"},
    {26, "Storm"}, {27, "Water can"}, {28, "Purifier"}, {29, "Water pressure"}, {30, "Well"}, {31, "Hot water"}, {32, "Flood"}, {33, "Fish tank"},
    {34, "Power cut"}, {35, "Inverter"}, {36, "Rooftop solar"}, {37, "AC"}, {38, "Washing"}, {39, "Bin"}, {40, "Pantry"}, {41, "Balcony"},
    {42, "Watering"}, {43, "Compost"}, {44, "Pet bowl"}, {45, "Pet finder"}, {46, "Range tester"}, {47, "Wall display"}, {48, "Buzzer"},
    {49, "Gas leak"}, {50, "Smoke"}, {51, "CO"}, {52, "Fall"}, {53, "Pulse"}, {54, "Sleep"}, {55, "Smart plug"}, {56, "Switch"}, {57, "Camera"}, {58, "Stove"},
    {59, "Modbus"}, {60, "Loop"}, {61, "Pulse counter"}, {62, "Probe"}, {63, "Machine"}, {64, "Air pressure"}, {65, "Cabinet"},
    {66, "Generator"}, {67, "Transformer"}, {68, "Streetlight"}, {69, "Pipe"}, {70, "Grain"}, {71, "Pond"}, {72, "Water quality"},
    {73, "Turbidity"}, {74, "Cattle"}, {75, "Gas cell"}, {76, "Air quality"}, {77, "Tilt"}, {78, "Crack"}, {79, "Concrete"},
    {80, "River"}, {81, "Shipment"}, {82, "Asset"}, {83, "Vehicle health"}, {84, "Tyres"}, {85, "People"}, {86, "Parking"},
    {87, "Equipment"}, {88, "Tour point"},
    {89, "Motor"}, {90, "Pump starter"}, {91, "Three-phase motor"}, {92, "Motor button"}, {93, "Star-delta"},
    {94, "Reversing motor"}, {95, "DC motor"}, {96, "Drive"}, {97, "Heavy motor"},
};
enum ProductCode : uint16_t {
  kUnknownProduct = 0, kTankProduct, kFlowProduct, kPumpProduct, kGasProduct, kLeakProduct, kFridgeProduct, kSoilProduct, kPowerProduct,
  kDoorProduct, kLetterboxProduct, kGateProduct, kMotionProduct, kPresenceProduct, kVehicleProduct, kCallProduct, kMedicineProduct, kShakeProduct,
  kClimateProduct, kCo2Product, kDustProduct, kNoiseProduct, kRainProduct, kWindProduct, kWeatherProduct, kSunProduct, kStormProduct, kWaterCanProduct,
  kPurifierProduct, kPressureProduct, kWellProduct, kHotWaterProduct, kFloodProduct, kFishTankProduct, kPowerCutProduct, kInverterProduct,
  kSolarProduct, kAcProduct, kWashingProduct, kBinProduct, kPantryProduct, kBalconyProduct, kWateringProduct, kCompostProduct, kPetBowlProduct,
  kPetFinderProduct, kRangeProduct, kDisplayProduct, kBuzzerProduct,
  kGasLeakProduct, kSmokeProduct, kCoProduct, kFallProduct, kPulseProduct, kSleepProduct, kPlugProduct, kSwitchProduct, kCameraProduct, kStoveProduct,
  kModbusProduct, kLoopProduct, kPulseCounterProduct, kProbeProduct, kMachineProduct, kAirPressureProduct, kCabinetProduct,
  kGeneratorProduct, kTransformerProduct, kStreetlightProduct, kPipeProduct, kGrainProduct, kPondProduct, kWaterChemistryProduct,
  kTurbidityProduct, kCattleProduct, kGasCellProduct, kAirQualityProduct, kTiltProduct, kCrackProduct, kConcreteProduct,
  kRiverProduct, kShipmentProduct, kAssetProduct, kVehicleHealthProduct, kTyreProduct, kPeopleProduct, kParkingProduct,
  kEquipmentProduct, kTourProduct,
  kMotorProduct, kPumpStarterProduct, kThreePhaseProduct, kMotorButtonProduct, kStarDeltaProduct, kReversingProduct, kDcMotorProduct,
  kDriveProduct, kHeavyMotorProduct,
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
