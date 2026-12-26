# Getting the radio board, and a product with it, certified

This page is for a company that wants to sell a product made from these designs. It says what has to be tested, what we have already prepared, and what only you or a test lab can do.

> [!IMPORTANT]
> **We cannot certify anything, and nothing here is certified.** Only an accredited lab can test, and only the authority can approve. The rules below were read on 26 December 2026, mostly from second-hand sources, because the official texts could not be opened. Let the lab confirm every line before you spend money.

## The way there

1. **Review.** Let an electronics engineer go through the schematic, the board and the list "Before you order" in [README.md](README.md).
2. **Build five to ten boards** and test them on the bench: supply, charging, heat, current in sleep, range.
3. **Correct what you find.** Every later change to the board, the module or the antenna can mean new radio tests.
4. **Pre-test.** Book half a day at a lab for a first radio and emission check. It is far cheaper than failing the real test.
5. **Real tests and papers**, for the finished product in its case, with its antenna and its battery.
6. **Approval, marking and production control.**

## India

| What | For which part | What we found | Who does it |
|---|---|---|---|
| **Radio approval (WPC, "ETA")** | The LoRa radio and also Bluetooth, which is in the same chip | For bands that need no licence, the company declares it itself on the government's Saral Sanchar site. It needs a radio test report from an accredited lab and ₹10,000 per model. The government's answers from 2019 say that a separate radio module with an approval of its own can cover the product it is put into | The company, with a lab's report |
| **Battery (BIS registration)** | The lithium cell or pack | Lithium cells and packs need registration under IS 16046 Part 2. Buy a cell that already has it, with the papers | The cell's maker |
| **Product safety (BIS registration)** | Chargers, power supplies and other products on the government's list | Look up your product. IS/IEC 62368-1 is the usual standard for this kind of electronics | A lab with BIS recognition |
| **Telecom equipment (TEC, "MTCTE")** | Certainly gateways. For small sensors we could not find out | The list grows in steps, and dates have been moved several times. Ask TEC for your product | The company, with a lab's report |
| **Transport (UN 38.3)** | Every shipment with a lithium cell | Ask the cell's maker for the test summary | The cell's maker |

**About the radio module.** We found European and American papers for the RAK4630 (a CE certificate, and a modular approval with FCC ID 2AF6B-RAK4630), and a LoRaWAN certificate. **We found no Indian approval.** Ask RAKwireless for one before you decide: if it exists, it can save you most of the radio tests. If it does not, the lab tests your board as a new radio.

### The question to settle first: how strong may the radio send?

Our programs can turn the sender up to 20 dBm (100 mW) when the reception is bad. The Indian rule for this band (G.S.R. 853(E), December 2021, 865 to 868 MHz) splits devices into groups with different limits on power and on sending time. We could not open the official table. One source gives 25 mW (14 dBm) and 1 % of the time for simple devices, and others give more.

**Ask the lab which group a battery sensor belongs to.** Until then, set `POWER_MAX_DBM` to 14 in the product's `config.h` for anything you sell. It costs some range.

## Other countries

| Region | Radio | Also |
|---|---|---|
| Europe | EN 300 220 for LoRa, EN 300 328 for Bluetooth, under the radio directive | EN 301 489 (disturbance), EN 62368-1 (safety), EN 62479 or EN 62311 (exposure), EN 18031 (cyber security), RoHS, waste rules. The company signs the CE declaration |
| United States | The module's approval covers its own radio with the antennas it was tested with | A test for unwanted emission of the whole product (FCC part 15 B). **Our sensors send on the Indian band, which is not allowed there**: the frequencies must be changed |

An approved module does not make the product approved. The product still needs its own tests.

## What the lab will ask for

| It asks for | Where it is |
|---|---|
| Schematic, parts list, board files, part placing | [`fabrication`](fabrication) and the KiCad files |
| Description of the radio | The table below |
| Pictures of the board and the case | [`images`](images). The lab needs photos of the real one |
| How the product works, and its manual | The product's README. Write a real manual with warnings, your address and the way to dispose of the battery |
| Papers of the module, the cell and the antenna | From their makers |
| Three to five samples, **one of them with a wire in place of the antenna** | You |
| **A test program** that sends without a pause on one channel, with and without modulation, and one that only listens | Not written yet. RadioLib, which our programs use, can do it (`transmitDirect()` sends a bare carrier) |
| A list of risks and what you did about each | You. The warnings in each README are a start |

| The radio | Value in our programs |
|---|---|
| Module, chips | RAK4630, with Nordic nRF52840 and Semtech SX1262 |
| Band | 865 to 868 MHz |
| Home receiver link | LoRa, one channel. Frequency, bandwidth and spreading are in `config.h` |
| LoRaWAN link | Region IN865, 125 kHz. The network sets the power |
| Power | Up to 20 dBm at the module, see the question above |
| How often it sends | A few short messages an hour. Each product's `config.h` has its interval |
| Antenna | Through a small socket on the module (U.FL type). Fix one antenna model and gain: the approval holds only for that one or weaker ones |
| Bluetooth | In the chip, not used by our programs. The lab may still ask about it |

## What we did for it in the design

- The radio part is a finished, shielded module with approvals elsewhere.
- Four copper layers with nearly unbroken ground below the module, and many joints between the ground layers.
- Protection against static at the USB socket, and the two resistors that USB-C asks for.
- Low charge current, in steps the program cannot raise above about 98 mA.

## What you must change before selling

- **Your own USB numbers.** The board reports itself as a Seeed XIAO. USB numbers (vendor and product) belong to a company, and you may not sell a product with Seeed's.
- **Your own LoRaWAN device numbers and keys**, different in every unit, and a new `LINK_KEY`. The one in our repositories is public.
- **A temperature sensor at the cell**, if the lab or the cell's maker asks for it. The charger chip has a pin for it (R7 stands there now).
- **Lock the chip** against reading out its program and keys, and decide how updates are signed.
- Marks, serial number and your address on the case.
- **Products for health, gas, smoke and mains need much more** than this page: they have their own safety standards. Don't sell them on the strength of radio approval.

## Sources

- Government of India, Department of Telecommunications: [self-declaration for radio equipment, 26 February 2019](https://dot.gov.in/sites/default/files/ETA%20through%20Self%20declaration%20for%20Certain%20Categories%20of%20Wires%20Equipment%20dt%2026-02-2019_0.pdf?download=1), [clarification](https://dot.gov.in/sites/default/files/Clarification%20to%20OM%20dated%2026th%20February%2C%202019%20on%20ETA_0.pdf?download=1), and the [questions and answers](https://flash.bsnl.co.in/circular/licenses_issued/ETA_FAQ.pdf)
- The 865 to 868 MHz rule, second-hand: [MRT](https://www.mrt-cert.com/en/fgbz/1948.html), [Identium](https://identium.in/rfid-frequencies/), [Macnman](https://www.macnman.com/success-stories/blogs/lorawan-india-in865-wpc-rules)
- TEC: [requirements for gateways](https://devzone.nordicsemi.com/cfs-file/__key/communityserver-discussions-components-files/4/TEC24492408_5F00_IoT.pdf), [changes to the list](https://gma.caict.ac.cn/en/update/country/IN)
- We read search excerpts of these pages, not the pages themselves.
