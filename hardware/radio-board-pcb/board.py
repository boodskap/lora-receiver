"""One board in the place of the two bought radio boards (XIAO nRF52840 and Wio-SX1262), built round the RAK4630 module.
x and y are the XIAO's own (its middle = 0, 0), seen from the parts' side, with the USB socket at the top. The bought
radio board's middle is at x = 18.6. The pins carry the same names as the XIAO's."""
from boardkit import Board, run
b = Board("radio_board", "Radio board", date="2026-12-26", radius=0.8,
          outline=[(-8.9, -11.65), (27.7, -11.65), (27.7, 13.45), (8.7, 13.45, 0.3), (8.7, 10.6, 0.3), (-8.9, 10.6)],
          notes=["U1 is a RAK4630-8-SM-I: antenna socket on the module, 865 to 868 MHz. Its two RF pads stay open.",
                 "The two D pins of the USB, the battery sense, the charger's pins and D0 sit on the same pins of the nRF52840 as on the XIAO.",
                 "D1 to D5 and D8 to D10 of the pin rows are open: the radio is inside the module."])
b.flags = ["+5V"]   # supplies that come in from outside, for the electrical check
S = "0603"
# Machines place all of this anyway, because of the module, so the small ones can be 0402
def res(ref, value, nets, at, rot, block): b.add(ref, "Device:R", "Resistor_SMD:R_0402_1005Metric", value, nets, at, rot, f"{value} 1% 0402", f"Resistor {value}, 0402", block)
def cap(ref, value, nets, at, rot, block): b.add(ref, "Device:C", "Capacitor_SMD:C_0402_1005Metric", value, nets, at, rot, f"{value} X7R 16 V 0402", f"Ceramic capacitor {value}, X7R 16 V, 0402", block)
M = "Processor and radio, one approved module"
b.add("U1", "boodskap:RAK4630", "boodskap:RAK4630", "RAK4630-8-SM-I",
      {1: "+5V", 2: "USB_D-", 3: "USB_D+", 4: "CHARGE_MORE", 5: "SENSE_ON", 6: "D6", 7: "D7", 8: "CHARGING", 9: None, 10: None, 11: None, 12: None, 13: None,
       14: "GND", 15: None, 16: "GND", 17: "RESET", 18: "SWDCLK", 19: "SWDIO", 20: "+3V3", 21: "+3V3", 22: "GND",
       23: None, 24: None, 25: None, 26: None, 27: None, 28: None, 29: None, 30: "D0", 31: None, 32: None, 33: None, 34: "LED", 35: "GND",
       36: "GND", 37: None, 38: "GND", 39: "BAT_SENSE", 40: None, 41: None, 42: "GND", 43: "+3V3", 44: "+3V3"},
      (16.9, 0.9), 90, "RAK4630-8-SM-I (RAKwireless 105010)", "nRF52840 and SX1262 module with antenna sockets", M)
b.cap("C1", "10uF", {1: "+3V3", 2: "GND"}, (5.70, -9.20), 90, S, "X5R 10 V", M)
cap("C2", "100nF", {1: "+3V3", 2: "GND"}, (4.4, -9.4), 90, M)
res("R1", "10k", {1: "+3V3", 2: "RESET"}, (-3.6, -9.6), 90, M)
cap("C3", "100nF", {1: "RESET", 2: "GND"}, (-2.5, -9.6), 90, M)
b.add("SW1", "Switch:SW_Push", "Button_Switch_SMD:SW_SPST_B3U-1000P", "RESET", {1: "RESET", 2: "GND"}, (1.05, -9.50), 0, "Omron B3U-1000P", "Small push button: press twice for the loader", M)
b.add("D1", "Device:LED", "LED_SMD:LED_0603_1608Metric", "red", {1: "LED_K", 2: "+3V3"}, (26.4, 4.6), 90, "Red LED 0603", "Light, red: the program's", M)
res("R2", "1k", {1: "LED_K", 2: "LED"}, (26.4, 2.1), 90, M)
T = "Points for loading the loader once"
for ref, net, y in (("TP1", "SWDIO", 0.1), ("TP2", "SWDCLK", -1.95), ("TP3", "GND", -4.0)):
    b.add(ref, "Connector:TestPoint", "TestPoint:TestPoint_Pad_D1.0mm", net, {1: net}, (26.4, y), 0, "", "Test point", T, bom=False)
P = "The XIAO's place on a sensor board"
b.add("J1", "boodskap:XIAO_Place_Pins", "boodskap:XIAO_Place_Pins", "PINS",
      {1: "D0", 2: None, 3: None, 4: None, 5: None, 6: None, 7: "D6", 8: "D7", 9: None, 10: None, 11: None, 12: "+3V3", 13: "GND", 14: "+5V", 15: "BAT+", 16: "GND", 17: None, 18: None},
      (0, 0), 0, "Two 1x7 pin headers and two single pins, 2.54 mm", "Pins into the sensor board", P)
