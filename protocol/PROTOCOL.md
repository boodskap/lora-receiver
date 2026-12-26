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

Numbers go lowest byte first. The **tag** is the lower half of SipHash-2-4 over everything before it, with a 16-byte key.

**Keys.** A sensor starts with the published `LINK_KEY` from its `config.h`. The receiver makes a random key for its home, and a person types it into the sensor over USB, as `key` and 32 hexadecimal digits. The receiver tries both keys and answers with the one that fits. After a sensor has used the home key once, the receiver believes that number only with the home key, until it is forgotten on the page.

A **reading or a setting** is a code of one byte and a whole number. The number is folded, so that small negative ones stay short (0, -1, 1, -2 become 0, 1, 2, 3), and sent 7 bits at a time, lowest first, with the top bit set on all bytes but the last.

**Sequence numbers** only go up, also across restarts: the upper half counts restarts and is kept in flash. The receiver answers a repeated number again, but counts it once, and ignores lower ones.

## Orders to motor units

Units that start or stop something, such as a motor, have a supply of their own and listen all the time, so an order goes out at once instead of waiting for a report. [`order_link.h`](order_link.h) reads and writes these messages and holds the unit's side of the rules. The radio settings are the same.

**A key for each unit.** Such a unit makes a random 16-byte key at its first start and shows it only over USB. It is typed into the receiver's page together with the unit's number. All its messages use this key, its reports too, so neither another sensor nor anybody who knows `LINK_KEY` or the home key can speak for it or give it orders.

**Order**, from the receiver:

