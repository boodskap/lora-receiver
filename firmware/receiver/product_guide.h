// What the settings and readings of each product mean, in plain words and usual units, for the web
// page and the display. The radio codes and their limits are in sensor_link.h: a product that is not
// in here works all the same, with the shorter words from there.
#pragma once
#include <string.h>

#include "order_link.h"
#include "sensor_link.h"

namespace guide {
using namespace sensorlink;

struct Product {
  uint16_t code;
  const char* repository;  // under github.com/boodskap, or null while it is not public
  const char* first;       // what to set first, or null
};
static const Product kGuides[] = {
    {kTankProduct, "tank-sensor", "Measure from the sensor down to the water when the tank is empty and when it is full, and fill in both."},
    {kFlowProduct, "flow-sensor", "Fill in how many litres one pulse of your water meter stands for."},
    {kPumpProduct, "pump-monitor", "While the pump runs with water, press \"Use the reading of now\" at its normal current. Until then nothing tells of running dry."},
    {kGasProduct, "lpg-scale", "Fill in the empty weight that is stamped on the cylinder, and how much gas a full one holds."},
    {kLeakProduct, "leak-sensor", nullptr},
    {kFridgeProduct, "fridge-monitor", nullptr},
    {kSoilProduct, "soil-sensor", "Use the reading of now once with the probe in dry soil and once in wet soil."},
    {kPowerProduct, "power-monitor", "Fill in the number that is printed on your electricity meter as imp/kWh."},
    {kDoorProduct, "door-sensor", nullptr},
    {kLetterboxProduct, "letterbox-sensor", nullptr},
    {kGateProduct, "gate-sensor", nullptr},
    {kMotionProduct, "motion-sensor", nullptr},
    {kPresenceProduct, "presence-sensor", nullptr},
    {kVehicleProduct, "vehicle-sensor", nullptr},
    {kCallProduct, "call-button", nullptr},
    {kMedicineProduct, "medicine-reminder", "Fill in after how many hours without opening the box you want to know."},
    {kShakeProduct, "shake-sensor", nullptr},
    {kClimateProduct, "climate-sensor", nullptr},
    {kCo2Product, "co2-monitor", "Fill in your height above the sea. In thin air it reads too low."},
    {kDustProduct, "dust-monitor", nullptr},
    {kNoiseProduct, "noise-monitor", nullptr},
    {kRainProduct, "rain-gauge", "Calibrate the rain for one tip with a measured amount of water. The guide says how."},
    {kWindProduct, "wind-meter", "The wind for one turn is only a guess until you calibrate it."},
    {kWeatherProduct, "weather-station", "Turn north to 0 with the correction, and fill in your height above the sea."},
    {kSunProduct, "sun-meter", "The UV index is only a guess until you calibrate it."},
    {kStormProduct, "storm-notice", nullptr},
    {kWaterCanProduct, "water-can-scale", "Weigh an empty can and fill in its weight."},
    {kPurifierProduct, "purifier-monitor", "Set the limit to about 1.5 times what your purifier gives when it is in order."},
    {kPressureProduct, "pressure-sensor", "Fill in the range that is printed on the pressure sender."},
    {kWellProduct, "well-sensor", "Fill in how deep the sender hangs, and how far down the water is when the well is full."},
    {kHotWaterProduct, "hot-water-sensor", nullptr},
    {kFloodProduct, "flood-sensor", nullptr},
    {kFishTankProduct, "fish-tank-monitor", "Look up which temperatures your fish need, and fill them in."},
    {kPowerCutProduct, "power-cut-alarm", nullptr},
    {kInverterProduct, "inverter-monitor", "Compare its voltage with a good meter once, and correct it."},
    {kSolarProduct, "solar-monitor", "Fill in the number that is printed on the solar meter as imp/kWh, or 0 without a light sensor."},
    {kAcProduct, "ac-monitor", nullptr},
    {kWashingProduct, "washing-sensor", nullptr},
    {kBinProduct, "bin-sensor", "Measure from the sensor's window down to the bottom of the empty bin, and fill it in."},
    {kPantryProduct, "pantry-scale", "Weigh the empty container with its lid, and a full one, and fill in both."},
    {kBalconyProduct, "balcony-sensor", nullptr},
    {kWateringProduct, "plant-waterer", "Use the reading of now in dry and in wet soil. Then switch on watering."},
    {kCompostProduct, "compost-monitor", nullptr},
    {kPetBowlProduct, "pet-bowl", "Weigh the empty bowl and a full one, and fill in both."},
    {kPetFinderProduct, "pet-finder", nullptr},
    {kRangeProduct, "range-tester", nullptr},
    {kDisplayProduct, "wall-display", nullptr},
    {kBuzzerProduct, "remote-buzzer", "Give it the key of your home, see \"Add a sensor\" below. Without it, it stays silent for every sensor that has that key."},
    {kGasLeakProduct, "gas-leak-monitor", nullptr},
    {kSmokeProduct, "smoke-monitor", nullptr},
    {kCoProduct, "co-monitor", nullptr},
    {kFallProduct, "fall-monitor", nullptr},
    {kPulseProduct, "pulse-monitor", nullptr},
    {kSleepProduct, "sleep-monitor", nullptr},
    {kPlugProduct, "smart-plug", nullptr},
    {kSwitchProduct, "mains-switch", nullptr},
    {kCameraProduct, "snapshot-camera", nullptr},
    {kStoveProduct, "stove-reminder", nullptr},
    {kModbusProduct, "modbus-reader", "Fill in the meter's Modbus address and speed, and which registers to read. The guide has the numbers."},
    {kLoopProduct, "loop-reader", "Fill in what 4 mA and 20 mA stand for. Both are on the sender's label."},
    {kPulseCounterProduct, "pulse-counter", nullptr},
    {kProbeProduct, "probe-thermometer", "Choose the kind of probe. There are no warnings until you set the limits."},
    {kMachineProduct, "machine-health", "Let the machine run normally for the first days, while the sensor learns what is normal."},
    {kAirPressureProduct, "air-pressure-sensor", "Fill in at which pressure your filter needs changing."},
    {kCabinetProduct, "cabinet-guard", nullptr},
    {kGeneratorProduct, "generator-monitor", "Fill in the hours on the generator's own counter, and when its next service is due."},
    {kTransformerProduct, "transformer-monitor", "Fill in the rating of your clamps and the highest current that you allow."},
    {kStreetlightProduct, "streetlight-monitor", "Set the lamp's current to about 40 % of what it draws when it is lit."},
    {kPipeProduct, "pipe-protection", "Join both leads once and correct the reading to zero."},
    {kGrainProduct, "grain-probe", "Set the limit to about 5 °C above what is normal in this silo."},
    {kPondProduct, "pond-oxygen", "Calibrate the probe in air before it goes into the pond, and fill in the salt and your height above the sea."},
    {kWaterChemistryProduct, "water-chemistry", "Calibrate each probe in its own liquid. The guide says how."},
    {kTurbidityProduct, "turbidity-sensor", "Choose the kind of probe, and calibrate the muddy-water one in clear water."},
    {kCattleProduct, "cattle-collar", nullptr},
    {kGasCellProduct, "gas-cell-monitor", "The cartridge brings its own settings. Compare them with the gas cell's certificate."},
    {kAirQualityProduct, "air-monitor", "Fill in your height above the sea. In thin air it reads too little CO2."},
    {kTiltProduct, "tilt-sensor", "When it is mounted, set its zero: put in another number at \"Set zero again\"."},
    {kCrackProduct, "crack-gauge", "When it is mounted, set its zero: put in another number at \"Set zero again\"."},
    {kConcreteProduct, "concrete-sensor", nullptr},
    {kRiverProduct, "river-level", "Fill in how far below the sensor the water is at its lowest and at its highest, and from where on to warn."},
    {kShipmentProduct, "shipment-logger", "Fill in the temperatures that your goods can take."},
    {kAssetProduct, "asset-tracker", nullptr},
    {kVehicleHealthProduct, "vehicle-health", nullptr},
    {kTyreProduct, "tyre-reader", "Fill in the lowest pressure for your vehicle, and the number of the cap on each tyre."},
    {kPeopleProduct, "people-counter", nullptr},
    {kParkingProduct, "parking-sensor", "While the bay is empty, put in another number at \"Set zero again\". Until then it says nothing about cars."},
    {kEquipmentProduct, "equipment-finder", "Fill in the numbers of the tags to look for."},
    {kTourProduct, "tour-point", "Fill in how much time may pass between two rounds."},
    {kMotorProduct, "motor-starter-addon", "Fill in the rest between two starts and the most starts a day, as the motor's maker allows."},
    {kPumpStarterProduct, "pump-starter-single-phase", "Fill in the rest between two starts and the most starts a day, as the pump's maker allows."},
    {kThreePhaseProduct, "motor-starter-three-phase", "Fill in the rest between two starts and the most starts a day, as the motor's maker allows."},
    {kMotorButtonProduct, "motor-button", "Fill in the number of the motor unit that this button works."},
    {kReversingProduct, "reversing-starter", "Time how long the whole way takes, and set the longest run a little above it. Before it turns round, the motor has to stand still."},
    {kDcMotorProduct, "dc-motor-switch", "Fill in the rest between two starts and the longest run. Set the normal current once you have seen it."},
    {kDriveProduct, nullptr, "Fill in the longest run, the longest time to come to a stand, and the speed for a start."},
    {kHeavyMotorProduct, "heavy-motor-link", "Fill in the rest between two starts and the most starts a day, as the motor's maker allows."},
};

// How a setting is shown. What is left out comes from sensor_link.h.
struct Setting {
  uint16_t product;     // 0: for every product that has no line of its own
  uint8_t code;
  const char* label;
  const char* unit;
  int32_t per;          // the sensor's number for 1 of this unit: 1000 for grams shown as kg
  const char* hint;
  const char* choices;  // "0=Off|1=On" in place of a number
  int32_t lowest, highest;  // both 0: as in sensor_link.h
};
#define ON_OFF "0=Off|1=On"
#define EVERY_TENTH "°C", 10
static const Setting kSettings[] = {
    {0, kPeriodS, "Time between reports", "minutes", 60, nullptr, nullptr, 0, 0},
    {0, kEmptyMm, "From the sensor down to the water when empty", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kFullMm, "From the sensor down to the water when full", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kCapacityLitres, "What it holds when full", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kScale, "Correction: multiply by", "", 1000, "1 changes nothing. New number = old one x true value / what it shows.", nullptr, 0, 0},
    {0, kBuzzer, "Beep", "", 1, nullptr, ON_OFF, 0, 0},
    {0, kSwitchOn, "Switched", "", 1, nullptr, ON_OFF, 0, 0},
    {0, kNormalMa, "Normal current", nullptr, 1, "0 until you know it: then nothing tells of running dry.", nullptr, 0, 0},
    {0, kDryPercent, "Running dry below this share of the normal current", nullptr, 1, "Lower it if a healthy pump gives false warnings.", nullptr, 0, 0},
    {0, kMaxRunMin, "Warn when it runs for longer than", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kEmptyWeightG, "Empty weight, stamped on the cylinder", "kg", 1000, nullptr, nullptr, 0, 0},
    {0, kFullGasG, "Gas in a full cylinder", "kg", 1000, nullptr, nullptr, 0, 0},
    {0, kPulsesPerKwh, "Flashes of the meter for 1 kWh", nullptr, 1, "Printed on the meter as imp/kWh. 0 without a light sensor.", nullptr, 0, 0},
    {0, kClamp1Percent, "Clamp 1, share of real power (power factor)", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kClamp2Percent, "Clamp 2, share of real power (power factor)", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kClamp3Percent, "Clamp 3, share of real power (power factor)", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kAlarmDelayMin, "Warn only when it lasts longer than", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kDoorDelayMin, "Warn when it stays open for longer than", nullptr, 1, "0 for never.", nullptr, 0, 0},
    {0, kRainUmPerTip, "Rain for one tip of the bucket", "mm", 1000, nullptr, nullptr, 0, 0},
    {0, kWindMmPerTurn, "Wind that passes in one turn of the rotor", "m", 1000, nullptr, nullptr, 0, 0},
    {0, kCo2HighPpm, "Say \"open a window\" above", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kEmptyContainerG, "Weight of the empty container", "kg", 1000, nullptr, nullptr, 0, 0},
    {0, kFullContainerG, "Weight of a full one", "kg", 1000, "This weight also calibrates the scale.", nullptr, 0, 0},
    {0, kRefillG, "Say \"refill\" when less than this is left", "kg", 1000, nullptr, nullptr, 0, 0},
    {0, kSensitivity, "Sensitivity, from 1 to 10", nullptr, 1, "10 notices the most. Lower it after false alarms.", nullptr, 0, 0},
    {0, kLowMv, "Voltage too low below", "V", 1000, nullptr, nullptr, 0, 0},
    {0, kLowKpa, "Warn when the pressure is below", nullptr, 1, "100 kPa is 1 bar. 0 for never.", nullptr, 0, 0},
    {0, kModbusBaud, "Modbus speed", nullptr, 1, nullptr, "1200|2400|4800|9600|19200|38400|57600|115200", 0, 0},
    {0, kModbusParity, "Modbus parity", nullptr, 1, nullptr, "0=None|1=Even|2=None, two stop bits", 0, 0},
    {0, kModbusAddress, "Modbus address of the meter", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kValueAt4, "4 mA stands for", "", 100, nullptr, nullptr, 0, 0},
    {0, kValueAt20, "20 mA stands for", "", 100, nullptr, nullptr, 0, 0},
    {0, kLowValue, "Warn when the value is below", "", 100, "For no warnings, set both limits to 0.", nullptr, 0, 0},
    {0, kHighValue, "Warn when the value is above", "", 100, nullptr, nullptr, 0, 0},
    {0, kHighVibration, "Vibration too high above", "mm/s", 100, "0 for no fixed limit.", nullptr, 0, 0},
    {0, kLearn, "Learning what is normal", "", 1, "Learn again after a repair, or on another machine.", "0=Has learnt|1=Learn now", 0, 0},
    {0, kZeroAgain, "Set zero again", "", 1, "Put in any other number than now, and the present position becomes zero.", nullptr, 0, 0},
    {0, kHighTilt, "Warn when it has tilted by more than", "°", 100, nullptr, nullptr, 0, 0},
    {0, kHighGapUm, "Warn when the crack has moved by more than", "mm", 1000, nullptr, nullptr, 0, 0},
    {0, kLowWaterOxygen, "Oxygen in the water too low below", "mg/litre", 10, nullptr, nullptr, 0, 0},
    {0, kSalinityPpt, nullptr, nullptr, 1, "0 for fresh water.", nullptr, 0, 0},
    {0, kGasType, "Gas cell in the cartridge", "", 1, nullptr, "1=Ammonia|2=Hydrogen sulfide|3=Chlorine|4=Oxygen", 0, 0},
    {0, kHighGasPpb, "Gas alarm above", "ppm", 1000, nullptr, nullptr, 0, 0},
    {0, kLowAirOxygen, "Oxygen in the air too low below", "%", 10, nullptr, nullptr, 0, 0},
    {0, kHighAirOxygen, "Oxygen in the air too high above", "%", 10, nullptr, nullptr, 0, 0},
    {0, kCalibratePh, "Calibrate: the pH probe is now in a liquid of pH", "", 100, "0 for none.", nullptr, 0, 0},
    {0, kCalibrateUsCm, "Calibrate: the conductivity probe is now in a liquid of", nullptr, 1, "0 for none.", nullptr, 0, 0},
    {0, kCalibrateOrpMv, "Calibrate: the ORP probe is now in a liquid of", nullptr, 1, "0 for none.", nullptr, 0, 0},
    {0, kCalibrate, "Calibrate: the true value where the probe is now", "", 100, "0 for none.", nullptr, 0, 0},
    {0, kCellPaPerPpm, nullptr, nullptr, 1, "1 means not known yet, which counts as a fault.", nullptr, 0, 0},
    {0, kProtectedMv, "Warn when the pipe is less negative than", nullptr, 1, nullptr, nullptr, 0, 0},
    {0, kOverprotectedMv, "Warn when the pipe is more negative than", nullptr, 1, "0 for never.", nullptr, 0, 0},
    {0, kSpeedSet, "Speed", "%", 10, nullptr, nullptr, 0, 0},
    {0, kDirectionSet, "Direction", "", 1, nullptr, "1=Forward|-1=Backward|0=None", 0, 0},
    {0, kMotorMa, "Current on the motor's plate", "A", 1000, "0 until you have filled it in.", nullptr, 0, 0},
    {0, kLinkLossMin, "Stop after so long without the receiver", nullptr, 1, "At least 3 times the time between reports, or the motor stops by itself between two of them. 0 keeps it running.", nullptr, 0, 0},
    {0, kMotorNumber, "Number of the motor unit it works", nullptr, 1, "It is the number that you typed in to add the motor unit. 0 for none.", nullptr, 0, 0},
    {0, kRegisterChoice1, "Register 1", "", 1, "0 for none. The guide says how to write it.", nullptr, 0, 0},
    {0, kRegisterChoice2, "Register 2", "", 1, "0 for none.", nullptr, 0, 0},
    {0, kRegisterChoice3, "Register 3", "", 1, "0 for none.", nullptr, 0, 0},
    {0, kRegisterChoice4, "Register 4", "", 1, "0 for none.", nullptr, 0, 0},

    {kFlowProduct, kScale, "Water for one pulse of the meter", "litres", 1000, "On the meter, for example 1 litre/pulse.", nullptr, 0, 0},
    {kFlowProduct, kOffset, "Added to the total, so that it follows the meter's dial", "litres", 1, nullptr, nullptr, 0, 0},
    {kFlowProduct, kQuietMinutes, "Leak when the water never stops for this long in a day", nullptr, 1, nullptr, nullptr, 0, 0},
    {kFlowProduct, kRunLitres, "Warn when a single use takes more than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kLeakProduct, kThreshold, "Wet when the contacts read less than", "kilohm", 1, nullptr, nullptr, 1, 100000},
    {kSoilProduct, kThreshold, "Say \"needs water\" below", "%", 1, nullptr, nullptr, 0, 100},
    {kFridgeProduct, kAlarmDelayMin, "Warn when it is too warm or too cold for longer than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kLetterboxProduct, kHoldMin, "\"Something arrived\" ends after", nullptr, 1, "Only without a contact at the door.", nullptr, 0, 0},
    {kMotionProduct, kHoldMin, "\"Motion\" ends after the last movement by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPresenceProduct, kHoldMin, "\"Someone is there\" ends after the last sign by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPresenceProduct, kSensitivity, "How far it looks, from 1 to 10", nullptr, 1, "1 is 1.4 m, and each step adds 0.7 m.", nullptr, 0, 0},
    {kCallProduct, kHoldMin, "A call stays up for", nullptr, 1, nullptr, nullptr, 0, 0},
    {kCallProduct, kBuzzer, "Beep when it is pressed", "", 1, "Off: only the light answers.", ON_OFF, 0, 0},
    {kMedicineProduct, kExpectedHours, "Warn when the box was not opened for", nullptr, 1, "26 for once a day and two hours to spare.", nullptr, 0, 0},
    {kMedicineProduct, kDoorDelayMin, "Warn when the lid stays open for longer than", nullptr, 1, "0 for never.", nullptr, 0, 0},
    {kMedicineProduct, kBuzzer, "Beep at the box", "", 1, "Off: only its light reminds.", ON_OFF, 0, 0},
    {kShakeProduct, kHoldMin, "\"Moved or knocked\" ends after the last movement by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kClimateProduct, kThreshold, "Damp when the humidity is above", "%", 1, nullptr, nullptr, 0, 100},
    {kClimateProduct, kAlarmDelayMin, "Warn of mould when it stays damp for longer than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kClimateProduct, kOffset, "Added to the temperature", EVERY_TENTH, nullptr, nullptr, -200, 200},
    {kCo2Product, kOffset, "Added to the temperature", EVERY_TENTH, nullptr, nullptr, -200, 200},
    {kFishTankProduct, kOffset, "Added to the temperature", EVERY_TENTH, nullptr, nullptr, -200, 200},
    {kBalconyProduct, kOffset, "Added to the temperature", EVERY_TENTH, nullptr, nullptr, -200, 200},
    {kCabinetProduct, kOffset, "Added to the temperature", EVERY_TENTH, nullptr, nullptr, -200, 200},
    {kAirQualityProduct, kOffset, "Added to the temperature", EVERY_TENTH, nullptr, nullptr, -200, 200},
    {kNoiseProduct, kThreshold, "Loud above", "dB(A)", 1, nullptr, nullptr, 20, 140},
    {kNoiseProduct, kAlarmDelayMin, "Warn when it stays loud for longer than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kNoiseProduct, kOffset, "Added to the loudness", "dB", 10, nullptr, nullptr, -500, 500},
    {kWeatherProduct, kOffset, "Added to the wind's direction, so that north reads 0", "°", 1, nullptr, nullptr, -360, 360},
    {kSunProduct, kScale, "UV index: multiply by", "", 1000, "Makes up for what the window takes away. 5 means that a fifth gets through.", nullptr, 0, 0},
    {kStormProduct, kThreshold, "Warn when the storm is nearer than", "km", 1, nullptr, nullptr, 1, 63},
    {kStormProduct, kHoldMin, "The warning ends after the last lightning by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kWaterCanProduct, kEmptyContainerG, "Weight of an empty can", "kg", 1000, nullptr, nullptr, 0, 0},
    {kWaterCanProduct, kFullContainerG, "Weight of a full can", "kg", 1000, "This weight also calibrates the scale.", nullptr, 0, 0},
    {kWaterCanProduct, kRefillG, "Say \"refill\" when less water is left than", "kg", 1000, "1 kg is 1 litre.", nullptr, 0, 0},
    {kPurifierProduct, kHighPpm, "Too much dissolved above", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPressureProduct, kScale, "Range of the pressure sender", "MPa", 2000, "Printed on it, for example 0.5, 1 or 1.2.", nullptr, 0, 0},
    {kPressureProduct, kOffset, "Added to the pressure, so that open air reads 0", "kPa", 1, nullptr, nullptr, 0, 0},
    {kWellProduct, kEmptyMm, "From the cover down to the tip of the sender", nullptr, 1, nullptr, nullptr, 0, 0},
    {kWellProduct, kFullMm, "From the cover down to the water when the well is full", nullptr, 1, nullptr, nullptr, 0, 0},
    {kWellProduct, kScale, "Range of the hanging sender", "m of water", 1000, "Printed on it, for example 5 for 0 to 5 m.", nullptr, 0, 0},
    {kWellProduct, kOffset, "Added to the water above the sender", "mm", 1, nullptr, nullptr, 0, 0},
    {kWellProduct, kThreshold, "Warn when the well is below", "%", 1, "0 for never.", nullptr, 0, 100},
    {kHotWaterProduct, kHotC, "The pipe is hot above", nullptr, 1, "The pipe stays cooler than the water in the tank.", nullptr, 0, 0},
    {kHotWaterProduct, kMaxRunMin, "Remind when it stays hot for longer than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPowerCutProduct, kAlarmDelayMin, "Ignore power cuts shorter than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kInverterProduct, kLowMv, "Battery low below, for one 12 V battery", "V", 1000, "A 24 V pair is halved first.", nullptr, 0, 0},
    {kInverterProduct, kHighC, "Battery too hot above", nullptr, 1, nullptr, nullptr, 0, 0},
    {kInverterProduct, kScale, "Voltage: multiply by", "", 1000, "1 changes nothing. New number = old one x meter / what it shows.", nullptr, 0, 0},
    {kGeneratorProduct, kSensitivity, "How gentle a shaking counts as running, 1 to 10", nullptr, 1, "10 counts the gentlest.", nullptr, 0, 0},
    {kGeneratorProduct, kLowMv, "Starter battery low below, for 12 V", "V", 1000, "A 24 V set is halved first.", nullptr, 0, 0},
    {kGeneratorProduct, kHighC, "Engine too hot above", nullptr, 1, "The probe sits outside, so it shows less than the engine's own gauge.", nullptr, 0, 0},
    {kGeneratorProduct, kServiceHours, "Next service is due at", nullptr, 1, "The reading of the hour counter, not the hours from now.", nullptr, 0, 0},
    {kGeneratorProduct, kOffset, "Hours that were on the generator before", "hours", 1, nullptr, nullptr, 0, 0},
    {kGeneratorProduct, kScale, "Voltage: multiply by", "", 1000, "1 changes nothing. New number = old one x meter / what it shows.", nullptr, 0, 0},
    {kSolarProduct, kThreshold, "Counts as making nothing below", "W", 1, "An inverter draws a little at night.", nullptr, 0, 100000},
    {kSolarProduct, kQuietMinutes, "A new day begins after making nothing for", nullptr, 1, "Longer than any power cut, and shorter than the night.", nullptr, 0, 0},
    {kAcProduct, kLeastCoolingC, "A healthy AC cools the air by at least", nullptr, 1, nullptr, nullptr, 0, 0},
    {kAcProduct, kHighC, "Warn only while the room is warmer than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kBinProduct, kEmptyMm, "From the sensor down to the bottom of the empty bin", nullptr, 1, nullptr, nullptr, 31, 10000},
    {kBinProduct, kFullMm, "From the sensor down to the waste when full", nullptr, 1, nullptr, nullptr, 30, 9999},
    {kBinProduct, kThreshold, "Say \"full\" from", "%", 1, nullptr, nullptr, 1, 100},
    {kBinProduct, kDoorDelayMin, "Warn when the lid stays open for longer than", nullptr, 1, "0 for never.", nullptr, 0, 0},
    {kWateringProduct, kSwitchOn, "Watering by itself", "", 1, "Switching it on also gives one dose, as a test.", ON_OFF, 0, 0},
    {kWateringProduct, kWaterSeconds, "Length of one dose", nullptr, 1, nullptr, nullptr, 0, 0},
    {kWateringProduct, kScale, "Water given: multiply by", "", 1000, "Corrects the millilitres after you have measured a dose.", nullptr, 0, 0},
    {kCompostProduct, kLowC, "Wants turning when it cools below", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPetBowlProduct, kEmptyContainerG, "Weight of the empty bowl", "kg", 1000, nullptr, nullptr, 0, 0},
    {kPetBowlProduct, kFullContainerG, "Weight of the full bowl", "kg", 1000, "This weight also calibrates the scale.", nullptr, 0, 0},
    {kBuzzerProduct, kBuzzer, "Beep", "", 1, "Off: only the siren sounds, for example at night.", ON_OFF, 0, 0},
    {kBuzzerProduct, kSwitchOn, "Ring now", "", 1, "Until somebody presses its button.", "0=No|1=Ring", 0, 0},
    {kFallProduct, kHoldMin, "\"Someone is there\" ends after the last sign by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kFallProduct, kBuzzer, "Beep when somebody may have fallen", "", 1, "Changing it from off to on starts a test.", ON_OFF, 0, 0},
    {kSleepProduct, kHoldMin, "\"In bed\" ends after the last sign by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPlugProduct, kMaxRunMin, "Switches off by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPlugProduct, kClamp1Percent, "Share of real power of what is plugged in", nullptr, 1, "Its power factor: 100 for a heater, about 50 to 90 for most others.", nullptr, 0, 0},
    {kSwitchProduct, kMaxRunMin, "Switches off by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kCameraProduct, kHoldMin, "\"Motion\" ends after the last movement by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kCameraProduct, kSwitchOn, "Take pictures", "", 1, "Off: it only tells of motion.", ON_OFF, 0, 0},
    {kStoveProduct, kThreshold, "The stove is hot above", "°C", 1, nullptr, nullptr, 25, 80},
    {kStoveProduct, kAlarmDelayMin, "Remind when it stays hot for", nullptr, 1, "And again after each press of the button.", nullptr, 0, 0},
    {kLoopProduct, kScale, "Current: multiply by", "", 1000, "1 changes nothing. New number = old one x meter / what it shows.", nullptr, 0, 0},
    {kPulseCounterProduct, kScale, "One pulse counts as", "", 1000, "1 counts the pulses themselves.", nullptr, 0, 0},
    {kPulseCounterProduct, kOffset, "Added to the count", "", 1, "The meter's reading when the counter was fitted.", nullptr, 0, 0},
    {kPulseCounterProduct, kHoldMin, "It stands still when no pulse came for", nullptr, 1, nullptr, nullptr, 0, 0},
    {kProbeProduct, kProbeType, "Kind of thermocouple", "", 1, "The PT100 board ignores this.", "1=K|2=J|3=T|4=N|5=E|6=R|7=S|8=B", 1, 8},
    {kMachineProduct, kHighC, "Bearing too warm above", nullptr, 1, nullptr, nullptr, 0, 0},
    {kMachineProduct, kSensitivity, "How gentle a shaking counts as running, 1 to 10", nullptr, 1, "10 counts the gentlest.", nullptr, 0, 0},
    {kAirPressureProduct, kOffset, "Added to the pressure, so that open hoses read 0", "Pa", 10, nullptr, nullptr, -1000, 1000},
    {kCabinetProduct, kHoldMin, "\"Moved or knocked\" ends after the last movement by", nullptr, 1, nullptr, nullptr, 0, 0},
    {kTransformerProduct, kHighC, "Outside of the tank too hot above", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPipeProduct, kOffset, "Added to the reading", "mV", 1, nullptr, nullptr, 0, 0},
    {kPondProduct, kCalibrate, "Calibrate the probe", "", 1, "Afterwards choose \"Nothing\" again.", "0=Nothing|10000=It is in the air now|1=It is in water without oxygen now", 0, 10000},
    {kTurbidityProduct, kProbeType, "Kind of probe", "", 1, nullptr, "1=For muddy water|2=For clean water", 1, 2},
    {kTurbidityProduct, kThreshold, "Warn when cloudier than", "NTU", 1, "0 for never.", nullptr, 0, 10000},
    {kTurbidityProduct, kCalibrate, "Calibrate: the probe is now in water of", "NTU", 100, "0 for none, 0.01 for clear water.", nullptr, 0, 0},
    {kCattleProduct, kSensitivity, "How gentle a movement counts as active, 1 to 10", nullptr, 1, "10 counts the gentlest.", nullptr, 0, 0},
    {kGasCellProduct, kCalibrate, "Calibrate: the known gas that flows over the cell now", "ppm, or % oxygen", 100, "Only for trained people. 0 for none.", nullptr, 0, 0},
    {kParkingProduct, kZeroAgain, "Set zero again", "", 1, "Put in any other number than now while the bay is empty.", nullptr, 0, 0},
    {kRiverProduct, kEmptyMm, "From the sensor down to the water at its lowest", nullptr, 1, nullptr, nullptr, 0, 0},
    {kRiverProduct, kFullMm, "From the sensor down to the water at its highest", nullptr, 1, nullptr, nullptr, 0, 0},
    {kRiverProduct, kHighWaterMm, "Warn when the water is nearer to the sensor than", nullptr, 1, nullptr, nullptr, 0, 0},
    {kVehicleHealthProduct, kLowMv, "Car battery low below", "V", 1000, nullptr, nullptr, 0, 0},
    {kVehicleHealthProduct, kHighC, "Engine coolant too hot above", nullptr, 1, nullptr, nullptr, 0, 0},
    {kTyreProduct, kLowKpa, "Tyre pressure low below", nullptr, 1, "100 kPa is about 14.5 psi. 0 for never.", nullptr, 0, 0},
    {kPeopleProduct, kQuietMinutes, "Count from 0 again after this long without anybody", nullptr, 1, nullptr, nullptr, 0, 0},
    {kEquipmentProduct, kThreshold, "In this room when its signal is stronger than", "dBm", 1, "-80 at first. Nearer to 0 makes the room smaller.", nullptr, -120, 0},
    {kTourProduct, kRoundMin, "Round missed when nobody checks in for", nullptr, 1, nullptr, nullptr, 0, 0},
    {kTourProduct, kBuzzer, "Beep when somebody checks in", "", 1, "Off: only the light answers.", ON_OFF, 0, 0},
    {kMotorProduct, kMaxRunMin, "Stops by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kPumpStarterProduct, kMaxRunMin, "Stops by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kThreePhaseProduct, kMaxRunMin, "Stops by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kStarDeltaProduct, kMaxRunMin, "Stops by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kReversingProduct, kMaxRunMin, "Stops by itself after", nullptr, 1, "A little more than the whole way takes.", nullptr, 0, 0},
    {kReversingProduct, kReversePauseS, "Stands still before it turns the other way for", nullptr, 1, "Longer than the motor takes to stop. A big fan can take minutes.", nullptr, 0, 0},
    {kReversingProduct, kMotorMa, "Current on the motor's plate", "A", 1000, "It stops as jammed above twice this current. 0 switches that check off.", nullptr, 0, 0},
    {kDcMotorProduct, kNormalMa, nullptr, nullptr, 1, "0 until you know it: then nothing tells of a lost load.", nullptr, 0, 0},
    {kDcMotorProduct, kDryPercent, "Without load below this share of the normal current", nullptr, 1, nullptr, nullptr, 0, 0},
    {kDcMotorProduct, kMaxRunMin, "Stops by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kDriveProduct, kMaxRunMin, "Stops by itself after", nullptr, 1, nullptr, nullptr, 0, 0},
    {kDriveProduct, kProofS, "Longest time to come to a stand", nullptr, 1, nullptr, nullptr, 0, 0},
    {kDriveProduct, kSpeedSet, "Speed when a start names none", "%", 10, "Below 60 % the unit starts nothing.", nullptr, 0, 0},
    {kHeavyMotorProduct, kProofS, nullptr, nullptr, 1, "The plant has to start or stop the motor within this time, its warning horn included.", nullptr, 0, 0},
    {kHeavyMotorProduct, kMotorMa, "Current on the motor's plate", "A", 1000, "0 means that no clamp is fitted.", nullptr, 0, 0},
    {kHeavyMotorProduct, kClampAmps, "Current in the motor's cable for 1 V from the clamp", nullptr, 1, "5 times the ratio of the current transformer.", nullptr, 0, 0},
    {kMotorButtonProduct, kBuzzer, "Beep", "", 1, "Off: it beeps only when a stop fails.", ON_OFF, 0, 0},
};
#undef ON_OFF
#undef EVERY_TENTH

// What a reading is called, where the word in sensor_link.h is too general. At most 24 letters.
struct Reading {
  uint16_t product;
  uint8_t code;
  uint8_t which;  // 1 for the first of its kind in a report, 2 for the second
  const char* label;
};
static const Reading kReadings[] = {
    // The sensor's own case. Good to know that the sun heats it, but not the air or the water
    {kTankProduct, kTemperature, 1, "Inside the case"}, {kFlowProduct, kTemperature, 1, "Inside the case"},
    {kLeakProduct, kTemperature, 1, "Inside the case"}, {kSoilProduct, kTemperature, 1, "Inside the case"},
    {kPowerProduct, kTemperature, 1, "Inside the case"}, {kRainProduct, kTemperature, 1, "Inside the case"},
    {kPressureProduct, kTemperature, 1, "Inside the case"}, {kWellProduct, kTemperature, 1, "Inside the case"},
    {kSolarProduct, kTemperature, 1, "Inside the case"}, {kWateringProduct, kTemperature, 1, "Inside the case"},
    {kLoopProduct, kTemperature, 1, "Inside the case"}, {kRiverProduct, kTemperature, 1, "Inside the case"},
    {kTiltProduct, kTemperature, 1, "Inside the case"}, {kTyreProduct, kTemperature, 1, "Inside the case"},
    {kGeneratorProduct, kTemperature, 1, "Engine"}, {kGeneratorProduct, kTemperature, 2, "Inside the case"},
    {kProbeProduct, kTemperature, 1, "Probe"}, {kProbeProduct, kTemperature, 2, "Inside the case"},
    {kAcProduct, kTemperature, 1, "Air going in"}, {kAcProduct, kTemperature, 2, "Air coming out"},
    {kFridgeProduct, kTemperature, 1, "Fridge"}, {kPurifierProduct, kTemperature, 1, "Pipe"},
    {kHotWaterProduct, kTemperature, 1, "Pipe"}, {kFishTankProduct, kTemperature, 1, "Water"},
    {kPondProduct, kTemperature, 1, "Water"}, {kWaterChemistryProduct, kTemperature, 1, "Water"},
    {kTurbidityProduct, kTemperature, 1, "Water"}, {kInverterProduct, kTemperature, 1, "Battery"},
    {kCompostProduct, kTemperature, 1, "Core of the heap"}, {kStoveProduct, kTemperature, 1, "Hottest spot"},
    {kMachineProduct, kTemperature, 1, "Bearing housing"}, {kTransformerProduct, kTemperature, 1, "Outside of the tank"},
    {kCrackProduct, kTemperature, 1, "Gauge"},

    {kTankProduct, kDistance, 1, "Down to the water"}, {kWellProduct, kDistance, 1, "Down to the water"},
    {kRiverProduct, kDistance, 1, "Down to the water"}, {kBinProduct, kDistance, 1, "Down to the waste"},
    {kWaterCanProduct, kVolume, 1, "Water left"},
    {kGasProduct, kWeight, 1, "On the scale"}, {kWaterCanProduct, kWeight, 1, "On the scale"},
    {kPantryProduct, kWeight, 1, "On the scale"}, {kPetBowlProduct, kWeight, 1, "On the scale"},
    {kPowerProduct, kPower, 1, "Whole house"}, {kPowerProduct, kPower, 2, "Clamp 1"},
    {kPowerProduct, kPower, 3, "Clamp 2"}, {kPowerProduct, kPower, 4, "Clamp 3"},
    {kPowerProduct, kEnergy, 1, "Whole house, total"}, {kPowerProduct, kEnergy, 2, "Clamp 1, total"},
    {kPowerProduct, kEnergy, 3, "Clamp 2, total"}, {kPowerProduct, kEnergy, 4, "Clamp 3, total"},
    {kSolarProduct, kPower, 1, "Solar power"}, {kSolarProduct, kPower, 2, "Clamp 1"},
    {kSolarProduct, kPower, 3, "Clamp 2"}, {kSolarProduct, kPower, 4, "Clamp 3"},
    {kSolarProduct, kEnergy, 1, "Made in total"},
    {kPressureProduct, kLiquidPressure, 1, "Pressure"}, {kPressureProduct, kLiquidPressure, 2, "Lowest pressure"},
    {kPressureProduct, kLiquidPressure, 3, "Highest pressure"}, {kPressureProduct, kVoltage, 1, "Sender's voltage"},
    {kWellProduct, kVoltage, 1, "Sender's voltage"}, {kSoilProduct, kVoltage, 1, "Probe's voltage"},
    {kWateringProduct, kVoltage, 1, "Probe's voltage"}, {kGeneratorProduct, kVoltage, 1, "Starter battery"},
    {kInverterProduct, kVoltage, 1, "Battery voltage"}, {kVehicleHealthProduct, kVoltage, 1, "Car battery"},
    {kStreetlightProduct, kCurrent, 1, "Lamp's current"}, {kStreetlightProduct, kLight, 1, "Light from the ground"},
    {kStoveProduct, kRunning, 1, "Stove is hot"}, {kStoveProduct, kRunTime, 1, "Hot for"},
    {kHotWaterProduct, kRunTime, 1, "Hot for"}, {kParkingProduct, kVehicle, 1, "Bay is taken"},
    {kCameraProduct, kSwitchedOn, 1, "Takes pictures"}, {kBuzzerProduct, kSwitchedOn, 1, "Ringing"},
    {kPetFinderProduct, kMotion, 1, "Moving"}, {kHeavyMotorProduct, kRemoteAllowed, 1, "Plant chose the radio"},
    {kDcMotorProduct, kRunningDry, 1, "Dry, or without load"}, {kDcMotorProduct, kMainsOn, 1, "24 V supply"},

    {kDoorProduct, kCount, 1, "Times opened"}, {kGateProduct, kCount, 1, "Times opened"},
    {kMedicineProduct, kCount, 1, "Times opened"}, {kLetterboxProduct, kCount, 1, "Visits with post"},
    {kMotionProduct, kCount, 1, "Times somebody came"}, {kPresenceProduct, kCount, 1, "Times somebody came"},
    {kVehicleProduct, kCount, 1, "Vehicles so far"}, {kParkingProduct, kCount, 1, "Cars so far"},
    {kCallProduct, kCount, 1, "Times pressed"}, {kShakeProduct, kCount, 1, "Times disturbed"},
    {kFloodProduct, kCount, 1, "Times the water rose"}, {kStormProduct, kCount, 1, "Lightning in an hour"},
    {kRangeProduct, kCount, 1, "Place number"}, {kPulseProduct, kCount, 1, "Checks so far"},
    {kEquipmentProduct, kCount, 1, "Things in this room"}, {kTourProduct, kCount, 1, "Check-in number"},
    {kMotorButtonProduct, kCount, 1, "Orders so far"},

    // What an alarm is about: the display and the page show these words by themselves
    {kFlowProduct, kLeak, 1, "Water never stops"}, {kFlowProduct, kLeftOn, 1, "Long use of water"},
    {kHotWaterProduct, kLeftOn, 1, "Hot for too long"}, {kStoveProduct, kLeftOn, 1, "Stove still on"},
    {kPumpProduct, kLeftOn, 1, "Pump left on"}, {kAcProduct, kAlarm, 1, "Cooling is weak"},
    {kAirPressureProduct, kAlarm, 1, "Pressure is low"}, {kCabinetProduct, kAlarm, 1, "Too hot or too damp"},
    {kCattleProduct, kAlarm, 1, "Still for too long"}, {kCompostProduct, kAlarm, 1, "Too hot, or turn it"},
    {kConcreteProduct, kAlarm, 1, "Past a heat limit"}, {kCrackProduct, kAlarm, 1, "The crack has moved"},
    {kFishTankProduct, kAlarm, 1, "Water too warm/cold"}, {kFridgeProduct, kAlarm, 1, "Look at the fridge"},
    {kGasCellProduct, kAlarm, 1, "Gas or oxygen alarm"}, {kGeneratorProduct, kAlarm, 1, "Look at the generator"},
    {kGrainProduct, kAlarm, 1, "Grain is heating up"}, {kInverterProduct, kAlarm, 1, "Look at the battery"},
    {kLoopProduct, kAlarm, 1, "Outside your limits"}, {kMachineProduct, kAlarm, 1, "Shaking or too warm"},
    {kNoiseProduct, kAlarm, 1, "Loud for too long"}, {kPipeProduct, kAlarm, 1, "Protection not right"},
    {kPondProduct, kAlarm, 1, "Oxygen is low"}, {kPressureProduct, kAlarm, 1, "Pressure is low"},
    {kProbeProduct, kAlarm, 1, "Outside your limits"}, {kPulseProduct, kAlarm, 1, "Outside your limits"},
    {kPurifierProduct, kAlarm, 1, "Too much dissolved"}, {kShipmentProduct, kAlarm, 1, "A limit was passed"},
    {kPlugProduct, kAlarm, 1, "Switched itself off"}, {kSolarProduct, kAlarm, 1, "No solar power"},
    {kStormProduct, kAlarm, 1, "Storm may be near"}, {kTiltProduct, kAlarm, 1, "It has tilted"},
    {kTransformerProduct, kAlarm, 1, "A limit was passed"}, {kTurbidityProduct, kAlarm, 1, "Water is too cloudy"},
    {kVehicleHealthProduct, kAlarm, 1, "Battery or engine"},
};

// What the number of a reading stands for, or null for a plain number.
inline const char* said(const Item& value) {
  switch (value.code) {
    case kRefusedWhy: return value.value > 0 ? whyText(static_cast<uint8_t>(value.value)) : "None was refused";
    case kDirection: return value.value > 0 ? "Forward" : value.value < 0 ? "Backward" : "Stands still";
    case kAtEnd: return value.value > 0 ? "At the forward end" : value.value < 0 ? "At the backward end" : "On its way";
    default: return nullptr;
  }
}

inline const Product* product(uint16_t code) {
  for (const Product& p : kGuides) if (p.code == code) return &p;
  return nullptr;
}

// How to show a setting of this product, with nothing left out.
inline Setting setting(uint16_t product, uint8_t code) {
  const Setting* found = nullptr;
  for (const Setting& s : kSettings) {
    if (s.code != code || (s.product != product && s.product != 0)) continue;
    if (s.product == product || !found) found = &s;
  }
  const SettingKind* k = settingKind(code);
  Setting out = found ? *found : Setting{product, code, nullptr, nullptr, 1, nullptr, nullptr, 0, 0};
  if (!out.label) out.label = k ? k->label : "Setting";
  if (!out.unit) out.unit = k ? k->unit : "";
  if (out.lowest == 0 && out.highest == 0) {
    out.lowest = k ? k->lowest : INT32_MIN;
    out.highest = k ? k->highest : INT32_MAX;
  }
  return out;
}

// The name of the reading at this place in a report.
inline const char* reading(uint16_t product, const Report& report, size_t index) {
  const uint8_t code = report.values.list[index].code;
  uint8_t which = 1;
  for (size_t i = 0; i < index; i++) which += report.values.list[i].code == code;
  for (const Reading& r : kReadings) if (r.product == product && r.code == code && r.which == which) return r.label;
  const ValueKind* k = valueKind(code);
  return k ? k->label : "Value";
}
}  // namespace guide
