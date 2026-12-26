# Radio board: one board in the place of the two bought ones

Every sensor in this family uses two bought boards, a Seeed XIAO nRF52840 and a Wio-SX1262. This is a first design of **our own radio board**. It takes the place of both, and a company can have it made and certified as its own part.

![The radio board with its parts](images/pcb_assembled.png)

![Both sides of the board](images/pcb.png)

> [!WARNING]
> **Designed and checked on a computer only. Nobody has made or tested one, and it is not certified for anything.** It charges a lithium cell: a fault there can start a fire. Someone qualified in lithium charging and in radio boards must review it before anyone orders it.

The two bought boards stay the right choice for building sensors now. This board is for the step after the prototype.

## What it is

- It is built round the **RAK4630-8-SM-I** module, which holds the same processor (nRF52840) and the same radio chip (SX1262) as the two bought boards. The sensitive radio part is a finished module, so our board carries none of it. Order the version for 865 to 868 MHz.
- It sits on the pins of the XIAO's place on our sensor boards, and on two more pins at the LoRa board's place for support. **No sensor board has to change.**
- It has its own USB-C socket, charger for the cell (about 49 mA, or about 98 mA when the program asks for it), 3.3 V supply, battery measurement, reset button, a green light for charging and a red light for the program.
- It is much flatter than the two boards: about 9 mm from the underside of the sensor board to the top, instead of about 16 mm.
- It measures 36.6 × 25.1 mm and has four copper layers. Two of them are mostly ground, which helps in the radio tests.

## What it does not have

- **No movement sensor and no microphone.** The shake sensor, the washing machine sensor and the pet finder need the ones on the XIAO "Sense". Their programs refuse to compile for this board.
- No temperature sensor for the cell. The charger does not know how hot or cold the cell is. Charge between 0 and 45 °C only.
- No protection of its own against emptying the cell too far. Use a cell with a built-in protection board, as all our products already ask for.

## Where it fits

We put the board into the 3D design of every product and looked for parts that touch. The board must also have room for the antenna's cable, which this check does not cover.

| Result | Products |
|---|---|
| **Fits as drawn** (32) | AC monitor, balcony sensor, bin sensor, compost monitor, dust monitor, fish tank monitor, fridge monitor, gas leak monitor, gate sensor, hot water sensor, inverter monitor, letterbox sensor, LPG scale, motion sensor, noise monitor, pantry scale, plant waterer, presence sensor, pulse monitor, pump monitor, purifier monitor, rain gauge, smart plug, soil sensor, solar monitor, stove reminder, sun meter, tank sensor, vehicle sensor, water can scale, weather station, wind meter |
| **A plug on the sensor board is in the way** (9). Move the plug, or solder its wires | Climate sensor, CO monitor, CO2 monitor, flood sensor, flow sensor, power monitor, pressure sensor, remote buzzer, well sensor |
| **The case touches** (13). The case or the board's position needs a change | Call button, door sensor, fall monitor, leak sensor, mains switch, medicine reminder, pet bowl, power cut alarm, range tester, sleep monitor, smoke monitor, snapshot camera, storm notice |
| **Cannot use it** (3) | Pet finder, shake sensor, washing machine sensor |

The receiver and the wall display have a different processor board, and the wind charger has none.

## Which pin goes where

The module's inside pins join the processor to the radio, so the pins D1 to D5 and D8 to D10 of the XIAO's place stay open.

| On the XIAO's place | On the module | Use |
|---|---|---|
| D0 | P0.02 | Free analog pin. Nothing else hangs on it: no pin has to be cut |
| D6, D7 | P0.15, P0.16 | The sensor's two pins |
| 3V3, GND, 5V, BAT+, BAT− | | Supply |
| | P0.31, P0.14 | Battery measurement, 1 MΩ over 510 kΩ, as on the XIAO |
| | P0.13, P0.17 | Charge faster, charging |
| | P0.26 | Red light |

The 3.3 V supply gives at most 250 mA for the module and the sensor together. The radio alone takes about 120 mA while it sends.

