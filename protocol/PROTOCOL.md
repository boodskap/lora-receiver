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
| 38 | `uv_index` | UV index | number | 0.1 |
| 39 | `wind_speed_kmh` | Wind | km/h | 0.1 |
| 40 | `wind_gust_kmh` | Strongest gust | km/h | 0.1 |
| 41 | `wind_direction_degrees` | Wind from | ° | 1 |
| 42 | `noise_db` | Noise | dB | 0.1 |
| 43 | `noise_peak_db` | Loudest | dB | 0.1 |
| 44 | `lightning_distance_km` | Lightning distance | km | 1 |
| 45 | `mains_on` | Mains power | yes or no |  |
| 46 | `power_cut` | Power cut | yes or no, a yes is an alarm |  |
| 47 | `outage_min` | Last power cut | minutes | 1 |
| 48 | `called` | Someone is calling | yes or no, a yes is an alarm |  |
| 49 | `full` | Full | yes or no, a yes is an alarm |  |
| 50 | `finished` | Finished | yes or no, a yes is an alarm |  |
| 51 | `missed` | Not opened in time | yes or no, a yes is an alarm |  |
| 52 | `disturbed` | Moved or knocked | yes or no, a yes is an alarm |  |
| 53 | `left_open` | Left open | yes or no, a yes is an alarm |  |
| 54 | `water_high` | Water is rising | yes or no, a yes is an alarm |  |
| 55 | `water_low` | Water is low | yes or no, a yes is an alarm |  |
| 56 | `refill` | Time to refill | yes or no, a yes is an alarm |  |
| 57 | `mould_risk` | Damp, mould may grow | yes or no, a yes is an alarm |  |
| 58 | `stuffy` | Open a window | yes or no, a yes is an alarm |  |
| 59 | `arrived` | Something arrived | yes or no, a yes is an alarm |  |
| 60 | `presence` | Someone is there | yes or no |  |
| 61 | `vehicle` | Vehicle is there | yes or no |  |
| 62 | `hot_water` | Hot water is ready | yes or no |  |
| 63 | `watering` | Watering | yes or no |  |
| 64 | `water_given_ml` | Water given | ml | 1 |
| 65 | `cooling_c` | Air cooled by | °C | 0.1 |
| 66 | `rain_24h_mm` | Rain in 24 hours | mm | 0.1 |
| 67 | `rain_rate_mmh` | Rain rate | mm/h | 0.1 |
| 68 | `pm1` | PM1 | ug/m3 | 0.1 |
| 69 | `pm10` | PM10 | ug/m3 | 0.1 |
| 70 | `energy_today_kwh` | Made today | kWh | 0.001 |
| 71 | `latitude` | Latitude | ° | 0.00001 |
| 72 | `longitude` | Longitude | ° | 0.00001 |
| 73 | `signal_noise_db` | Signal above noise | dB | 1 |
| 74 | `gas_lel_percent` | Gas, share of the explosive level | % | 0.1 |
| 75 | `gas_leak` | Gas leak | yes or no, a yes is an alarm |  |
| 76 | `smoke` | Smoke | yes or no, a yes is an alarm |  |
| 77 | `co_ppm` | Carbon monoxide | ppm | 1 |
| 78 | `co_alarm` | Carbon monoxide alarm | yes or no, a yes is an alarm |  |
| 79 | `fallen` | Someone may have fallen | yes or no, a yes is an alarm |  |
| 80 | `pulse_bpm` | Pulse | beats/min | 1 |
| 81 | `oxygen_percent` | Blood oxygen | % | 0.1 |
| 82 | `breathing_per_min` | Breathing | breaths/min | 0.1 |
| 83 | `in_bed` | In bed | yes or no |  |
| 84 | `switched_on` | Switched on | yes or no |  |
| 85 | `sensor_fault` | Sensor needs checking | yes or no, a yes is an alarm |  |
| 86 | `photos` | Photos | number | 1 |
| 87 | `position_age_min` | Position is from | minutes ago | 1 |

## Setting codes

