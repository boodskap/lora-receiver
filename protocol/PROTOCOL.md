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

A reading that could not be taken is left out. If a sensor sends the same code twice, the second one is called, for example, `temperature_2_c`. An old receiver shows a code it does not know as `value_<code>` and passes it on.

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
| 15 | `leak` | Leak | yes or no |  |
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

## Adding a code

Add a line to the tables in `sensor_link.h` and `payload_formatter.js`, run `tests/run.sh`, and copy `sensor_link.h` to the receiver and to the new sensor. Never change or reuse a code that is in use. Sensors that are already out there do not need an update.

## Over LoRaWAN

The network numbers and encrypts messages itself, so only the content is sent, on port 1: version (1), flags (1), battery (2), and then the readings as above.

A downlink is a command (1 byte: 0 none, 1 use LoRaWAN, 2 use the home receiver) followed by the settings to change. [`payload_formatter.js`](payload_formatter.js) does both for The Things Stack and ChirpStack 4.
