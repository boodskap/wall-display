"""Wall display board. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("wall_display", "Wall display board",
          outline=[(-6.0, 60.5), (42.0, 60.5), (42.0, 93.5), (-6.0, 93.5)],
          radius=2.0, holes=[(-3.0, 63.5, 2.2), (35.0, 63.5, 2.2), (-3.0, 90.5, 2.2), (35.0, 90.5, 2.2)],
          notes=["Pins as in the firmware's config.h: D1 button, D2 half the battery's voltage, D3 to D5, D7, D8 and D10 the screen.",
                 "The screen runs on 3.3 V. Never feed it from 5 V."])
B = "Processor"
b.add("U1", "boodskap:XIAO_ESP32C3", "boodskap:XIAO_ESP32C3_Pins", "XIAO ESP32C3",
      {1: None, 2: "BUTTON", 3: "BAT_HALF", 4: "SCR_BUSY", 5: "SCR_RST", 6: "SCR_DC", 7: None, 8: "SCR_CS", 9: "SCR_CLK",
       10: None, 11: "SCR_DIN", 12: "+3V3", 13: "GND", 14: None, 15: "BAT+", 16: "GND"},
      (13.4, 77.0), 0, "Seeed 113991054", "XIAO ESP32C3, with its pins and antenna", B)
B = "Battery, protected against a reversed plug"
b.add("J1", "Connector_Generic:Conn_01x02", "Connector_JST:JST_PH_S2B-PH-K_1x02_P2.00mm_Horizontal", "BATTERY", {1: "BAT_IN", 2: "GND"},
      (1.0, 77.0), 270, "S2B-PH-K-S", "JST PH socket, 2 pins, lying", B, {1: "+", 2: "-"})
b.add("Q1", "Transistor_FET:AO3401A", "Package_TO_SOT_SMD:SOT-23", "AO3401A", {1: "BAT_GATE", 2: "BAT+", 3: "BAT_IN"}, (0.0, 83.5), 0, "AO3401A", "P-channel MOSFET, SOT-23", B)
b.res("R1", "100k", {1: "BAT_GATE", 2: "GND"}, (0.0, 87.3), 0, block=B)
B = "Half the battery's voltage, for D2"
b.res("R2", "220k", {1: "BAT+", 2: "BAT_HALF"}, (0.4, 70.0), 0, block=B)
b.res("R3", "220k", {1: "BAT_HALF", 2: "GND"}, (0.4, 67.0), 0, block=B)
B = "Button"
b.add("J2", "Connector_Generic:Conn_01x02", "Connector_JST:JST_XH_S2B-XH-A_1x02_P2.50mm_Horizontal", "BUTTON", {1: "BUTTON", 2: "GND"},
      (26.55, 70.6), 0, "S2B-XH-A", "JST XH socket, 2 pins, lying", B)
B = "Screen"
b.add("J3", "Connector_Generic:Conn_01x08", "boodskap:PinHeader_1x08_Overhanging", "SCREEN",
      {1: "+3V3", 2: "GND", 3: "SCR_DIN", 4: "SCR_CLK", 5: "SCR_CS", 6: "SCR_DC", 7: "SCR_RST", 8: "SCR_BUSY"}, (37.9, 85.9), 0,
      "1x8 pins 2.54 mm, right angle", "Pin row, 8 pins, right angle", B, {1: "VCC", 2: "GND", 3: "DIN", 4: "CLK", 5: "CS", 6: "DC", 7: "RST", 8: "BUSY"})
b.cap("C1", "10uF", {1: "+3V3", 2: "GND"}, (25.4, 88.6), 0, "0805", "X5R 10 V", B)
b.cap("C2", "100nF", {1: "+3V3", 2: "GND"}, (30.4, 88.6), 0, "0805", "X7R 16 V", B)
run(b)
