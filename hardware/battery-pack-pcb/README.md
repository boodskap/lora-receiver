# Charger board with a temperature sensor, for the indoor battery pack

Our indoor sensors take a battery pack that snaps out for charging. Its bought TP4056 charger board does not feel how hot or cold the cell is. Lithium cells of this kind should only be charged between 0 and 45 °C. This board takes the bought one's place and stops charging when the cell is too cold or too hot.

![Top and bottom of the board](images/pcb.png)

![The board with its parts](images/pcb_assembled.png)

> [!WARNING]
> **Designed and checked on a computer only. Nobody has made or tested one.** A fault in a lithium charger can start a fire. Someone qualified in lithium battery charging must review it before anyone orders it or charges a cell with it. It does not make the pack certified for anything.

The bought board stays the simpler way. With it, charge only at room temperature.

## What it does

- Charges one 3.7 V lithium cell to 4.2 V at about 0.58 A from any USB charger. The 1800 mAh cell of the pack takes about four hours. Two 5.1 kΩ resistors at the socket ask a USB-C charger for 5 V, so a USB-C to USB-C cable should work too.
- **Stops charging when the cell is below about 3 °C or above about 42 °C.** It goes on by itself when the cell is back in the range. In a hot room charging can therefore pause for a while.
- **Stops when the sensor's wire breaks or was never connected.** A shorted sensor reads as far too hot, which stops it too.
- Cuts the pack off when it is short-circuited, over-discharged or overcharged (DW01A with two AO3400A transistors), like the bought board. This part does not look at the temperature, so a hot or cold pack still feeds its product.
- Red light: charging. Green light: full.

## What it does not do

- **It only acts when you charge at the pack's own socket.** Products that run from a phone charger at the XIAO's socket, such as the gas, sleep and fall monitors, fill the pack through the XIAO's own small charger, at about 0.1 A or less. That charger does not know the sensor.
- **It has no clock that ends charging.** The TP4056 ends when the current has fallen to about 0.06 A. If a product in the case draws more than that while the pack charges in place, the chip never sees the end and holds the cell at 4.2 V. Take the pack out to charge it for such a product. Plain sensors draw far less.
- It cannot see a swollen or damaged cell. Stop using such a pack.

## The temperature limits

The chip compares the voltage at its TEMP pin with its supply. By its datasheet it stops below a limit between 43 and 45 % and above a limit between 80 and 82 %. From the supply to the pin there is 7.5 kΩ (R4). From the pin to ground there is 1.2 kΩ (R5) in a row with the sensor, 10 kΩ at 25 °C with B = 3950.

| | Chip's limit | Usual | With every part at its worst (1 % each) |
|---|---|---|---|
| Too cold | 80 % | 3.0 °C | 2.3 to 3.6 °C |
| Too cold | 82 % | 0.4 °C | −0.3 to 1.0 °C |
| Too hot | 45 % | 41.8 °C | 41.0 to 42.6 °C |
| Too hot | 43 % | 44.4 °C | 43.5 to 45.2 °C |

| Case | TEMP pin | Result |
|---|---|---|
| Cell at 25 °C | 60 % | Charges |
| Sensor's wire broken | 100 % | Stops |
| Sensor shorted | 14 % | Stops. The chip switches its temperature check off when the pin is tied to ground, and R5 is there to keep it away from that. The datasheet does not say where that begins, so **test this case** |

We could not open the makers' datasheets and took these limits from excerpts of them. Compare all of them with the datasheet of the parts you order.

## Files and ordering

| File | For |
|---|---|
| `battery_pack_charger.kicad_pro`, `.kicad_sch`, `.kicad_pcb`, `lib` | Editing in KiCad 9 |
| [`fabrication/battery_pack_charger_gerbers.zip`](fabrication/battery_pack_charger_gerbers.zip) | The board maker: 2 layers, 1.6 mm, lead-free finish |
| [`battery_pack_charger_parts_list.csv`](fabrication/battery_pack_charger_parts_list.csv), [`battery_pack_charger_placement.csv`](fabrication/battery_pack_charger_placement.csv) | Buying and placing the parts. Fill in the shop's numbers, and check each part's direction in the maker's preview |
| [`battery_pack_charger_schematic.pdf`](fabrication/battery_pack_charger_schematic.pdf), [`battery_pack_charger_assembly_drawing.pdf`](fabrication/battery_pack_charger_assembly_drawing.pdf) | Reviewing and building |
| `board.py`, `fit.json` | How the board was made, and the check that it fits the pack |

It measures 17.2 × 28.4 mm. Let the board maker fit the parts: they are small (0603), and the chip's metal underside must be soldered to carry its heat away. The board maker must be able to fit the USB socket as well (Korean Hroparts TYPE-C-31-M-17, or one with exactly the same pads).

You also need a **thin film temperature sensor: NTC, 10 kΩ, 1 %, B = 3950, on thin leads, at most 0.6 mm thick.** Do not use one with a hard glass or resin bead: it can press into the cell.

## Before a cell comes near it

Use a bench supply limited to 0.7 A, and a meter.

1. Check that O+ and O−, B+ and B−, and the two contacts of the USB supply are not joined.
2. Put a 10 kΩ resistor in place of the sensor and a 1000 µF capacitor in place of the cell. With 5 V at the socket, there should be about 4.2 V between B+ and B−, and never more than 4.25 V.
3. Use a bench supply that can take in current, or a battery simulator, in place of the cell, at 3.7 V. It should be charged with about 0.58 A.
4. Take the 10 kΩ away: charging must stop. Put 47 kΩ there (about −6 °C), then 3.9 kΩ (about 48 °C), and then a piece of wire: it must stop each time.
5. Only then use a cell, on a surface that cannot burn, and stay with it for the whole first charge.

## Fitting it into the pack

1. Solder the sensor's two wires to `T` and `T`, either way round.
2. Lay the sensor flat on the cell, near the middle of the large side that carries the strip of foam tape, right beside the strip. Hold it with one layer of thin polyimide (Kapton) tape. The foam tape must be thicker than the sensor (1 mm is enough): the sensor then sits in the gap that the tape makes, and takes nothing of the room that the cell needs for swelling. Leave some slack in the wires.
3. Solder the contacts' wires to `O+` and `O−`.
4. Check the cell's plus and minus with a meter. Solder minus to `B−` first, then plus to `B+`, and never let the two wires touch. If the output stays dead at first, plug in a USB charger once: this protection chip often starts that way.
5. Slide the board in like the bought one, its parts facing the inside of the pack and its USB socket in the opening. The case is not changed. On the computer the board touches only the rails that carry it.
6. Hold the sensor's side of the cell in a warm hand for a while during the first charge, and see that charging goes on. Stop at once if the cell gets hotter than your hand.

MIT licence, like the rest of this repository. The 3D models of the standard parts come from KiCad's library.