| Bytes | What |
|---|---|
| 1 | `0x4F` |
| 1 | Version, 1 |
| 2 | The unit's number |
| 4 | Ticket, from the unit's last reply |
| 4 | Random number of the receiver, new for each order |
| 1 | 0 tell your state, 1 stop, 2 start |
| 1 | Who asks: 0 a person at the page, 1 a button, 2 a rule in the receiver, 3 Boodskap |
| 1 | Number of settings that follow, up to 3 |
| 2 to 6 each | For a start: `speed_set`, `direction_set`. From a [button](#buttons): `motor_number` |
| 8 | Tag, all 8 bytes of SipHash-2-4 |

**Reply**, from the unit:

| Bytes | What |
|---|---|
| 1 | `0x52` |
| 1 | Version, 1 |
| 2 | The unit's number |
| 4 | The receiver's random number, from the order |
| 4 | Ticket for the next order |
| 1 | 0 told, 1 use the new ticket, 2 taken, 3 refused |
| 1 | Why it was refused |
| 1 | State now: 1 running, 2 remote control allowed, 4 tripped |
| 2 | Seconds until a start would be possible, 0 if not known |
| 8 | Tag, 8 bytes |

**Tickets** keep out old orders. A ticket is a random number that is good for one order. For a start it must also be no more than 5 seconds old. An order with any other ticket does nothing: the unit replies with a new ticket, and the receiver sends the order again with that one. So a start usually takes two rounds and a stop one, a recorded order is worthless, and a start that somebody holds back is worthless after 5 seconds.

**Repeats.** If no reply comes, the receiver sends the same order again. The unit does it once and repeats its reply. A start is tried for 12 seconds and a stop for 60, and after that the receiver says that there was no answer. It never sends a start later by itself.

**Taken is not done.** Whether the motor runs is only known from the unit's next report, from the starter's own contact and the current. If the motor does not do as it was told in the time of `proof_s`, the unit reports `not_obeyed`.

| Why | Meaning |
|---|---|
| 1 | The selector at the motor is not on Remote |
| 2 | The motor has to rest first |
| 3 | Too many starts in 24 hours |
| 4 | The motor's protection has tripped |
| 5 | The supply is missing or faulty |
| 6 | The motor is already running |
| 7 | The motor is still stopping |
| 8 | It ran dry |
| 9 | The unit found a fault in itself |
| 10 | It was stopped at the motor, or its protection tripped. Somebody has to turn its selector away from Remote and back |
| 11 | It has to wait before it turns the other way |
| 12 | It has reached the end of its way |
| 13 | This unit cannot do that |
| 14 | The plant's own control does not allow it |
| 15 | The receiver knows no such motor |
| 16 | The motor unit has not been heard lately |
| 17 | The motor unit did not answer |
| 18 | The automatic rule has reached the point where the motor stops |

15 to 18 come from the receiver and not from the unit.

The reading `refused` has the same numbers, and 0 for none. A stop is never refused.

**What this does not do.** Anybody can block the radio, and then neither a start nor a stop gets through. So a unit has to stop by itself when it loses contact (`link_loss_min`), and a stop by radio is not an emergency stop. Orders do not go over LoRaWAN yet.

### Orders from Boodskap

If this is allowed for a motor on the receiver's page, the receiver asks the motor's Thing for commands about every 2 seconds:

| Command | Value | What it does |
|---|---|---|
| `start` | none or `true` | Starts the motor |
| `start` | a number from 0 to 100, or `forward` or `backward` | Starts it with this speed in percent, or this direction, if the unit can do that |
| `stop` | none, or anything but `false` | Stops it |
| `motor` | `true` or `false` | Starts or stops it, for a switch on the Board |

Anything else does nothing. Boodskap keeps a command for an hour while nobody asks for it, and does not say when it was given. So the receiver notes its last asking that brought nothing new: any command that comes after it is younger than that. **It refuses a start that may be older than 10 seconds**, which includes all that come just after a restart or a gap in the internet. Then the order goes to the unit for at most 12 seconds, as from the page. A stop is done even when it is late.

The command is only marked as done when the unit has taken the order. What became of it is sent to the Thing as `last_order` and `last_order_result`. Whether the motor runs is in its own report.

### Automatic rules

A rule starts a motor when a sensor's reading has come to one number and stops it at another. If the start number is the lower one it fills, otherwise it empties. [`rules.h`](../firmware/receiver/rules.h) holds the logic.

- It starts the motor only at a new report of the sensor, if the motor unit has been heard lately, remote control is allowed there, and no alarm is on.
- It stops the motor when the number is reached, and repeats that every minute while the motor still says that it runs.
- **If the sensor falls silent it stops the motor**: after two of its report times and a minute, and after 30 minutes at the latest. A motor that a person started goes on, but stops at the stop number too.
- After a restart of the receiver the sensor gets 30 minutes to report.
- After a person's stop, on the page, with a button or from Boodskap, the rule waits until a person presses Start or **Continue the automatic rule**. It also remembers this without power.
- A stop at the motor itself is up to the motor unit: it refuses starts until somebody turns its selector away from Remote and back.
- It can't be switched on while the sensor still speaks with the published key, because then anybody could pose as the sensor.

### Buttons

A wireless button for a motor never speaks to the motor unit. It asks the receiver, with the same two messages: it sends an order with its own number, its own key and `motor_number`, and the receiver replies as a unit does. The receiver keeps the tickets for each button, so a recorded press is worthless and a start that somebody holds back dies after 5 seconds.

| The button sends | The receiver |
|---|---|
| Tell (0) | Says how the motor is. If its news is older than 1.2 seconds it also asks the motor unit, so that the next question gets a fresh answer |
| Stop (1) | Gives the motor unit a stop, always |
| Start (2) | Gives it a start, or refuses at once: if the motor unit has gone silent, while a stop is on its way, or if an [automatic rule](#automatic-rules) has reached its stop number. It never keeps a start for later |

"Taken" only means that the receiver took it. What came of it is in the state that each reply carries, so the button asks on until that proves its wish or says why not:

| State | Meaning |
|---|---|
| 1, 2, 4 | Running, remote control allowed, tripped, as in a unit's reply |
| 8 | Known: the motor unit's reports come, so the ones above count |
| 16 | Heard: the motor unit has spoken in the last 3 seconds, and after the last order |
| 32 | The motor did not do as it was told |
| 64 | An order is still on its way to the motor unit |

A motor is proved to run with 1, 8 and 16, and proved to be off with 8 and 16 but not 1, both without 64. Everything else means that nobody knows, and a button has to show that. A motor unit that cannot tell whether its motor runs leaves `running` out of its report, and one that reports `running` 0 together with `mains_on` 0 cannot tell either. Until a report says it again, the receiver takes its state as not known.

The reply to "tell" also says why the button's last order came to nothing: one of the numbers above, 7 if somebody else stopped the motor in the meantime, or:

| Why | Meaning |
|---|---|
| 15 | The receiver knows no motor unit with this `motor_number` |
| 16 | The motor unit has not been heard lately, so the start is refused |
| 17 | The motor unit did not answer, so nobody knows what it did |

The receiver believes a button only after a report from it, which says that it is one. A button sends its report like any sensor.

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
| 88 | `register_1` | Register 1 | number | 0.001 |
| 89 | `register_2` | Register 2 | number | 0.001 |
| 90 | `register_3` | Register 3 | number | 0.001 |
| 91 | `register_4` | Register 4 | number | 0.001 |
| 92 | `loop_current_ma` | Loop current | mA | 0.01 |
| 93 | `scaled_value` | Value | number | 0.01 |
| 94 | `rate_per_min` | Rate | per minute | 0.01 |
| 95 | `speed_rpm` | Speed | turns/min | 0.1 |
| 96 | `coldest_c` | Coldest | °C | 0.1 |
| 97 | `vibration_mms` | Vibration | mm/s | 0.01 |
| 98 | `bearing_vibration_g` | Bearing vibration | g | 0.001 |
| 99 | `learning` | Learning what is normal | yes or no |  |
| 100 | `pressure_difference_pa` | Pressure difference | Pa | 0.1 |
| 101 | `clogged` | Filter needs changing | yes or no, a yes is an alarm |  |
| 102 | `tilt_degrees` | Tilt | ° | 0.01 |
| 103 | `tilt_change_degrees` | Tilted since zero was set | ° | 0.01 |
| 104 | `depth_1_c` | Sensor 1, the lowest | °C | 0.1 |
| 105 | `depth_2_c` | Sensor 2 | °C | 0.1 |
| 106 | `depth_3_c` | Sensor 3 | °C | 0.1 |
| 107 | `depth_4_c` | Sensor 4 | °C | 0.1 |
| 108 | `depth_5_c` | Sensor 5 | °C | 0.1 |
| 109 | `gap_mm` | Gap | mm | 0.01 |
| 110 | `gap_change_mm` | Opened since zero was set | mm | 0.01 |
| 111 | `core_temperature_c` | Inside | °C | 0.1 |
| 112 | `surface_temperature_c` | Surface | °C | 0.1 |
| 113 | `temperature_difference_c` | Inside warmer by | °C | 0.1 |
| 114 | `rising_mmh` | Rising by | mm/h | 1 |
| 115 | `shock_g` | Strongest shock | g | 0.1 |
| 116 | `stored` | Readings still stored | number | 1 |
| 117 | `reading_age_min` | Measured | minutes ago | 1 |
| 118 | `moving` | Moving | yes or no |  |
| 119 | `checked_in` | Checked in | yes or no |  |
| 120 | `card` | Card number | number | 1 |
| 121 | `round_missed` | Round missed | yes or no, a yes is an alarm |  |
| 122 | `run_hours_h` | Hours run in total | hours | 0.1 |
| 123 | `service_due` | Service is due | yes or no, a yes is an alarm |  |
| 124 | `lamp_on` | Lamp is lit | yes or no |  |
| 125 | `lamp_fault` | Lamp fault | yes or no, a yes is an alarm |  |
| 126 | `pipe_potential_mv` | Pipe to soil | mV | 1 |
| 127 | `conductivity_us_cm` | Conductivity | uS/cm | 1 |
| 128 | `orp_mv` | ORP | mV | 1 |
| 129 | `turbidity_ntu` | Turbidity | NTU | 0.1 |
| 130 | `voc_index` | VOC index | number | 1 |
| 131 | `nox_index` | NOx index | number | 1 |
| 132 | `people_in` | Went in | people | 1 |
| 133 | `people_out` | Went out | people | 1 |
| 134 | `inside` | Inside now, roughly | people | 1 |
| 135 | `crowded` | Too many people | yes or no, a yes is an alarm |  |
| 136 | `dissolved_oxygen_mg_l` | Oxygen in the water | mg/litre | 0.01 |
| 137 | `oxygen_saturation_percent` | Oxygen saturation of the water | % | 0.1 |
| 138 | `activity_percent` | Activity | % | 0.1 |
| 139 | `still_min` | Still for | minutes | 1 |
| 140 | `ammonia_ppm` | Ammonia | ppm | 0.1 |
| 141 | `hydrogen_sulfide_ppm` | Hydrogen sulfide | ppm | 0.1 |
| 142 | `chlorine_ppm` | Chlorine | ppm | 0.01 |
| 143 | `air_oxygen_percent` | Oxygen in the air | % | 0.1 |
| 144 | `fuel_percent` | Fuel | % | 0.1 |
| 145 | `engine_temperature_c` | Engine coolant | °C | 0.1 |
| 146 | `fault_codes` | Fault codes | number | 1 |
| 147 | `engine_warning` | Engine warning light | yes or no, a yes is an alarm |  |
| 148 | `trip_km` | This trip | km | 0.1 |
| 149 | `tyre_1_kpa` | Tyre 1 | kPa | 1 |
| 150 | `tyre_2_kpa` | Tyre 2 | kPa | 1 |
| 151 | `tyre_3_kpa` | Tyre 3 | kPa | 1 |
| 152 | `tyre_4_kpa` | Tyre 4 | kPa | 1 |
| 153 | `tyre_5_kpa` | Tyre 5 | kPa | 1 |
| 154 | `tyre_6_kpa` | Tyre 6 | kPa | 1 |
| 155 | `tyre_low` | Tyre pressure is low | yes or no, a yes is an alarm |  |
| 156 | `tyre_temperature_1_c` | Tyre 1, warmth | °C | 1 |
| 157 | `tyre_temperature_2_c` | Tyre 2, warmth | °C | 1 |
| 158 | `tyre_temperature_3_c` | Tyre 3, warmth | °C | 1 |
| 159 | `tyre_temperature_4_c` | Tyre 4, warmth | °C | 1 |
| 160 | `tyre_temperature_5_c` | Tyre 5, warmth | °C | 1 |
| 161 | `tyre_temperature_6_c` | Tyre 6, warmth | °C | 1 |
| 162 | `phase_1_a` | Current, phase 1 | A | 0.1 |
| 163 | `phase_2_a` | Current, phase 2 | A | 0.1 |
| 164 | `phase_3_a` | Current, phase 3 | A | 0.1 |
| 165 | `tag_1_dbm` | Signal of tag 1 | dBm | 1 |
| 166 | `tag_2_dbm` | Signal of tag 2 | dBm | 1 |
| 167 | `tag_3_dbm` | Signal of tag 3 | dBm | 1 |
| 168 | `tag_4_dbm` | Signal of tag 4 | dBm | 1 |
| 169 | `tag_5_dbm` | Signal of tag 5 | dBm | 1 |
| 170 | `tag_6_dbm` | Signal of tag 6 | dBm | 1 |
| 171 | `lean_x_degrees` | Leans along X | ° | 0.01 |
| 172 | `lean_y_degrees` | Leans along Y | ° | 0.01 |
| 173 | `remote_allowed` | Remote control allowed | yes or no |  |
| 174 | `tripped` | Tripped | yes or no, a yes is an alarm |  |
| 175 | `not_obeyed` | Motor did not do as it was told | yes or no, a yes is an alarm |  |
| 176 | `refused` | Why the last start was refused | number | 1 |
| 177 | `starts_24h` | Starts in 24 hours | number | 1 |
| 178 | `supply_fault` | Fault in the supply | yes or no, a yes is an alarm |  |
| 179 | `speed_percent` | Speed | % | 0.1 |
| 180 | `direction` | Direction | number | 1 |
| 181 | `ask_motor` | Asks the motor to stop (1) or start (2) | number | 1 |
| 182 | `at_end` | End reached: 1 forward, -1 backward, 0 none | number | 1 |
| 183 | `jammed` | Motor is jammed | yes or no, a yes is an alarm |  |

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
| 54 | `register_1` | Register 1 to read, as FTSAAAAA (see README), 0 for none |  | 0 to 49965535 |
| 55 | `register_2` | Register 2 to read, as FTSAAAAA (see README), 0 for none |  | 0 to 49965535 |
| 56 | `register_3` | Register 3 to read, as FTSAAAAA (see README), 0 for none |  | 0 to 49965535 |
| 57 | `register_4` | Register 4 to read, as FTSAAAAA (see README), 0 for none |  | 0 to 49965535 |
| 58 | `modbus_address` | Modbus address |  | 1 to 247 |
| 59 | `modbus_baud` | Modbus speed | baud | 1200 to 115200 |
| 60 | `modbus_parity` | Modbus: 0 no parity, 1 even, 2 none with two stop bits |  | 0 to 2 |
| 61 | `value_at_4ma` | Value at 4 mA, in hundredths |  | -100000000 to 100000000 |
| 62 | `value_at_20ma` | Value at 20 mA, in hundredths |  | -100000000 to 100000000 |
| 63 | `low_value` | Warn below, in hundredths |  | -100000000 to 100000000 |
| 64 | `high_value` | Warn above, in hundredths |  | -100000000 to 100000000 |
| 65 | `warm_up_s` | Time the sender needs after power-up | s | 1 to 60 |
| 66 | `pulses_per_unit` | Pulses for one unit |  | 1 to 1000000 |
| 67 | `pulses_per_turn` | Pulses for one turn, 0 for no speed |  | 0 to 10000 |
| 68 | `debounce_ms` | Pause needed between two pulses | ms | 0 to 1000 |
| 69 | `probe_type` | Probe type (see README) |  | 1 to 20 |
| 70 | `probe_high_c` | Probe too hot above | °C | -270 to 1800 |
| 71 | `probe_low_c` | Probe too cold below | °C | -270 to 1800 |
| 72 | `high_vibration` | Vibration too high above, 0 for off | 1/100 mm/s | 0 to 10000 |
| 73 | `warn_percent` | Warn above this share of normal | % | 110 to 1000 |
| 74 | `learn` | Learn what is normal (1 starts it) |  | 0 to 1 |
| 75 | `zero_again` | Change this number to set zero again |  | 0 to 1000 |
| 76 | `clogged_pa` | Filter needs changing above, 0 for off | Pa | 0 to 500 |
| 77 | `low_pa` | Warn when the difference is below, 0 for off | Pa | 0 to 500 |
| 78 | `high_humidity_percent` | Too damp above | % | 10 to 100 |
| 79 | `high_tilt` | Warn when tilted by more than | 1/100 ° | 1 to 9000 |
| 80 | `high_gap_um` | Warn when the gap changes by more than | um | 10 to 100000 |
| 81 | `high_difference_c` | Warn when the inside is warmer by more than | °C | 1 to 60 |
| 82 | `high_water_mm` | Warn when the surface is nearer than | mm | 30 to 100000 |
| 83 | `high_rise_mmh` | Warn when rising faster than | mm/h | 10 to 100000 |
| 84 | `high_shock_g` | Shock too strong above | g | 1 to 400 |
| 85 | `round_min` | Warn when nobody checks in for | minutes | 10 to 10080 |
| 86 | `service_hours` | Service after running for | hours | 1 to 20000 |
| 87 | `clamp_amps` | Rating of the clamps | A | 5 to 5000 |
| 88 | `high_amps` | Current too high above | A | 1 to 5000 |
| 89 | `dark_lux` | Dark below | lux | 1 to 10000 |
| 90 | `lamp_ma` | A lit lamp draws at least | mA | 1 to 100000 |
| 91 | `protected_mv` | Pipe is protected below | mV | -5000 to 0 |
| 92 | `overprotected_mv` | Pipe is overprotected below | mV | -5000 to 0 |
| 93 | `most_inside` | Warn when more people are inside than |  | 1 to 10000 |
| 94 | `low_water_oxygen` | Oxygen in the water too low below | 1/10 mg/litre | 1 to 200 |
| 95 | `salinity_ppt` | Salt in the water | g/litre | 0 to 45 |
| 96 | `still_alarm_min` | Warn when still for | minutes | 10 to 10080 |
| 97 | `gas_type` | Gas cell: 1 ammonia, 2 hydrogen sulfide, 3 chlorine, 4 oxygen |  | 1 to 4 |
| 98 | `high_gas_ppb` | Gas alarm above | ppb | 10 to 1000000 |
| 99 | `low_air_oxygen` | Oxygen in the air too low below | 1/10 % | 100 to 209 |
| 100 | `high_air_oxygen` | Oxygen in the air too high above | 1/10 % | 209 to 300 |
| 101 | `tag_number_1` | Bluetooth number of tag or tyre cap 1, 0 for none |  | 0 to 16777215 |
| 102 | `tag_number_2` | Bluetooth number of tag or tyre cap 2, 0 for none |  | 0 to 16777215 |
| 103 | `tag_number_3` | Bluetooth number of tag or tyre cap 3, 0 for none |  | 0 to 16777215 |
| 104 | `tag_number_4` | Bluetooth number of tag or tyre cap 4, 0 for none |  | 0 to 16777215 |
| 105 | `tag_number_5` | Bluetooth number of tag or tyre cap 5, 0 for none |  | 0 to 16777215 |
| 106 | `tag_number_6` | Bluetooth number of tag or tyre cap 6, 0 for none |  | 0 to 16777215 |
| 107 | `calibrate_ph` | Calibrate: pH x 100 of the liquid the probe is in, 0 for none |  | 0 to 1400 |
| 108 | `calibrate_us_cm` | Calibrate: conductivity of the liquid the probe is in, 0 for none | uS/cm | 0 to 200000 |
| 109 | `calibrate_orp_mv` | Calibrate: ORP of the liquid the probe is in, 0 for none | mV | -1000 to 1000 |
| 110 | `calibrate` | Calibrate: true value x 100 where the probe is now, 0 for none |  | 0 to 1000000 |
| 111 | `cell_pa_per_ppm` | Gas cell's output, from its certificate | pA/ppm | 1 to 10000000 |
| 112 | `expansion` | Heat growth of the gauge | um/m for 1 °C | 0 to 50 |
| 113 | `rest_s` | Least rest between two starts | s | 0 to 7200 |
| 114 | `most_starts` | Most starts in 24 hours |  | 1 to 500 |
| 115 | `link_loss_min` | Stop after so long without the receiver, 0 to keep running | minutes | 0 to 1440 |
| 116 | `proof_s` | Time to prove a start or a stop | s | 1 to 120 |
| 117 | `speed_set` | Speed | 1/10 % | 0 to 1000 |
| 118 | `direction_set` | Direction: 1 forward, -1 backward, 0 none |  | -1 to 1 |
| 119 | `motor_ma` | Current on the motor's plate | mA | 0 to 2000000 |
| 120 | `motor_number` | Number of the motor unit it controls, 0 for none |  | 0 to 65535 |
| 121 | `reverse_pause_s` | Pause before turning the other way | s | 1 to 600 |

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
| 59 | Modbus |
| 60 | Loop |
| 61 | Pulse counter |
| 62 | Probe |
| 63 | Machine |
| 64 | Air pressure |
| 65 | Cabinet |
| 66 | Generator |
| 67 | Transformer |
| 68 | Streetlight |
| 69 | Pipe |
| 70 | Grain |
| 71 | Pond |
| 72 | Water quality |
| 73 | Turbidity |
| 74 | Cattle |
| 75 | Gas cell |
| 76 | Air quality |
| 77 | Tilt |
| 78 | Crack |
| 79 | Concrete |
| 80 | River |
| 81 | Shipment |
| 82 | Asset |
| 83 | Vehicle health |
| 84 | Tyres |
| 85 | People |
| 86 | Parking |
| 87 | Equipment |
| 88 | Tour point |
| 89 | Motor |
| 90 | Pump starter |
| 91 | Three-phase motor |
| 92 | Motor button |
| 93 | Star-delta |
| 94 | Reversing motor |
| 95 | DC motor |
| 96 | Drive |
| 97 | Heavy motor |

## Adding a code

Add a line to the tables in `sensor_link.h` and `payload_formatter.js`, run `tests/run.sh`, and copy `sensor_link.h` to the receiver and to the new sensor. Never change or reuse a code that is in use. Sensors that are already out there do not need an update.

## Over LoRaWAN

The network numbers and encrypts messages itself, so only the content is sent, on port 1: version (1), flags (1), battery (2), and then the readings as above.

A downlink is a command (1 byte: 0 none, 1 use LoRaWAN, 2 use the home receiver) followed by the settings to change. [`payload_formatter.js`](payload_formatter.js) does both for The Things Stack and ChirpStack 4.
