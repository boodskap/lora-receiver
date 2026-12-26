# LoRa Receiver

One receiver for all your battery sensors at home. It hears them by LoRa, shows their readings on its display and its own web page, and passes them on to [Boodskap](https://boodskap.io), an IoT platform.

It does not matter what a sensor measures. Each report says what is in it, so a new sensor product works with a receiver that is already on somebody's shelf.

<img src="docs/images/receiver.jpg" alt="The receiver, showing a tank at 72%" width="460">

![Top and bottom of the receiver's circuit board](docs/images/pcb.png)

![The circuit board with the Heltec board plugged on](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

## What it does

- **Up to 64 sensors.** Each one appears by itself when it first reports, with its own name, readings and settings. [Adding one](#adding-a-sensor) needs no change to a program.
- **Any kind of reading.** Level, temperature, humidity, weight, power, open or closed, leaks and [more](protocol/PROTOCOL.md#readings).
- **Works without the internet.** The display and the web page need only the receiver's own Wi-Fi.
- **Sends to Boodskap** if you want it to, with each sensor as its own Thing.
- **Changes sensors from a distance.** A sensor tells the receiver which settings it has. You change them on the web page, in plain words and usual units, and the sensor takes them with its next report. The page also says what to fill in first, and links to the sensor's guide.
- **Hands over to LoRaWAN.** A sensor that has LoRaWAN keys can be moved to a gateway from the web page.

![The receiver's web page with two tanks and a cold room, showing example readings](docs/images/web_page.png)

```mermaid
flowchart LR
  A[Tank sensor] -- LoRa --> R[LoRa Receiver]
  B[Your next sensor] -- LoRa --> R
  R --> D[Display and web page]
  R -- home Wi-Fi --> S[Boodskap]
```

## Sensors that work with it

There are 95. Each has its own repository with the print files, the program and the circuit board. All are prototypes that nobody has built yet.

### Water

| Sensor | What it tells you | Power |
|---|---|---|
| [Tank Sensor](https://github.com/boodskap/tank-sensor) | How full the water tank is | Solar |
| [Well Level Sensor](https://github.com/boodskap/well-sensor) | How high the water stands in a well or borewell | Solar |
| [Flow Sensor](https://github.com/boodskap/flow-sensor) | Water used in 24 hours, and water that never stops running | Solar |
| [Pump Monitor](https://github.com/boodskap/pump-monitor) | Pump running, running dry or left on | Solar |
| [Pressure Sensor](https://github.com/boodskap/pressure-sensor) | Water pressure in a pipe, and when it stays low | Solar |
| [Leak Sensor](https://github.com/boodskap/leak-sensor) | Water on the floor | USB rechargeable |
| [Flood Sensor](https://github.com/boodskap/flood-sensor) | Water that has risen to a height you choose | Solar |
| [Water Purifier Monitor](https://github.com/boodskap/purifier-monitor) | How much is dissolved in the purified water | USB rechargeable |
| [Water Can Scale](https://github.com/boodskap/water-can-scale) | When to order the next 20 litre can | USB rechargeable |
| [Hot Water Sensor](https://github.com/boodskap/hot-water-sensor) | Hot water ready, or the geyser left on | USB rechargeable |
| [Fish Tank Monitor](https://github.com/boodskap/fish-tank-monitor) | Water too warm, too cold or too low | USB rechargeable |

### Kitchen and home

| Sensor | What it tells you | Power |
|---|---|---|
| [LPG Scale](https://github.com/boodskap/lpg-scale) | Days of cooking gas left | USB rechargeable |
| [Fridge Monitor](https://github.com/boodskap/fridge-monitor) | Fridge or freezer too warm, or its door open | USB rechargeable |
| [Pantry Scale](https://github.com/boodskap/pantry-scale) | When to buy more rice, flour, dal or sugar | USB rechargeable |
| [Stove Reminder](https://github.com/boodskap/stove-reminder) | A stove that has been hot for a long time | USB rechargeable |
| [Washing Sensor](https://github.com/boodskap/washing-sensor) | When the washing machine has finished | USB rechargeable |
| [Bin Level Sensor](https://github.com/boodskap/bin-sensor) | How full the bin is | USB rechargeable |
| [Pet Bowl Scale](https://github.com/boodskap/pet-bowl) | When the pet's bowl needs filling | USB rechargeable |
| [Medicine Reminder](https://github.com/boodskap/medicine-reminder) | A medicine box that was not opened | USB rechargeable |

### Rooms and air

| Sensor | What it tells you | Power |
|---|---|---|
| [Room Climate Sensor](https://github.com/boodskap/climate-sensor) | Temperature, humidity, and damp that may bring mould | USB rechargeable |
| [Fresh Air Monitor](https://github.com/boodskap/co2-monitor) | Carbon dioxide in a room, and when to open a window | USB rechargeable |
| [AC Monitor](https://github.com/boodskap/ac-monitor) | When the air conditioner's cooling gets weak | USB rechargeable |
| [Noise Monitor](https://github.com/boodskap/noise-monitor) | How loud a room is. It never records sound | USB rechargeable |
| [Motion Sensor](https://github.com/boodskap/motion-sensor) | Somebody moving in a room, hall or staircase | USB rechargeable |
| [Room Presence Sensor](https://github.com/boodskap/presence-sensor) | Whether somebody is in a room, even sitting still | USB rechargeable |

### Doors, gates and outside

| Sensor | What it tells you | Power |
|---|---|---|
| [Door Sensor](https://github.com/boodskap/door-sensor) | Door or window open, or left open | USB rechargeable |
| [Gate Sensor](https://github.com/boodskap/gate-sensor) | Gate open, or left open | Solar |
| [Letterbox Sensor](https://github.com/boodskap/letterbox-sensor) | Post has arrived | USB rechargeable |
| [Vehicle Sensor](https://github.com/boodskap/vehicle-sensor) | A car coming in or leaving | Solar |
| [Snapshot Camera](https://github.com/boodskap/snapshot-camera) | That something moved. Its picture goes over your home Wi-Fi | Solar |
| [Locker Shake Sensor](https://github.com/boodskap/shake-sensor) | Somebody handling a locker, cupboard or cash box | USB rechargeable |
| [Pet Finder Collar](https://github.com/boodskap/pet-finder) | Where your dog is | USB rechargeable |

### Garden and weather

| Sensor | What it tells you | Power |
|---|---|---|
| [Soil Sensor](https://github.com/boodskap/soil-sensor) | When a plant needs water | Solar |
| [Plant Waterer](https://github.com/boodskap/plant-waterer) | Soil moisture, and the water it gave by itself | Solar |
| [Compost Monitor](https://github.com/boodskap/compost-monitor) | Heap too hot, or ready for turning | Solar |
| [Balcony Sensor](https://github.com/boodskap/balcony-sensor) | Temperature and humidity outdoors | Solar |
| [Rain Gauge](https://github.com/boodskap/rain-gauge) | Rain of the last 24 hours, and how hard it rains | Solar |
| [Wind Meter](https://github.com/boodskap/wind-meter) | Wind speed and gusts | Solar |
| [Sun Meter](https://github.com/boodskap/sun-meter) | UV index and brightness | Solar |
| [Dust Monitor](https://github.com/boodskap/dust-monitor) | Fine dust in the outside air | Solar |
| [Weather Station](https://github.com/boodskap/weather-station) | Wind, rain, temperature, humidity and air pressure | Solar |
| [Storm Notice](https://github.com/boodskap/storm-notice) | Lightning that may be near | USB rechargeable |

### Electricity

| Sensor | What it tells you | Power |
|---|---|---|
| [Power Monitor](https://github.com/boodskap/power-monitor) | Electricity used, and by what | USB rechargeable |
| [Solar Monitor](https://github.com/boodskap/solar-monitor) | What the rooftop solar panels make | USB rechargeable |
| [Inverter Battery Monitor](https://github.com/boodskap/inverter-monitor) | Inverter battery low, hot or not charging | USB rechargeable |
| [Power Cut Alarm](https://github.com/boodskap/power-cut-alarm) | When the electricity goes off and comes back | USB charger, battery backup |
| [Smart Plug](https://github.com/boodskap/smart-plug) | Switches a socket, and estimates its power | USB charger, battery backup |
| [Mains Switch](https://github.com/boodskap/mains-switch) | Switches a lamp or another small load | USB charger, battery backup |

### Industry and machines

| Sensor | What it tells you | Power |
|---|---|---|
| [Modbus Reader](https://github.com/boodskap/modbus-reader) | Up to four numbers from a meter, inverter or drive over RS485 | 10 to 36 V DC, battery backup |
| [4-20 mA Loop Reader](https://github.com/boodskap/loop-reader) | The value of any industrial sender, such as pressure or level | Solar |
| [Pulse and Speed Counter](https://github.com/boodskap/pulse-counter) | Pieces counted, speed, and whether a machine runs | USB rechargeable |
| [Probe Thermometer](https://github.com/boodskap/probe-thermometer) | Temperature in an oven, freezer or pipe | USB rechargeable |
| [Pipe Protection Probe](https://github.com/boodskap/pipe-protection) | Whether a buried steel pipe is protected from rust | Solar |
| [Air Monitor](https://github.com/boodskap/air-monitor) | Dust, CO2, smells, temperature and humidity in a room | USB charger, battery backup |
| [Grain Silo Probe](https://github.com/boodskap/grain-probe) | Temperature at five depths in stored grain | Solar |
| [Machine Health Sensor](https://github.com/boodskap/machine-health) | Vibration and bearing heat of a motor, pump or fan | USB rechargeable |
| [Generator Monitor](https://github.com/boodskap/generator-monitor) | Generator running, its hours, fuel and starter battery | Solar |
| [Transformer Monitor](https://github.com/boodskap/transformer-monitor) | Transformer too hot, or a phase carrying too much | Solar |
| [Cabinet Guard](https://github.com/boodskap/cabinet-guard) | Heat, damp, an open door or lost power in a cabinet | USB rechargeable |
| [Air Pressure Sensor](https://github.com/boodskap/air-pressure-sensor) | A clogged filter, or wrong pressure between rooms | USB rechargeable |
| [Gas Cell Monitor](https://github.com/boodskap/gas-cell-monitor) | Ammonia, hydrogen sulfide, chlorine or oxygen in the air. Uncertified | USB charger, battery backup |

### Buildings, streets and rivers

| Sensor | What it tells you | Power |
|---|---|---|
| [Concrete Temperature Sensor](https://github.com/boodskap/concrete-sensor) | Heat inside fresh concrete while it hardens | Solar |
| [Crack Gauge](https://github.com/boodskap/crack-gauge) | How far a crack in a wall opens | Solar |
| [Tilt Sensor](https://github.com/boodskap/tilt-sensor) | A rack, pole, mast or slope that slowly leans | Solar |
| [Streetlight Monitor](https://github.com/boodskap/streetlight-monitor) | A street lamp that is dark at night or lit by day | Solar |
| [Parking Sensor](https://github.com/boodskap/parking-sensor) | Whether a parking bay is taken or free | USB rechargeable |
| [River Level Sensor](https://github.com/boodskap/river-level) | The height of a river or canal, and how fast it rises | Solar |
| [Water Chemistry Sensor](https://github.com/boodskap/water-chemistry) | pH, conductivity, ORP and temperature of water | Solar |
| [Turbidity Sensor](https://github.com/boodskap/turbidity-sensor) | How cloudy the water is | Solar |
| [Pond Oxygen Sensor](https://github.com/boodskap/pond-oxygen) | Oxygen in the water of a fish or shrimp pond | Solar |

### Goods, tools and people on the move

| Sensor | What it tells you | Power |
|---|---|---|
| [Asset Tracker](https://github.com/boodskap/asset-tracker) | Where a trailer or tool store stands, and when it moves | Solar |
| [Equipment Finder](https://github.com/boodskap/equipment-finder) | Which room a tagged thing is in | USB charger, battery backup |
| [Shipment Logger](https://github.com/boodskap/shipment-logger) | Temperature and hard shocks on the way | USB rechargeable |
| [Guard Tour Check-in Point](https://github.com/boodskap/tour-point) | That a guard was here, or that nobody came | USB rechargeable |
| [People Counter](https://github.com/boodskap/people-counter) | People going in and out through a door, without a camera | USB charger, battery backup |
| [Cattle Activity Collar](https://github.com/boodskap/cattle-collar) | How active a cow is, and when it is still for too long | USB rechargeable |
| [Tyre Pressure Reader](https://github.com/boodskap/tyre-reader) | Tyres losing air, in a vehicle's cab | Vehicle's USB socket |
| [Vehicle Health Reader](https://github.com/boodskap/vehicle-health) | Fuel, engine temperature and fault codes of a car | Vehicle's USB socket |

### Motor units

The receiver can also [give these orders](#starting-and-stopping-motors). The units only work bought, rated relays and starters, never the motor's own power, and a licensed electrician has to wire them. A stop by radio is not an emergency stop.

| Product | What it does | For |
|---|---|---|
| [Motor Starter Add-on](https://github.com/boodskap/motor-starter-addon) | Starts and stops a motor through the push-button starter it already has | Any motor with a contactor starter |
| [Single-phase Pump Starter](https://github.com/boodskap/pump-starter-single-phase) | Starts and stops a water pump, and looks for dry running | 230 V pumps up to about 3 HP |
| [Three-Phase Motor Starter](https://github.com/boodskap/motor-starter-three-phase) | Starts and stops a motor, and watches all three phases | Three-phase motors of about 1 to 7.5 HP |
| [Reversing Motor Starter](https://github.com/boodskap/reversing-starter) | Runs a motor both ways and stops it at both ends | Sluice gates with a screw, greenhouse vents, fans |
| [DC Motor Switch](https://github.com/boodskap/dc-motor-switch) | Starts and stops a DC motor, and looks for a lost load | 12, 24 or 48 V pumps, fans and blowers |
| [Heavy Motor Link](https://github.com/boodskap/heavy-motor-link) | Asks a plant's own control to start or stop a motor. The plant decides | Heavy motors with their own control centre or PLC |
| [Motor Button](https://github.com/boodskap/motor-button) | A battery remote with START and STOP. Its lights show what the motor really does | Any motor that has one of these units |

### Safety and health

These are uncertified proofs of concept. They do not replace a certified alarm or a medical device, so do not rely on them to protect anybody.

| Sensor | What it tells you | Power |
|---|---|---|
| [Smoke Monitor](https://github.com/boodskap/smoke-monitor) | Smoke at the ceiling | USB rechargeable |
| [Gas Leak Monitor](https://github.com/boodskap/gas-leak-monitor) | Cooking gas (LPG) in the air | USB charger, battery backup |
| [Carbon Monoxide Monitor](https://github.com/boodskap/co-monitor) | Carbon monoxide in the air | USB rechargeable |
| [Fall Monitor](https://github.com/boodskap/fall-monitor) | A person who may have fallen | USB charger, battery backup |
| [Sleep Monitor](https://github.com/boodskap/sleep-monitor) | Somebody in bed, and a rough breathing rate and pulse | USB charger, battery backup |
| [Pulse and Oxygen Spot Check](https://github.com/boodskap/pulse-monitor) | Pulse and a rough blood oxygen number, when you press its button | USB rechargeable |
| [Call Button](https://github.com/boodskap/call-button) | Somebody is calling | USB rechargeable |

### Tools that go with them

| Product | What it does | Power |
|---|---|---|
| [Wall Display](https://github.com/boodskap/wall-display) | Shows all readings on a screen, over your home Wi-Fi | USB rechargeable |
| [Remote Buzzer](https://github.com/boodskap/remote-buzzer) | Sounds in another room when a sensor has news | USB charger, battery backup |
| [LoRa Range Tester](https://github.com/boodskap/range-tester) | Whether a sensor would be heard at a place | USB rechargeable |

### A gateway for LoRaWAN

The [Solar LoRaWAN Gateway](https://github.com/boodskap/lorawan-gateway) is for places without this receiver, such as a farm or a whole street. It runs on sunlight and passes the readings of sensors that are set to LoRaWAN over 4G or Wi-Fi to The Things Network or your own ChirpStack server. The sensors need LoRaWAN keys for that. Like the sensors, it is a prototype that nobody has built yet.

### Extra power for the solar products

The [Wind Charger](https://github.com/boodskap/wind-charger) is a small windmill that plugs into a sensor's solar socket. It is meant for open, windy places with little sun, and does not report anything itself. Between houses it usually gives too little.

To make your own, see [Making a new sensor](#making-a-new-sensor).

## How it fits together

![Cutaway of the receiver on a shelf, with its board, antenna and USB-C power](docs/images/cutaway.png)

![Exploded view of the receiver with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the four small screws are not shown.

## Parts and cost

About **₹3,100** before delivery, at Indian shop prices with GST seen in December 2026.

| Part | About ₹ |
|---|---|
| Heltec WiFi LoRa 32 V3, 863–928 MHz ([Robocraze](https://robocraze.com/products/heltec-wifi-lora-32-v3-sx1262-esp32-s3-development-board)) | 2,955 |
| 868 MHz antenna, SMA male ([Makestore](https://www.makestore.in/product/865-868-mhz-1-8dbi-gain-rubber-duck-antenna/)) | 65 |
| U.FL to SMA female cable, 10 cm ([Robocraze](https://robocraze.com/products/mini-pci-u-fl-to-sma-female-pigtail-cable-10cm-ipx-to-sma-extension)) | 49 |

You also need a USB-C charger, four small screws, and the printed case: [`receiver_case.stl`](hardware/stl/receiver_case.stl), which needs a small area of supports, and [`receiver_bezel.stl`](hardware/stl/receiver_bezel.stl).

## Wiring

There is no soldering, only the antenna cable and USB-C power.

![Receiver wiring diagram](docs/images/receiver_wiring.png)

## Circuit board

The receiver works without this board. It adds three things: a large button, a buzzer and a red light for warnings.

The pictures of the board are [at the top of this page](#lora-receiver).

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try the shapes on paper first.** Print the paper templates on A4 at 100 % ("Actual size"): [LoRa Receiver board](hardware/pcb/fabrication/receiver_paper_template.pdf), [Pack charger](hardware/battery-pack-pcb/fabrication/battery_pack_charger_paper_template.pdf), [Radio board](hardware/radio-board-pcb/fabrication/radio_board_paper_template.pdf). Check the rulers, stick each page on card, cut it out and lay it where the board goes. They show the outline, the screw holes and the height, not the circuit.

The same Heltec board plugs onto it, and USB-C still powers everything. The program is the same too: it uses the buzzer and light if they are there. When a sensor reports trouble or passes a limit that you set, the light comes on and the buzzer gives three short beeps every 10 seconds, and after 5 minutes every minute. Any press of the button stops the beeps until another sensor is in trouble.

The light also comes on when a sensor has gone silent for three of its reporting times, or when the receiver's own radio has a fault. A silent gas, smoke, CO, fall, leak or flood sensor or call button beeps too. After a restart, the receiver gives each sensor at least three hours to be heard. Sensors that you moved to a LoRaWAN gateway don't count, nor do the range tester and the pulse monitor, which only speak when you use them. If you put a sensor away, choose **Forget this sensor** on the web page.

| File in [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| [`fabrication/receiver_gerbers.zip`](hardware/pcb/fabrication/receiver_gerbers.zip) | The board maker: 2 layers, 1.6 mm, lead-free finish |
| [`receiver_parts_list.csv`](hardware/pcb/fabrication/receiver_parts_list.csv), [`receiver_placement.csv`](hardware/pcb/fabrication/receiver_placement.csv) | Buying and placing the parts |
| [`receiver_schematic.pdf`](hardware/pcb/fabrication/receiver_schematic.pdf), [`receiver_assembly_drawing.pdf`](hardware/pcb/fabrication/receiver_assembly_drawing.pdf) | Building and reviewing |
| `receiver.kicad_pro` | Changing the board in KiCad 9 |

It needs a deeper case:

![Exploded view of the receiver with the circuit board](docs/images/exploded_with_board.png)

Print [`receiver_board_case.stl`](hardware/stl/receiver_board_case.stl), which needs a small area of supports, [`receiver_board_bezel.stl`](hardware/stl/receiver_board_bezel.stl) and [`receiver_button.stl`](hardware/stl/receiver_button.stl). You also need two 1x18 sockets (2.54 mm, 8.5 mm high), three M2.5 x 5 mm screws for the board and four M2.5 x 10 mm screws for the frame.

1. Solder the small parts, then the push button, the buzzer (plus to **+**) and the two sockets. The light stands on a 13 mm spacer, with its long leg at **+**. Cut the pins on the back to 2 mm or less.
2. Solder the pin rows that come with the Heltec board to it, pins down and display up.
3. Check with a meter that 3V3 and GND are not joined.
4. Screw the board into the case. Fit the antenna and its cable, then plug the Heltec board on with its **USB-C socket at the end marked USB**. The wrong way round puts the supply on the wrong pins.
5. Put the button cap in from behind the frame and close it. If the cap presses all the time, file its thin end a little shorter.

If the picture on the display stands on its head in your case, set `DISPLAY_TURNED` in [`config.h`](firmware/receiver/config.h) to `true`.

The spacing of the two pin rows is from Heltec's drawing of the V4 board, which Heltec calls pin compatible. Measure your V3 board before you order: the rows should be 22.86 mm apart. To make this a product, the next step is one board with its own certified radio module in place of the Heltec board.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. In Boards Manager, install **esp32 by Espressif**. In Library Manager, install **RadioLib 8.0.0**, **U8g2** and **Boodskap**.
3. Open `firmware/receiver`, choose **Heltec WiFi LoRa 32(V3)**, and upload. Load it from that folder: its `partitions.csv` makes the room for 64 sensors.

## Setting it up

1. Join the Wi-Fi network **SensorReceiver** with the password on the receiver's display, and open `http://192.168.4.1`.
2. [Add your sensors](#adding-a-sensor).
3. To see the page from your home network, fill in your home Wi-Fi at the bottom. Changing a setting from there asks for the user name `receiver` and the password on the display. Anybody on your home network can see the readings.

The button on the receiver steps through the sensors and the Wi-Fi details. Left alone, the display goes round the sensors by itself. Other software can read everything as JSON from `/api/sensors`.

### Adding a sensor

1. **Switch it on.** It appears on the page by itself, with the right readings and settings.
2. **Give it the key of your home.** The receiver makes this key at its first start. On the receiver's own Wi-Fi, open **Add a sensor** on its page and press **Show the line**. Connect the sensor by USB, open the Arduino IDE's Serial Monitor, with line ending "New Line", and send that line. Then close the Serial Monitor. Keep a copy of the line in a safe place: a new receiver needs it if this one ever breaks.
3. **Open its settings** on the page, give it a name, and fill in what the first line there asks for. You can also set limits for a warning.

Every sensor starts with the key that is published in this repository, so that you can try it at once. Anybody could pose as your sensor with it, and the page reminds you until each one has your home's key. From then on the receiver believes that sensor only with the home key. When all of them have it, tick **Take new sensors only with the home key**.

The line works with sensors that were loaded since 26 December 2026. If an older one answers "Not understood", load its newest program first. If you load many at once, you can instead put a key of your own into `LINK_KEY` in the `config.h` of the receiver and of every sensor.

Motor units and motor buttons make a key of their own, and are [added in another way](#starting-and-stopping-motors).

**More than 64 sensors,** or a place that one receiver can't hear: use a second receiver. Each has its own home key and shows only the sensors that have it, so tick **Take new sensors only with the home key** on both.

### Replacing a sensor

If you replace a sensor or wipe its memory, press **Forget this sensor**. The receiver refuses messages that are older than ones it has seen, so that nobody can record and replay them.

## Sending to Boodskap

The receiver uses the [Boodskap library for Arduino](https://github.com/boodskap/boodskap-arduino) and needs your home Wi-Fi.

1. In Boodskap, make one Thing for each sensor and open **Show the code** on its page.
2. On the receiver's page, tick **Send readings to Boodskap** and paste the **Space address**. It begins with `https://` and is the same for all sensors.
3. In each sensor's settings, paste that Thing's **token**.

The card then says whether the last report was accepted. Every reading becomes a Signal, with its unit in its name, such as `level_percent` or `temperature_c`. The receiver adds `signal_dbm`, and for a sensor with a battery `battery_mv`, `charging` and `battery_low`.

If the internet is away, the last 8 reports of each sensor wait and are sent when it is back. With many sensors the memory may not be enough for that, and then only the newest one of each waits. They then carry the time they arrive, not the time they were measured. Tokens are never shown again after you save them, and they are cleared if you change the Space address.

## Making a new sensor

[`examples/new_sensor`](examples/new_sensor) is a complete battery sensor for a Seeed XIAO nRF52840 with a Wio-SX1262 radio. It reports the temperature of its own chip, so you can try it without any other part. To make a product of it, change three things:

```cpp
// config.h: what it is, and the settings it has
{sensorlink::kPeriodS, 600},
{sensorlink::kOffset, 0},

// new_sensor.ino: set up the pins
void prepareSensor() { pinMode(D6, INPUT_PULLUP); }

// and measure
void measure(sensorlink::Report& report, float chipC) {
  report.values.add(sensorlink::kOpen, digitalRead(D6) == HIGH);
}
```

D6, D7 and D0 are left for your sensor, and D0 is the only one that can measure a voltage. The radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. To use D0, cut the XIAO's D0 pin so that it does not enter the radio board, and solder your wire to the XIAO. Otherwise voltages on it read wrong, and holding it low costs about 8 mAh a day. An internal pull-up costs nearly as much for as long as a contact is closed, so give a contact that stays closed a pull-up of 1 MΩ or more instead.

A product that must tell something at once, such as a leak, can add `reportNow()`, which is asked every two seconds while the sensor sleeps.

If the program ever hangs, a watchdog starts the sensor again after 15 minutes. Call `stillRunning()` in any loop of your own that can go on for longer. Put your own header files after `sensor_node.h` if they use `millis()`: from there on it wraps evenly, which the board's own does not.

You get the rest from [`sensor_node.h`](examples/new_sensor/sensor_node.h): deep sleep, battery protection, transmit power, settings by radio and over USB, and LoRaWAN with [one payload formatter](protocol/payload_formatter.js) for all products.

A sensor on another board only has to speak the same [radio protocol](protocol/PROTOCOL.md). It is one header file without any dependencies.

## Starting and stopping motors

The receiver can also give orders to units that switch something, such as our [motor units](#motor-units). On its page, such a unit has a Start and a Stop button, and tells why it refused a start.

1. Connect the unit by USB and type `key` in the Serial Monitor. It shows its number and its own key.
2. Join the receiver's Wi-Fi, open its page and enter both under **Add a motor unit or button**.
3. After its next report, press **Start** twice, or **Stop** once.

A stop from here only reaches a motor that runs by way of its unit. If its selector is on Local, the page says that the motor runs on, and it has to be stopped there.

An order is sent at once, repeated until the unit replies, and given up after 12 seconds for a start or 60 for a stop. Recorded or late starts are refused. [How it works](protocol/PROTOCOL.md#orders-to-motor-units).

A battery-powered [wireless button](https://github.com/boodskap/motor-button) can ask for a start or a stop as well. It is added in the same way, and its setting **Motor number** says which unit it is for. The receiver passes its wish on, asks the motor unit what came of it and tells the button, which then shows whether the motor really runs. A button only counts after the receiver has had a report from it. [How it works](protocol/PROTOCOL.md#buttons).

### From Boodskap, from anywhere

1. Set up Boodskap as above, with the motor's Thing token.
2. In the motor's settings, set **Orders from Boodskap** to **Only a stop** or **Start and stop**. It is off at first.
3. On a Board, add buttons named `start` and `stop` for that Thing, or a switch named `motor`.

Anybody who can use that Board can then start the motor without seeing it, so be careful whom you invite. A start that may be older than 10 seconds is refused, so that nothing starts late after the internet was away. Then press again. The Thing's `last_order_result` says what became of the order. One receiver takes orders from Boodskap for up to four motors. We have not tried this with a real Space yet.

### By a sensor, such as a pump by the level in a tank

Open **Automatic** in the motor's card, choose the sensor and its reading, and give a start and a stop number: 30 and 90 % to fill a tank, the other way round to empty a pit.

- **The motor can then start at any time.** Put a sign at it that says so, and switch off its isolator before anybody works on it.
- Let the sensor report every 10 minutes or more often, and stop well before the tank is full. The receiver learns of a new level only with each report, and the tank needs an overflow pipe all the same.
- If the sensor falls silent, the motor stops. After somebody presses Stop, the rule waits until a person starts it again.
- The sensor needs the [key of your home](#adding-a-sensor) first.

[All the rules in detail](protocol/PROTOCOL.md#automatic-rules)

### Safety

**A stop from here is not an emergency stop.** Radio can fail. Every motor needs its own isolator, protection and emergency stop, fitted by a qualified electrician, which work without this. Don't use it for lifts, hoists, or machines that people reach into.

[`examples/new_motor_unit`](examples/new_motor_unit) is the starting point for such a unit. It only switches a light, so you can try orders on the table. None of this has run on real boards yet.

## Limits and cautions

- **Not a LoRaWAN gateway.** Sensors send to this receiver in their own simple format. For LoRaWAN you need a gateway, such as our [solar one](https://github.com/boodskap/lorawan-gateway), and a network server.
- **Not an alarm.** Reports can get lost, and a warning only shows on the display and the web page, and beeps if you built the circuit board. Do not rely on it where people could get hurt.
- **Not secret.** Reports are signed, so they cannot be forged without your key, but anybody in range can read them. LoRaWAN encrypts them.
- **One at a time.** Two sensors that send at the same moment disturb each other. They try again after a random wait, and few sensors with long pauses work best. Range and the number of sensors have not been tested. 64 is what fits in the memory by our count, and `freeMemory` in `/api/sensors` shows what is left on a real board.
- **Radio rules.** It uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules. Selling it would need equipment type approval.

## Packaging

![The open box from above, with the LoRa receiver and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 145 x 140 x 100 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide. It is a design: nothing has been cut or drop-tested yet.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/receiver`](firmware/receiver) | The receiver's program, for the Heltec V3 |
| [`protocol`](protocol) | What sensors and the receiver say to each other, and the LoRaWAN payload formatter |
| [`examples/new_sensor`](examples/new_sensor) | Starting point for a new sensor |
| [`examples/new_motor_unit`](examples/new_motor_unit) | Starting point for a unit that obeys orders, such as a motor unit |
| [`hardware/stl`](hardware/stl) | The printed case, and the deeper one for the circuit board (`receiver_board_*` and `receiver_button`) |
| [`hardware/pcb`](hardware/pcb) | The optional circuit board: KiCad project, files for the board maker, parts list |
| [`hardware/battery-pack-pcb`](hardware/battery-pack-pcb) | A charger board with a temperature sensor for the battery pack of the indoor sensors. Not made or tested |
| [`hardware/radio-board-pcb`](hardware/radio-board-pcb) | Our own radio board, one board in the place of the XIAO and the Wio-SX1262, for a company that wants to go beyond the prototype, and [what a test lab needs to certify it](hardware/radio-board-pcb/CERTIFICATION.md). Not made, tested or certified |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide, and [common notes](packaging/COMMON.md) for all products |

## License

[MIT](LICENSE). The programs use these libraries, which have their own licenses: [RadioLib](https://github.com/jgromes/RadioLib) (MIT), [U8g2](https://github.com/olikraus/u8g2) (BSD 2-clause) and [Boodskap for Arduino](https://github.com/boodskap/boodskap-arduino) (Apache-2.0). The board's STEP file contains 3D models of standard parts from KiCad's library, which is CC BY-SA 4.0 with an exception for use in designs.