## The program

The folder [`arduino`](arduino) adds the board to Seeed's nRF52 package in the Arduino IDE. **The sensors' programs need no change.** All 55 that don't need the "Sense" parts compile for it. None has run on a real board.

1. Install the Arduino IDE and Seeed's nRF52 package as described in any sensor's README. We used version 1.1.13.
2. Find the package's folder. On Windows it is `%LOCALAPPDATA%\Arduino15\packages\Seeeduino\hardware\nrf52\1.1.13`, on a Mac `~/Library/Arduino15/packages/Seeeduino/hardware/nrf52/1.1.13`, on Linux `~/.arduino15/packages/Seeeduino/hardware/nrf52/1.1.13`.
3. Copy `arduino/boards.local.txt` and the folder `arduino/variants/Boodskap_Radio_Board` (into `variants`) there. Start the IDE again.
4. Choose **Boodskap radio board (RAK4630)** under Tools > Board.

**Each new board needs its loader once.** The module comes with RAK's own program, which does not take ours. Connect a programmer for ARM chips (such as a J-Link or a Raspberry Pi Debug Probe) to the three round points beside the red light: SWDIO is nearest to the light, then SWDCLK, then GND. Supply the board from its USB socket, and load `bootloader/Seeed_XIAO_nRF52840/Seeed_XIAO_nRF52840_bootloader-0.6.2_s140_7.3.0.hex` from the package's folder. This erases RAK's program. With pyOCD:

```
pyocd flash --target nrf52840 --erase chip Seeed_XIAO_nRF52840_bootloader-0.6.2_s140_7.3.0.hex
```

After that it loads over USB like a XIAO, and two quick presses on the button start the loader.

## Before you order: check these

| What | Why |
|---|---|
| **The module's solder pads**, against RAK's drawing | We took them from the data sheet and compared two other open designs. A third open library differs by 0.5 mm |
| **Charge current**: R5 and R6, 11 kΩ | We used "540 divided by the resistor" for the BQ21040. The maker's site was closed to us. Check it, and check that the current suits your smallest cell |
| **R7, 10 kΩ at the charger's TS pin** | It stands in for the temperature sensor we don't have. Check that the data sheet allows it |
| LM66100, MCP1700, USBLC6 pin order | Compare with the data sheets of the parts you buy |
| Current in sleep | Not measured. By data sheet values the module's antenna switch adds roughly 9 µA all the time |
| Radio power and range | Never measured |

## Files

| File | For |
|---|---|
| `radio_board.kicad_pro`, `.kicad_sch`, `.kicad_pcb`, `lib` | Editing in KiCad 9 |
| [`fabrication/radio_board_gerbers.zip`](fabrication/radio_board_gerbers.zip) | The board maker: **4 layers**, 1.6 mm, lead-free finish, smallest track 0.2 mm, gap 0.15 mm, hole 0.3 mm |
| [`radio_board_parts_list.csv`](fabrication/radio_board_parts_list.csv), [`radio_board_placement.csv`](fabrication/radio_board_placement.csv) | Buying and placing the parts. Let the maker fit them: the module and the small parts can't be soldered by hand well |
| [`radio_board_schematic.pdf`](fabrication/radio_board_schematic.pdf), [`radio_board_assembly_drawing.pdf`](fabrication/radio_board_assembly_drawing.pdf) | Reviewing and building. The part names are in the drawing: there is no room for them on the board |
| `radio_board.step` | 3D model |
| [`CERTIFICATION.md`](CERTIFICATION.md) | **What a company and its test lab need to certify it** |
| `board.py` | How the parts and connections were first set out. The copper was finished afterwards, so the KiCad files are the ones to use |

The pin rows are two 1 × 7 pin headers and two single pins, 2.54 mm. BAT+ and BAT− are joined with two short wires to the two pads below, as with the XIAO.

The KiCad and Arduino files made from other people's work keep their licences: Seeed's package is LGPL 2.1. The rest is MIT, like this repository.