A = "USB-C socket"
b.add("J2", "Connector:USB_C_Receptacle_USB2.0_16P", "Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12", "USB-C",
      {"A1": "GND", "A12": "GND", "B1": "GND", "B12": "GND", "S1": "GND", "A4": "+5V", "A9": "+5V", "B4": "+5V", "B9": "+5V", "A5": "CC1", "B5": "CC2",
       "A6": "USB_D+", "B6": "USB_D+", "A7": "USB_D-", "B7": "USB_D-", "A8": None, "B8": None}, (0, 8.2), 180, "Korean Hroparts TYPE-C-31-M-12", "USB-C socket, 16 contacts", A)
res("R3", "5.1k", {1: "CC1", 2: "GND"}, (3.00, 1.90), 90, A)
res("R4", "5.1k", {1: "CC2", 2: "GND"}, (-2.15, 1.75), 90, A)
b.add("U5", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "USB_D-", 2: "GND", 3: "USB_D+", 4: "USB_D+", 5: "+5V", 6: "USB_D-"}, (0.35, 0.60), 90, "USBLC6-2SC6", "Protection of the USB lines against static, SOT-23-6", A)
C = "Charger for the lithium cell, 49 mA or 98 mA"
b.add("U2", "Battery_Management:BQ21040DBV", "Package_TO_SOT_SMD:SOT-23-6", "BQ21040", {1: "TS", 2: "BAT+", 3: "CHARGING", 4: "ISET", 5: "GND", 6: "+5V"}, (-4.0, -2.9), 0, "BQ21040DBVR", "Charger for one lithium cell, 4.2 V, SOT-23-6", C)
b.cap("C4", "4.7uF", {1: "+5V", 2: "GND"}, (-0.85, -2.95), 90, S, "X5R 10 V", C)
b.cap("C5", "4.7uF", {1: "BAT+", 2: "GND"}, (-5.9, -5.9), 90, S, "X5R 10 V", C)
res("R5", "11k", {1: "ISET", 2: "GND"}, (-3.20, -5.70), 90, C)
res("R6", "11k", {1: "ISET", 2: "CHARGE_MORE"}, (-2.20, -5.50), 90, C)
res("R7", "10k", {1: "TS", 2: "GND"}, (-4.18, -5.60), 90, C)
b.add("D2", "Device:LED", "LED_SMD:LED_0603_1608Metric", "green", {1: "LED_C", 2: "+3V3"}, (-5.9, -9.2), 90, "Green LED 0603", "Light, green: charging", C)
V = "3.3 V supply, from the cell or from USB"
b.add("U3", "Power_Management:LM66100DCK", "Package_TO_SOT_SMD:SOT-363_SC-70-6", "LM66100", {1: "BAT+", 2: "GND", 3: "VSYS_PWR", 4: None, 5: None, 6: "VSYS_PWR"}, (1.70, -3.20), 0, "LM66100DCKR", "Lets current out of the cell only, SC-70-6", V)
b.add("D3", "Diode:MBR0540", "Diode_SMD:D_SOD-123", "MBR0540", {1: "VSYS_PWR", 2: "+5V"}, (5.10, 0.40), 270, "MBR0540", "Schottky diode 40 V 0.5 A, SOD-123", V)
b.cap("C6", "10uF", {1: "VSYS_PWR", 2: "GND"}, (0.90, -6.10), 90, S, "X5R 10 V", V)
b.add("U4", "Regulator_Linear:MCP1700x-330xxTT", "Package_TO_SOT_SMD:SOT-23", "MCP1700T-3302E/TT", {1: "GND", 2: "+3V3", 3: "VSYS_PWR"}, (5.10, -5.20), 90, "MCP1700T-3302E/TT", "3.3 V regulator, 250 mA, SOT-23", V)
B = "Battery voltage, as on the XIAO"
res("R9", "1M", {1: "BAT+", 2: "BAT_SENSE"}, (-3.00, -7.45), 0, B)
res("R10", "510k", {1: "BAT_SENSE", 2: "SENSE_ON"}, (-1.00, -7.30), 0, B)
res("R8", "4.7k", {1: "LED_C", 2: "CHARGING"}, (-4.7, -9.6), 90, C)
res("R11", "100k", {1: "+3V3", 2: "CHARGING"}, (-1.00, -5.45), 90, C)
b.no_names = True
b.no_print = ("R8",)   # its white lines would touch those of D2
b.tight = ("J2.A1", "J2.A12", "J2.B1", "J2.B12")   # ground pads that get their via before the routing
run(b)
