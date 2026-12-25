# Radio protocol, version 1

This is what sensors and the receiver say to each other. [`sensor_link.h`](sensor_link.h) reads and writes it, in plain C++ without any dependencies.

A sensor wakes, sends a **report**, listens for about a second for the **answer**, and sleeps. If no answer comes, it sends the same report again, up to three times.

Radio settings: 865.4025 MHz, bandwidth 125 kHz, spreading factor 9, coding rate 4/7, sync word 0x12, preamble 12, CRC on.

## Report

| Bytes | What |
|---|---|
| 1 | `0x53` |
| 1 | Version, 1 |
| 2 | The sensor's number, not 0 |
| 4 | Sequence number |
| 2 | Product code, 0 for unknown |
| 1 | Flags: 1 charging, 2 battery low, 4 just restarted, 8 has LoRaWAN keys |
| 1 | Transmit power in dBm, signed |
| 2 | Battery in millivolts, 0 for none |
| 1 | Number of readings (upper 4 bits, up to 12) and of settings (lower 4 bits, up to 8) |
| 2 to 6 each | The readings, the most important first, and then the settings |
| 4 | Tag |

## Answer

| Bytes | What |
|---|---|
| 1 | `0x41` |
| 1 | Version, 1 |
| 2, 4 | The sensor's number and the sequence number of the report |
| 1 | How well it was heard: signal to noise ratio in dB, signed |
| 1 | Command: 0 none, 1 use LoRaWAN |
| 1 | 1 to ask for all settings with the next report |
| 1 | Number of settings |
| 2 to 6 each | The settings to change |
| 4 | Tag |

Numbers go lowest byte first. The **tag** is the lower half of SipHash-2-4 over everything before it, with the 16-byte `LINK_KEY`.

A **reading or a setting** is a code of one byte and a whole number. The number is folded, so that small negative ones stay short (0, -1, 1, -2 become 0, 1, 2, 3), and sent 7 bits at a time, lowest first, with the top bit set on all bytes but the last.

**Sequence numbers** only go up, also across restarts: the upper half counts restarts and is kept in flash. The receiver answers a repeated number again, but counts it once, and ignores lower ones.

## Settings

A sensor sends all its settings with its first report after a restart, after a change, and when it is asked to. This is how the receiver learns what it can change. The receiver sends the wanted values with every answer until the sensor reports them back. After five tries it gives up and says so on the web page.

## Readings

A reading that could not be taken is left out. If a sensor sends the same code twice, the second one is called, for example, `temperature_2_c`. An old receiver shows a code it does not know as `value_<code>` and passes it on. Some yes-or-no readings are alarms: the receiver warns when they say yes, without any limit being set.

| Code | Name | Label | Unit | Steps of |
|---|---|---|---|---|
| 1 | `distance_mm` | Distance | mm | 1 |
| 2 | `level_percent` | Level | % | 0.1 |
| 3 | `volume_litres` | Volume | litres | 1 |
| 4 | `temperature_c` | Temperature | °C | 0.1 |
| 5 | `humidity_percent` | Humidity | % | 0.1 |
| 6 | `air_pressure_hpa` | Air pressure | hPa | 0.1 |
| 7 | `weight_kg` | Weight | kg | 0.001 |
| 8 | `voltage_mv` | Voltage | mV | 1 |
| 9 | `current_ma` | Current | mA | 1 |
| 10 | `power_w` | Power | W | 0.1 |
| 11 | `energy_kwh` | Energy | kWh | 0.001 |
| 12 | `flow_lpm` | Flow | litres/min | 0.01 |
| 13 | `count` | Count | number | 1 |
| 14 | `open` | Open | yes or no |  |
| 15 | `leak` | Leak | yes or no, a yes is an alarm |  |
| 16 | `motion` | Motion | yes or no |  |
| 17 | `running` | Running | yes or no |  |
| 18 | `light_lux` | Light | lux | 1 |
| 19 | `co2_ppm` | CO2 | ppm | 1 |
| 20 | `pm2_5` | PM2.5 | ug/m3 | 0.1 |
| 21 | `soil_moisture_percent` | Soil moisture | % | 0.1 |
| 22 | `ph` | pH | number | 0.01 |
| 23 | `dissolved_solids_ppm` | Dissolved solids | ppm | 1 |
| 24 | `rain_mm` | Rain | mm | 0.1 |
| 25 | `liquid_pressure_kpa` | Liquid pressure | kPa | 0.1 |
| 26 | `running_dry` | Running dry | yes or no, a yes is an alarm |  |
| 27 | `left_on` | Left on | yes or no, a yes is an alarm |  |
| 28 | `run_time_min` | Run time | minutes | 1 |
| 29 | `needs_water` | Needs water | yes or no, a yes is an alarm |  |
| 30 | `used_24h_litres` | Used in 24 hours | litres | 1 |
| 31 | `total_litres` | Meter total | litres | 1 |
| 32 | `days_left` | Days left | days | 1 |
| 33 | `gas_left_kg` | Gas left | kg | 0.001 |
| 34 | `freezer_temperature_c` | Freezer | °C | 0.1 |
| 35 | `warmest_c` | Warmest | °C | 0.1 |
| 36 | `warm_min` | Too warm for | minutes | 1 |
| 37 | `alarm` | Alarm | yes or no, a yes is an alarm |  |

