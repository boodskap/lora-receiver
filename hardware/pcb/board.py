"""Receiver board: carries the Heltec WiFi LoRa 32 V3 and adds a large button, a buzzer and a warning light.
x and y are the case's own, seen from the front: USB-C to the right (+x), y up. The middle of the board is 0, 0."""
from boardkit import Board, run
b = Board("receiver", "LoRa Receiver board", outline=[(-36, -15), (36, -15), (36, 15), (-36, 15)], radius=1.5,
          holes=[(-33, 12, 2.7), (-33, -12, 2.7), (31.6, 0, 2.7)],
          cutouts=[[(-14.0, -8), (-9.4, -8), (-9.4, 8), (-14.0, 8)]],     # no board under the Wi-Fi antenna of the Heltec
          notes=["Pins as in receiver.ino: IO0 button (LOW = pressed), IO47 buzzer (LOW = on), IO48 light (HIGH = on).",
                 "Power comes in by the USB-C socket of the Heltec board. Its antenna must be fitted before power."])
nets = {i: None for i in range(1, 37)}
nets.update({1: "GND", 19: "GND", 20: "+3V3", 21: "+3V3", 8: "BUTTON", 13: "BUZZER", 14: "LIGHT"})
b.add("U1", "boodskap:Heltec_LoRa32_V3", "boodskap:Heltec_LoRa32_V3_Sockets", "Heltec WiFi LoRa 32 V3", nets, (10.95, 0), 0, "Two 1x18 sockets, 2.54 mm, 8.5 mm high",
      "Display and radio board, plugged on two 1x18 sockets", "Display and radio board")
B = "Large button, beside the small one on the display board"
b.add("SW1", "Switch:SW_Push", "Button_Switch_THT:SW_PUSH_6mm_H8mm", "NEXT", {1: "BUTTON", 2: "GND"}, (-28.0, 9.4), 0, "6 x 6 mm push button, 8 mm high", "Push button 6 x 6 mm, 8 mm high", B)
B = "Buzzer"
b.pnp_switch(2, "BUZZER", "BUZZ+", q=(2, 5.4), rb=(8.5, 5.4), rp=(2, 1.2), block=B)
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "3V active", {1: "BUZZ+", 2: "GND"}, (-28.6, -5.2), 0, "Active 3 V, 12 x 9.5 mm, pins 7.6 mm", "Active buzzer 3 V, 12 mm, at most 30 mA", B, {1: "+"})
b.add("D1", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "BUZZ+", 2: "GND"}, (2, -3), 0, "1N4148W", "Diode, SOD-123, takes the buzzer coil's kick", B)
b.cap("C1", "10uF", {1: "+3V3", 2: "GND"}, (8.5, 1.2), 0, "0805", "X5R 10 V", B)
B = "Warning light"
b.res("R1", "470", {1: "LIGHT", 2: "LIGHT_A"}, (8.5, -3), 0, block=B)
b.add("D2", "Device:LED", "LED_THT:LED_D3.0mm", "RED", {1: "GND", 2: "LIGHT_A"}, (-17.0, 5.0), 90, "Red LED 3 mm, on a 13 mm spacer", "Red LED, 3 mm, standing on a spacer", B, {2: "+"})
run(b)
