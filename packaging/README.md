# Packaging for the LoRa receiver

A snug cardboard box with a custom thermocol (EPS) insert, cut from flat sheets. Any box maker can make the box, and the sheets need no mould.

> **This is a design. No box or sheet has been cut, and nothing has been drop-tested.** Make one by hand from the paper patterns first, try the fit, and change what does not suit.

![The open box from above, with the LoRa receiver and its parts in their pockets](../docs/images/packaging_open.png)

![The package taken apart: top sheet, contents, pocket sheets, bottom sheet and box](../docs/images/packaging_exploded.png)

## The box

| | |
|---|---|
| Inside | 145 x 140 x 100 mm |
| Outside, about | 151 x 146 x 112 mm |
| Type | Regular slotted box, FEFCO 0201, closed with tape |
| Cardboard | 3-ply (B flute, about 3 mm) |
| Weight when packed, estimated | 0.2 kg. By volume (÷ 5000) a courier may count 0.5 kg |

The same box also fits the pulse monitor, with another insert. Order them together to save cost.

[`box.dxf`](box.dxf) is the flat box for the box maker. Red is cut and blue is creased. Allowances for the creases differ between machines, so let the maker check the inside size.

## The thermocol sheets

| Sheet | Thickness | File |
|---|---|---|
| 1. Bottom sheet | 28 mm | [`1_bottom_sheet_28mm.dxf`](foam/1_bottom_sheet_28mm.dxf) |
| 2. Pocket sheet | 30 mm | [`2_pocket_sheet_30mm.dxf`](foam/2_pocket_sheet_30mm.dxf) |
| 3. Pocket sheet | 14 mm | [`3_pocket_sheet_14mm.dxf`](foam/3_pocket_sheet_14mm.dxf) |
| 4. Top sheet | 28 mm | [`4_top_sheet_28mm.dxf`](foam/4_top_sheet_28mm.dxf) |

All sheets are 145 x 140 mm, density 15 kg/m³. Sheet 1 goes in first. Each sheet is cut straight through, with a hot wire, a CNC cutter or a sharp knife. If a thickness is not sold, glue thinner sheets together with a glue made for EPS. Other glues dissolve it.

[`templates_full_size.pdf`](templates_full_size.pdf) has the box, what is printed on it, and every sheet at full size. Print it at 100 % and check the 100 mm line first. [`foam/stl`](foam/stl) has the sheets as 3D models.

The pockets follow the product with 0.5 mm of play. The wider notches are for your fingers. The holes in the top and bottom sheets are on purpose too: the product rests on the foam around them. Without them the foam would be too stiff for such a light product, so do not fill them.

## What goes in

| Pocket | Contents |
|---|---|
| LoRa receiver | The complete unit |
| Antenna | 868 MHz antenna, unscrewed |

A USB charger and cable are not included.

## Before you pack

1. Test the unit, and let it dry and cool.
2. Unscrew the antenna. Write on the card: **screw the antenna on before you connect the power.**
3. Put the unit in a thin polypropylene or paper bag, so that no foam crumbs get in. Smooth the bag flat, because the pocket is close.

## Packing

1. Fold the box and tape its bottom.
2. Glue sheets 1 to 3 on top of each other with a glue made for EPS. That holds narrow bridges in place and saves time later.
3. Put the glued block in, with sheet 1 at the bottom.
4. Put every part in its pocket. Do not press: if it needs force, trim the foam.
5. Lay a card on top with the first steps and a link to this repository.
6. Put in the top sheet, sheet 4. The flaps should close flat, without bulging.
7. Close the box with tape and shake it. Nothing may move.

## How well it protects

The LoRa receiver sits 25 mm or more from the cardboard on every side. In a fall from 76 cm, the usual test height for parcels under 10 kg, the LoRa receiver would feel about 70 to 110 g on most sides, by our calculation, and more on its top (210 g). Look at those sides first in a drop test. Left, right, front and back are as on the paper patterns.

The calculation is for the first part in the table above alone, with foam that crushes at 100 kPa. It has not been tested. [How it was worked out](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md#how-well-it-protects)

## Before you sell it

Fill in the maker's panel on the box. Check the rules for thermocol in your state, and do real drop tests. The [common packaging notes](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md) cover all of this, and materials that can replace thermocol.