## Setting codes

| Code | Name | Label | Unit | Range |
|---|---|---|---|---|
| 1 | `period_s` | Time between readings | s | 60 to 43200 |
| 2 | `empty_mm` | Sensor to surface when empty | mm | 31 to 10000 |
| 3 | `full_mm` | Sensor to surface when full | mm | 30 to 9999 |
| 4 | `capacity_litres` | Size | litres | 1 to 1000000 |
| 5 | `offset` | Added to the reading |  | -1000000 to 1000000 |
| 6 | `scale_per_mille` | Reading multiplied by | /1000 | 1 to 1000000 |
| 7 | `threshold` | Threshold |  | -1000000 to 1000000 |
| 8 | `buzzer` | Beep on alarm (0 or 1) |  | 0 to 1 |
| 9 | `normal_ma` | Current when pumping normally | mA | 0 to 100000 |
| 10 | `dry_percent` | Dry when below this share of normal | % | 10 to 95 |
| 11 | `max_run_min` | Longest normal run | minutes | 1 to 1440 |
| 12 | `dry_mv` | Probe voltage in dry soil | mV | 0 to 3300 |
| 13 | `wet_mv` | Probe voltage in wet soil | mV | 0 to 3300 |
| 14 | `quiet_minutes` | Quiet time expected each day | minutes | 20 to 720 |
| 15 | `run_litres` | Warn when one use passes | litres | 10 to 100000 |
| 16 | `empty_weight_g` | Empty weight, stamped on the cylinder | g | 1000 to 60000 |
| 17 | `full_gas_g` | Gas in a full one | g | 500 to 50000 |
| 18 | `pulses_per_kwh` | Meter flashes per kWh |  | 0 to 100000 |
| 19 | `mains_volts` | Mains voltage | V | 100 to 480 |
| 20 | `clamp_1_percent` | Clamp 1 power factor | % | 1 to 200 |
| 21 | `clamp_2_percent` | Clamp 2 power factor | % | 1 to 200 |
| 22 | `clamp_3_percent` | Clamp 3 power factor | % | 1 to 200 |
| 23 | `fridge_high_c` | Fridge too warm above | °C | -30 to 30 |
| 24 | `fridge_low_c` | Fridge too cold below | °C | -30 to 30 |
| 25 | `freezer_high_c` | Freezer too warm above | °C | -40 to 10 |
| 26 | `alarm_delay_min` | Warn after | minutes | 1 to 720 |
| 27 | `door_delay_min` | Warn when the door is open for | minutes | 0 to 120 |

## Product codes

They only give a new sensor its first name on the receiver.

| Code | Name |
|---|---|
| 1 | Tank |
| 2 | Flow |
| 3 | Pump |
| 4 | LPG scale |
| 5 | Leak |
| 6 | Fridge |
| 7 | Soil |
| 8 | Power |

## Adding a code

Add a line to the tables in `sensor_link.h` and `payload_formatter.js`, run `tests/run.sh`, and copy `sensor_link.h` to the receiver and to the new sensor. Never change or reuse a code that is in use. Sensors that are already out there do not need an update.

## Over LoRaWAN

The network numbers and encrypts messages itself, so only the content is sent, on port 1: version (1), flags (1), battery (2), and then the readings as above.

A downlink is a command (1 byte: 0 none, 1 use LoRaWAN, 2 use the home receiver) followed by the settings to change. [`payload_formatter.js`](payload_formatter.js) does both for The Things Stack and ChirpStack 4.