| Code | Name | Label | Unit | Range |
|---|---|---|---|---|
| 1 | `period_s` | Time between readings | s | 60 to 43200 |
| 2 | `empty_mm` | Sensor to surface when empty | mm | 31 to 100000 |
| 3 | `full_mm` | Sensor to surface when full | mm | 30 to 99999 |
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
| 28 | `rain_um_per_tip` | Rain for one tip | um | 50 to 2000 |
| 29 | `wind_mm_per_turn` | Wind that passes in one turn | mm | 100 to 20000 |
| 30 | `height_m` | Height above the sea | m | 0 to 6000 |
| 31 | `co2_high_ppm` | Open a window above | ppm | 400 to 5000 |
| 32 | `hold_min` | Stays yes after the last movement | minutes | 1 to 240 |
| 33 | `empty_container_g` | Weight of the empty container | g | 0 to 100000 |
| 34 | `full_container_g` | Weight of a full one | g | 100 to 200000 |
| 35 | `refill_g` | Refill when less than this is left | g | 0 to 100000 |
| 36 | `expected_hours` | Warn when not opened for | hours | 1 to 72 |
| 37 | `hot_c` | Water is hot above | °C | 30 to 80 |
| 38 | `high_c` | Too warm above | °C | -40 to 125 |
| 39 | `low_c` | Too cold below | °C | -40 to 125 |
| 40 | `least_cooling_c` | Least cooling to expect | °C | 1 to 25 |
| 41 | `sensitivity` | Sensitivity, 10 is the highest |  | 1 to 10 |
| 42 | `low_mv` | Too low below | mV | 0 to 100000 |
| 43 | `low_kpa` | Too low below | kPa | 0 to 2000 |
| 44 | `high_ppm` | Too high above | ppm | 0 to 5000 |
| 45 | `water_seconds` | Water for | s | 1 to 3600 |
| 46 | `water_below_percent` | Water when the soil is below | % | 0 to 100 |
| 47 | `still_min` | Finished after standing still for | minutes | 1 to 60 |
| 48 | `switch_on` | Switch on (1) or off (0) |  | 0 to 1 |
| 49 | `high_gas_percent` | Gas alarm above, share of the explosive level | % | 1 to 50 |
| 50 | `high_co_ppm` | Carbon monoxide alarm above | ppm | 10 to 400 |
| 51 | `low_pulse` | Pulse too low below | beats/min | 20 to 200 |
| 52 | `high_pulse` | Pulse too high above | beats/min | 40 to 250 |
| 53 | `low_oxygen_percent` | Blood oxygen too low below | % | 50 to 100 |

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
| 9 | Door |
| 10 | Letterbox |
| 11 | Gate |
| 12 | Motion |
| 13 | Room |
| 14 | Car |
| 15 | Call button |
| 16 | Medicine box |
| 17 | Locker |
| 18 | Room climate |
| 19 | Fresh air |
| 20 | Dust |
| 21 | Noise |
| 22 | Rain gauge |
| 23 | Wind |
| 24 | Weather |
| 25 | Sun |
| 26 | Storm |
| 27 | Water can |
| 28 | Purifier |
| 29 | Water pressure |
| 30 | Well |
| 31 | Hot water |
| 32 | Flood |
| 33 | Fish tank |
| 34 | Power cut |
| 35 | Inverter |
| 36 | Rooftop solar |
| 37 | AC |
| 38 | Washing |
| 39 | Bin |
| 40 | Pantry |
| 41 | Balcony |
| 42 | Watering |
| 43 | Compost |
| 44 | Pet bowl |
| 45 | Pet finder |
| 46 | Range tester |
| 47 | Wall display |
| 48 | Buzzer |
| 49 | Gas leak |
| 50 | Smoke |
| 51 | CO |
| 52 | Fall |
| 53 | Pulse |
| 54 | Sleep |
| 55 | Smart plug |
| 56 | Switch |
| 57 | Camera |
| 58 | Stove |

## Adding a code

Add a line to the tables in `sensor_link.h` and `payload_formatter.js`, run `tests/run.sh`, and copy `sensor_link.h` to the receiver and to the new sensor. Never change or reuse a code that is in use. Sensors that are already out there do not need an update.

## Over LoRaWAN

The network numbers and encrypts messages itself, so only the content is sent, on port 1: version (1), flags (1), battery (2), and then the readings as above.

A downlink is a command (1 byte: 0 none, 1 use LoRaWAN, 2 use the home receiver) followed by the settings to change. [`payload_formatter.js`](payload_formatter.js) does both for The Things Stack and ChirpStack 4.
