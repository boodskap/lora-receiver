# Common packaging notes

These notes go with the packaging designs of all 61 products: 60 in the sensor family, and the solar LoRaWAN gateway. Each product's `packaging` folder has its own cutting files and packing guide.

> **All of it is design work. No box has been made, packed, dropped or shipped.** The rules below were read on 25 and 26 December 2026, partly from summaries. They are a starting point and not legal advice.

## How the packages are made

- **Box:** a regular slotted box (FEFCO 0201), closed with tape. Every box maker can make it without a special tool. Most are 3-ply. Boxes for more than 1.5 kg, or with a side of 390 mm or more, are 5-ply.
- **Insert:** thermocol (EPS, expanded polystyrene) of 15 kg/m³, the common light grade. Flat sheets are cut straight through and stacked, so no mould is needed.
- **Fit:** pockets have 0.5 mm of play. Every hard part sits at least 25 mm from the cardboard, and soft bags 15 mm. The gateway is heavier and has 35 mm. Holes in the top and bottom sheets leave only part of the product resting on foam.
- **Shared sizes:** the 61 products use 28 box sizes. Shared boxes are cheaper to order, and only the insert changes. [The list is below](#box-sizes).

For one or a few packages, print the paper patterns at full size, stick them on the sheet and cut with a hot wire or a long, sharp knife. For more, give the DXF files to a foam cutter. For thousands, ask a moulder for a one-piece insert in the same shape.

Hot-wire cutting gives off harmful fumes. Work outdoors or with an extractor.

## How well it protects

Foam that is too stiff passes the whole shock on to a light product. That is why the pockets have notches, and why the product rests only on part of the foam.

The calculation takes a fall from 76 cm onto each flat side. The foam is taken to crush at an average of 100 kPa. That is a round figure of ours, so real foam will differ. The shock in g is that pressure times the area that carries, divided by the weight of the main unit. We aimed for about 80 g, and for about 55 g for the gateway with its heavy battery. Many sides come out between 70 and 100 g. A few come out much higher, and each guide names them.

The calculation leaves out falls on corners and edges, the box itself, vibration, stacking, heat, damp, and foam that has been hit before.

**Test before you sell.** ISTA 1A is a common test for parcels: vibration first, then drops on a corner, edges and all sides. The drop height depends on the weight. Pack five units, test them, open them, and check that each still works, still seals and has not cracked. If the foam shows deep marks, use a denser grade. If there are no marks at all and the product suffered, cut more foam away.

## Sending the battery

Every sensor has one small rechargeable lithium cell of 6.7 Wh or less, built in. The receiver and the plug-in windmill have none. The [solar gateway](https://github.com/boodskap/lorawan-gateway/tree/main/packaging#sending-the-battery) has a much larger one, 76.8 Wh, and its guide says what is different.

- For shipping this is **UN 3481, lithium ion batteries contained in equipment**. By air, packing instruction 967 of the IATA rules applies. Its Section II covers cells of up to 20 Wh.
- **Mark:** as we understand it, a package with no more than four cells needs no battery mark if there are no more than two such packages in the consignment. In all other cases it does. The box has a space for it. Many couriers want the mark in every case.
- **Charge:** for batteries in equipment, about 30 % is recommended for air transport.
- **Off:** the product must not switch itself on, and the battery must be safe from short circuits and damage. That is why each guide disconnects the battery.
- **Test report:** carriers can ask for the UN 38.3 test summary. Get it from the seller of the cell before you buy a batch.
- **A loose or spare battery pack** falls under other, stricter rules. Do not add one to these boxes.
- Never send a swollen, dented or repaired cell.

The rules change every year, and couriers and postal services have their own limits. Ask the carrier first. Start with the current [IATA lithium battery guidance](https://www.iata.org/en/programs/cargo/dgr/lithium-batteries/).

## Materials that do not get along

- **Soft PVC cable and thermocol.** The softener in the PVC moves into the foam. The cable goes hard, and the foam melts to it. Keep them apart with polypropylene or paper. [WorkSafe Queensland](https://www.worksafe.qld.gov.au/news-and-events/newsletters/esafe-newsletters/esafe-editions/esafe-electrical/2021-bulletins/august-2021/tpspvc-cables-in-contact-with-polystyrene-products), [Prysmian](https://australia.prysmian.com/insight/pvc-cables-recommended-installation-practices)
- **Air, gas and humidity sensors and fumes.** Sensirion warns against polyethylene antistatic bags for its humidity sensors and advises metallised shielding bags. We use the same for the gas, smoke, carbon monoxide and CO2 sensors. [Sensirion's instructions](https://storage.googleapis.com/com-sensirion-headless-stage/documents/6D95AA80/6840311F/HT_Handling_Instructions_SHTxx.pdf)
- **Thermocol and solvent glue or spray paint.** They dissolve it. Use glue made for EPS, or water-based glue.
- **Thermocol and static.** It charges up easily. A bare circuit board goes into an antistatic bag first.

## Rules for thermocol in India

Thermocol is restricted in many places, and the rules differ from state to state.

- **Maharashtra** bans many thermocol items, and its notification speaks of packaging for wrapping products too. Read the current text with its changes before you use this insert there. [Maharashtra Pollution Control Board](https://mpcb.gov.in/node/4252)
- **In all of India,** firms that put plastic packaging on the market may have to register and take back waste (extended producer responsibility, EPR). Ask the Central Pollution Control Board or a consultant.
- **Not decided here:** we have not confirmed that this insert is allowed in any state.

If thermocol is not allowed or not wanted, ask a packaging firm for **moulded paper pulp**, **corrugated cardboard inserts** or **paper honeycomb**. The box size and the outline of each pocket stay useful. The thickness does not carry over, because these materials cushion differently, so test again.

The box and the insert carry recycling codes (PAP 20 and PS 6). Tell customers to keep the two apart.

## What goes on the box

The paper patterns show what is printed on each side: the name, a QR code to the product's page, marks for this side up, fragile and keep dry, a space for the battery mark, and a panel for the maker.

The maker's panel has room for the address, country of origin, month and year, quantity, price and customer care. India's rules for packaged goods ask for details like these. Check the current list before you print. Radio approval and product safety marks, where they are needed, must be earned first.

## Box sizes

Inside sizes in millimetres. The outside is about 6 mm longer and wider for 3-ply, and 13 mm for 5-ply.

| Inside | Cardboard | Products |
|---|---|---|
| 160 x 135 x 75 | 3-ply | [Room climate sensor](https://github.com/boodskap/climate-sensor/tree/main/packaging), [Fresh air monitor](https://github.com/boodskap/co2-monitor/tree/main/packaging), [Motion sensor](https://github.com/boodskap/motion-sensor/tree/main/packaging), [Noise monitor](https://github.com/boodskap/noise-monitor/tree/main/packaging), [Room presence sensor](https://github.com/boodskap/presence-sensor/tree/main/packaging), [LoRa range tester](https://github.com/boodskap/range-tester/tree/main/packaging), [Storm notice](https://github.com/boodskap/storm-notice/tree/main/packaging) |
| 125 x 100 x 135 | 3-ply | [Tank sensor](https://github.com/boodskap/tank-sensor/tree/main/packaging) |
| 200 x 135 x 75 | 3-ply | [Carbon monoxide monitor](https://github.com/boodskap/co-monitor/tree/main/packaging), [Door sensor](https://github.com/boodskap/door-sensor/tree/main/packaging), [Gas leak monitor](https://github.com/boodskap/gas-leak-monitor/tree/main/packaging), [Power cut alarm](https://github.com/boodskap/power-cut-alarm/tree/main/packaging), [Remote buzzer](https://github.com/boodskap/remote-buzzer/tree/main/packaging), [Smoke monitor](https://github.com/boodskap/smoke-monitor/tree/main/packaging) |
| 145 x 140 x 100 | 3-ply | [LoRa receiver](https://github.com/boodskap/lora-receiver/tree/main/packaging), [Pulse monitor](https://github.com/boodskap/pulse-monitor/tree/main/packaging) |
| 175 x 150 x 85 | 3-ply | [Call button](https://github.com/boodskap/call-button/tree/main/packaging), [Leak sensor](https://github.com/boodskap/leak-sensor/tree/main/packaging), [Pet finder collar](https://github.com/boodskap/pet-finder/tree/main/packaging), [Washing machine sensor](https://github.com/boodskap/washing-sensor/tree/main/packaging) |
| 225 x 145 x 85 | 3-ply | [Fall monitor](https://github.com/boodskap/fall-monitor/tree/main/packaging), [Locker sensor](https://github.com/boodskap/shake-sensor/tree/main/packaging) |
| 225 x 125 x 100 | 3-ply | [Soil moisture sensor](https://github.com/boodskap/soil-sensor/tree/main/packaging) |
| 280 x 135 x 95 | 3-ply | [Medicine box](https://github.com/boodskap/medicine-reminder/tree/main/packaging) |
| 235 x 170 x 90 | 3-ply | [Bin sensor](https://github.com/boodskap/bin-sensor/tree/main/packaging), [Water purifier monitor](https://github.com/boodskap/purifier-monitor/tree/main/packaging), [Stove reminder](https://github.com/boodskap/stove-reminder/tree/main/packaging), [Wall display](https://github.com/boodskap/wall-display/tree/main/packaging) |
| 230 x 220 x 75 | 3-ply | [AC monitor](https://github.com/boodskap/ac-monitor/tree/main/packaging), [Fridge monitor](https://github.com/boodskap/fridge-monitor/tree/main/packaging), [Hot water sensor](https://github.com/boodskap/hot-water-sensor/tree/main/packaging), [Letterbox sensor](https://github.com/boodskap/letterbox-sensor/tree/main/packaging), [Rooftop solar monitor](https://github.com/boodskap/solar-monitor/tree/main/packaging) |
| 260 x 235 x 75 | 3-ply | [Mains switch](https://github.com/boodskap/mains-switch/tree/main/packaging), [Smart plug controller](https://github.com/boodskap/smart-plug/tree/main/packaging) |
| 195 x 195 x 125 | 3-ply | [Water flow sensor](https://github.com/boodskap/flow-sensor/tree/main/packaging) |
| 220 x 130 x 175 | 3-ply | [Dust monitor](https://github.com/boodskap/dust-monitor/tree/main/packaging), [Water pump monitor](https://github.com/boodskap/pump-monitor/tree/main/packaging) |
| 195 x 165 x 160 | 3-ply | [Snapshot camera](https://github.com/boodskap/snapshot-camera/tree/main/packaging), [Sun meter](https://github.com/boodskap/sun-meter/tree/main/packaging) |
| 315 x 225 x 75 | 3-ply | [Home power monitor](https://github.com/boodskap/power-monitor/tree/main/packaging) |
| 250 x 225 x 100 | 3-ply | [Fish tank monitor](https://github.com/boodskap/fish-tank-monitor/tree/main/packaging), [Plant waterer](https://github.com/boodskap/plant-waterer/tree/main/packaging) |
| 270 x 270 x 90 | 3-ply | [Inverter and battery monitor](https://github.com/boodskap/inverter-monitor/tree/main/packaging), [Pet bowl scale](https://github.com/boodskap/pet-bowl/tree/main/packaging) |
| 215 x 190 x 165 | 3-ply | [Balcony climate sensor](https://github.com/boodskap/balcony-sensor/tree/main/packaging) |
| 240 x 225 x 135 | 3-ply | [Water pressure sensor](https://github.com/boodskap/pressure-sensor/tree/main/packaging), [Sleep monitor](https://github.com/boodskap/sleep-monitor/tree/main/packaging) |
| 645 x 135 x 130 | 5-ply | [Compost monitor](https://github.com/boodskap/compost-monitor/tree/main/packaging) |
| 360 x 305 x 115 | 3-ply | [Pantry scale](https://github.com/boodskap/pantry-scale/tree/main/packaging), [Wind meter](https://github.com/boodskap/wind-meter/tree/main/packaging) |
| 320 x 300 x 140 | 3-ply | [Flood sensor](https://github.com/boodskap/flood-sensor/tree/main/packaging), [Gate sensor](https://github.com/boodskap/gate-sensor/tree/main/packaging), [Vehicle sensor](https://github.com/boodskap/vehicle-sensor/tree/main/packaging) |
| 405 x 400 x 90 | 5-ply | [LPG cylinder scale](https://github.com/boodskap/lpg-scale/tree/main/packaging), [Water can scale](https://github.com/boodskap/water-can-scale/tree/main/packaging) |
| 280 x 250 x 210 | 3-ply | [Rain gauge](https://github.com/boodskap/rain-gauge/tree/main/packaging) |
| 190 x 190 x 435 | 3-ply | [Plug-in windmill](https://github.com/boodskap/wind-charger/tree/main/packaging) |
| 375 x 270 x 175 | 3-ply | [Well level sensor](https://github.com/boodskap/well-sensor/tree/main/packaging) |
| 345 x 340 x 200 | 5-ply | [Solar LoRaWAN gateway](https://github.com/boodskap/lorawan-gateway/tree/main/packaging) |
| 410 x 400 x 210 | 5-ply | [Weather station](https://github.com/boodskap/weather-station/tree/main/packaging) |
