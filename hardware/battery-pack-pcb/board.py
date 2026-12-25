"""Charger board with a temperature sensor for the shared indoor battery pack. It takes the place of the bought TP4056 board.
x and y are the board's own (its middle = 0, 0), seen from the parts' side, with the USB socket at the bottom.
GND here is the pack's OUT-. The cell's minus is a net of its own, because the protection sits between the two."""
from boardkit import Board, run
b = Board("battery_pack_charger", "Pack charger", outline=[(-8.6, -14.2), (8.6, -14.2), (8.6, 14.2), (-8.6, 14.2)], radius=0.4,
          texts=[("Pack charger v0.1", 0, 7.5, {"back": True}), ("NOT TESTED", 0, 5.6, {"back": True}), ("boodskap.io", 0, 3.7, {"back": True})],
          notes=["Charging current about 0.58 A, set by R3. Charging stops when the sensor on the cell is outside about 3 to 42 C, or not connected.",
                 "GND is OUT-. The cell's minus goes only to B-. The protection works at any temperature, so a hot or cold pack still feeds its product."])
b.flags = ["+5V", "CELL_V", "CELL-_PWR"]   # supplies that come in from outside, for the electrical check
S = "0603"
A = "USB-C socket, 5 V only"
b.add("J1", "Connector:USB_C_Receptacle_PowerOnly_6P", "boodskap:USB_C_Socket_6P_HRO_TYPE-C-31-M-17", "USB-C",
      {"A5": "CC1", "A9": "+5V", "A12": "GND", "B5": "CC2", "B9": "+5V", "B12": "GND", "S1": "GND"}, (0, -11.375), 0, "Korean Hroparts TYPE-C-31-M-17", "USB-C socket for power only, 6 contacts", A)
# One for each way round: they ask a USB-C charger for 5 V
b.res("R1", "5.1k", {1: "CC1", 2: "GND"}, (-7.2, -9.2), 90, S, A)
b.res("R2", "5.1k", {1: "CC2", 2: "GND"}, (7.2, -9.2), 90, S, A)
C = "Charger, stopped by the temperature of the cell"
b.add("U1", "Battery_Management:TP4056-42-ESOP8", "boodskap:SOIC-8-1EP_3.9x4.9mm_EP2.41x3.3mm_Vias0.3mm", "TP4056",
      {1: "TEMP", 2: "PROG", 3: "GND", 4: "+5V", 5: "BAT+", 6: "STDBY", 7: "CHRG", 8: "+5V", 9: "GND"}, (-1.0, -2.8), 0, "TP4056 (ESOP-8)", "Charger for one lithium cell, 4.2 V, ESOP-8", C)
b.cap("C1", "10uF", {1: "+5V", 2: "GND"}, (-6.6, -4.4), 90, "0805", "X5R 16 V", C)
b.cap("C2", "10uF", {1: "BAT+", 2: "GND"}, (4.3, -4.2), 90, "0805", "X5R 10 V", C)
b.res("R3", "2k", {1: "PROG", 2: "GND"}, (-7.5, -0.6), 90, S, C)
b.res("R4", "7.5k", {1: "+5V", 2: "TEMP"}, (-5.8, -0.6), 90, S, C)
# In series with the sensor: a shorted sensor then reads as far too hot, and does not switch the chip's temperature check off
b.res("R5", "1.2k", {1: "TEMP", 2: "SENSOR"}, (-5.8, 3.6), 90, S, C)
b.wires("J2", 2, "SENSOR", {1: "SENSOR", 2: "GND"}, (-7.2, 12.4), 90, {1: "T", 2: "T"}, C)
b.add("D1", "Device:LED", "LED_SMD:LED_0603_1608Metric", "red", {1: "LED_R", 2: "+5V"}, (6.2, -3.4), 270, "Red LED 0603", "Light, red: charging", C)
b.res("R6", "1k", {1: "LED_R", 2: "CHRG"}, (6.2, -0.2), 90, S, C)
b.add("D2", "Device:LED", "LED_SMD:LED_0603_1608Metric", "green", {1: "LED_G", 2: "+5V"}, (7.8, -3.4), 270, "Green LED 0603", "Light, green: full", C)
b.res("R7", "1k", {1: "LED_G", 2: "STDBY"}, (7.8, -0.2), 90, S, C)
P = "Protection against short circuit, deep discharge and overcharge"
b.add("U2", "Battery_Management:DW01A", "Package_TO_SOT_SMD:SOT-23-6", "DW01A", {1: "GATE_OUT", 2: "SENSE_I", 3: "GATE_IN", 4: None, 5: "CELL_V", 6: "CELL-_PWR"}, (2.0, 3.3), 0, "DW01A", "Protection chip for one lithium cell, SOT-23-6", P)
b.res("R8", "100", {1: "BAT+", 2: "CELL_V"}, (-1.4, 3.4), 90, S, P)
b.cap("C3", "100nF", {1: "CELL_V", 2: "CELL-_PWR"}, (-3.1, 3.4), 90, S, "X7R 16 V", P)
b.res("R9", "1k", {1: "SENSE_I", 2: "GND"}, (5.6, 3.6), 90, S, P)
F = "N-channel MOSFET 30 V, SOT-23"
b.add("Q1", "Transistor_FET:AO3400A", "Package_TO_SOT_SMD:SOT-23", "AO3400A", {1: "GATE_OUT", 2: "CELL-_PWR", 3: "MID_PWR"}, (2.6, 7.2), 270, "AO3400A", F, P)
b.add("Q2", "Transistor_FET:AO3400A", "Package_TO_SOT_SMD:SOT-23", "AO3400A", {1: "GATE_IN", 2: "GND", 3: "MID_PWR"}, (6.4, 7.2), 270, "AO3400A", F, P)
W = "Wires to the cell and to the product"
b.wires("J3", 4, "PACK", {1: "BAT+", 2: "BAT+", 3: "CELL-_PWR", 4: "GND"}, (-0.9, 12.4), 90, {1: "O+", 2: "B+", 3: "B-", 4: "O-"}, W)
run(b)
