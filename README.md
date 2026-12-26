# Wall Display

A battery-powered screen for the wall that shows what your home's sensors say: how full the tank is, how many days of gas are left, whether water leaks. It always shows **how old each reading is**, so a sensor that has gone silent does not look fine. You can print and build it yourself, and take the battery pack out to charge it from any USB charger.

![The wall display: an e-paper screen with four sensors, a red button on top, and a blue battery pack below, held by a turning bar](docs/images/display.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the XIAO on it](docs/images/pcb_assembled.png)

It reads from the [LoRa Receiver](https://github.com/boodskap/lora-receiver) over your home Wi-Fi. The receiver can also pass the readings on to [Boodskap](https://boodskap.io), an IoT platform. The case is 112 × 142 × 24 mm, and 6 mm deeper at the bar that holds the battery pack.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

> [!IMPORTANT]
> **Do not use print files from before 25 December 2026, 17:45 UTC.** Their battery pack had no holes or too shallow ones for its screws, and its latch was too weak. In the new case, four small posts stand in the upper bay. Print all parts from one version.
>
> **It is not an alarm.** It makes no sound, and what it shows can be half an hour behind. Do not rely on it for smoke, gas, carbon monoxide, flooding or anybody's health.

## What it does

- **Puts what needs attention first:** alarms, then silent sensors, then readings outside your limits. The rest follow in the receiver's order.
- **Shows five sensors on a page,** up to 64 in all, with the names that you gave them on the receiver's page.
- **Updates every 30 minutes,** or at once when you press the button. Each press also turns to the next page.
- **Runs for about four months on a charge** by calculation. E-paper needs no power to keep its picture, and the display sleeps between updates.
- **Is set up from a phone,** without an app.
- **Works with LoRaWAN sensors** through a small program on a computer at home.

## Reading the screen

![Four screens: a first page with a leak alarm, a second page, a page of old readings without a receiver, and the empty battery](docs/images/screens.png)

These pictures come from the display's own drawing code, run on a computer.

| You see | It means |
|---|---|
| `4 min old (14:31)` | When the receiver last heard this sensor |
| White on black, `ALERT` | The sensor says that something is wrong, such as a leak |
| Grey pattern at the side, `SILENT` | The receiver missed several reports in a row, or has not heard this sensor since it started. The last value stands small beside it |
| Black bar at the side | Outside the limits that you set, no value, or the sensor's battery is low. The line says which |
| `OLD` everywhere | The display could not reach the receiver. The bottom line says why |
| `Charge the display's battery` | About to run out. It now updates half as often |

**Look at the date and at "valid until" in the top line.** An e-paper screen keeps its last picture even when the display is broken or has no battery. If that time is past, nothing on the screen counts any more. Before a normal empty battery, the display takes all readings off the screen.

The clock comes from the internet. Without it, the top line says "Ages count from the last update" and shows no time. In that case you can't see from the picture alone that the display has stopped, so press the button and watch for the screen to flash.

## How it fits together

![Cutaway of the wall display on a wall: the screen in the front, the button and the controller behind it, and the battery pack below with a turning bar over it](docs/images/cutaway.png)

![Exploded view of the wall display with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified. Wires, the antenna, the magnetic contacts, the screws and the two resistors are not drawn.

## Parts and cost

About **₹4,840** before delivery. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The screen is most of it. The home receiver is separate and costs about ₹3,100.

| Part | About ₹ |
|---|---|
| Waveshare 4.2 inch e-paper **module**, 400 × 300, black and white, **version 2** ([DNA Tech India](https://www.dnatechindia.com/modules/wired-wire-less-communication-modules-buy-india/4.2inch-400x300-e-ink-display-waveshare-module-buy-in-india.html), out of stock when we looked. Ask which version it is) | 3,498 |
| Seeed XIAO ESP32C3, with its Wi-Fi antenna | 504 (est.) |
| Push button PBS-110, normally open, 7 mm thread ([FlyRobo](https://www.flyrobo.in/pbs-110-push-button-switch-press-through-green)) | 29 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| 2 resistors 220 kΩ, ¼ W (the circuit board has its own) | 5 (est.) |
| Screws M2.5: 4 countersunk × 8 mm (front), 4 pan head × 6 mm (clips), 3 pan head × 8 mm (pack). One M3 × 16 mm pan head for the turning bar | 45 (est.) |
| 4 wall screws of 4 mm with a flat-bottomed head up to 8 mm wide, with plugs | 20 (est.) |
| About 130 g of PETG filament | 155 (est.) |
| Wire, heat-shrink tube, mounting tape, epoxy | 80 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**Which screens fit:** the program is for the black and white version 2 (controller SSD1683). The older version 1 has another controller and does not work with it. Neither do three-colour modules, marked "B". A bare panel, such as Good Display's [GDEY042T81](https://evelta.com/4-2-inch-400x300-e-ink-screen-e-paper-display-black-white/) at about ₹1,660, is cheaper but needs its own driver board and a changed front.

The [circuit board](#circuit-board), if you use it, comes on top. It needs its own small parts and four M2 × 5 mm screws. We have no price for it yet.

## Printing

> [!TIP]
> Measure the screen, the spring contacts, the charger board and the battery cell before you print. If yours differ, change `board_w`, `board_h` and `window_up` in [`lid.part.txt`](hardware/source/lid.part.txt), `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt), and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). **`window_up` is a guess:** it says how far the picture sits above the middle of the screen's board. The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one.

PETG or ASA, 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. PLA is not a good choice, because the charger gets warm and the pack's latch bends often.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls and infill |
|---|---|---|
| `case.stl` | 1 | **6 walls, 50%.** It carries everything |
| `front.stl` | 1 | 4 walls, 30% |
| `clip_print_4.stl` | 4 | 4 walls, 60% |
| `pack_shell.stl` | 1 | 4 walls, 30% |
| `pack_cover.stl` | 1 | 4 walls, 60% |
| `pack_lock.stl`, the turning bar | 1 | 4 walls, 60% |

[`wall_display_plate_1.3mf`](hardware/wall_display_plate_1.3mf) and [`wall_display_plate_2.3mf`](hardware/wall_display_plate_2.3mf) hold all of them with these settings, and [`wall_display.step`](hardware/wall_display.step) is for changing them in a CAD program. The pack is the same as in our other indoor sensors.

### Will it hold?

We simulated the printed parts in PETG at 40 °C, with the case held by all four wall screws. The number says how many times the load a part would carry before it gives way. We aimed for at least 2.

| Load | Weakest part | Times |
|---|---|---|
| 10 kg pull at the front, away from the wall | case | 3.1 |
| 10 kg push down on the front | case | 3.0 |
| Over twice its own weight, for ten years | case | 10 |
| 2 kg pull at the pack, bar closed | case at the bar / bar | 4.0 / 4.2 |
| 2 kg pull at the pack, bar open | case at the tabs / pack tabs / pack cover | 2.1 / 2.4 / 2.6 |
| Pressing the latch to let the pack out | pack shell | 3.0 |

These are computer estimates, not a test. They leave out the screws, the plugs, your wall, a fall, wear, and places hotter than 40 °C. A poor print can be less than half as strong. Pull firmly at the first one before you trust it, and do not hang it above a bed.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

Also as a [PDF to print](docs/wiring_diagram.pdf).

| XIAO ESP32C3 | To |
|---|---|
| BAT+, BAT− pads (underside) | Battery pack +, − |
| D1 | Button. Its other leg goes to GND |
| D2 | Between the two 220 kΩ resistors, which sit in a row from battery + to GND |
| D3 | Screen BUSY |
| D4 | Screen RST |
| D5 | Screen DC |
| D7 | Screen CS |
| D8 | Screen CLK |
| D10 | Screen DIN |
| 3V3 | Screen VCC. **Never the 5V pin** |
| GND | Screen GND |

## Circuit board

The pictures of the board are [at the top of this page](#wall-display).

The board replaces the wiring above. The XIAO is the same bought one, and the program does not change.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/wall_display_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

It adds two things to the hand wiring: a transistor (Q1) that keeps a battery with swapped wires away from the XIAO, and two capacitors at the screen's supply.

| In [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| [`wall_display_gerbers.zip`](hardware/pcb/fabrication/wall_display_gerbers.zip) | The board maker. Order 2 layers, 1.6 mm, lead-free finish. The size is 48 × 33 mm |
| [`wall_display_parts_list.csv`](hardware/pcb/fabrication/wall_display_parts_list.csv), [`wall_display_placement.csv`](hardware/pcb/fabrication/wall_display_placement.csv) | Having the small parts fitted. Shop part numbers are left empty: choose them, and check each part's direction in the maker's preview |
| [Schematic](hardware/pcb/fabrication/wall_display_schematic.pdf), [assembly drawing](hardware/pcb/fabrication/wall_display_assembly_drawing.pdf) | Building and reviewing |
| `wall_display.kicad_pro` | Changing it in KiCad 9. `board.py` is the short description that we made it from, and is not needed for that |

| Plug | What goes there |
|---|---|
| BATTERY (JST PH, 2 pins) | The wires from the case's half of the contacts |
| BUTTON (JST XH, 2 pins) | The button, either way round |
| SCREEN (8 pins) | The screen's cable, one plug on each pin. **Match the names on the board with those on the screen, not the wire colors** |

1. Solder the small parts, then the two sockets and the row of pins.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on, USB socket toward the edge with C1 and C2, with the wires through the two inner holes marked + and −. Check that they touch nothing else. Solder the 14 pins and the two wires, and cut everything under the board to 2 mm.
3. Check with a meter that BATTERY + and −, and VCC and GND of the screen, are not joined.
4. Give it power from USB first, without the battery, and load the program. Unplug USB. Check with a meter that plus of the battery wire meets + on the board, and only then plug it in. A swapped battery and USB together can still harm the cell.
5. Put in the upper wall screws first. Then fix the board on its four posts with M2 × 5 mm screws, with the BATTERY socket to the left.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Keep the battery pack out while the USB cable is in,** and fit the Wi-Fi antenna first.

1. In Preferences, add this board address: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. In Boards Manager, install **esp32 by Espressif Systems**. The program compiles with 3.3.13 and 4.0.0.
3. In Library Manager, install **ArduinoJson** 7.4.2, **Adafruit GFX Library** 2.0.1 and **U8g2_for_Adafruit_GFX** 1.8.0, with everything that they ask for.
4. Open `firmware/wall_display`, choose **XIAO_ESP32C3**, and upload.

The display sleeps most of the time, and then the computer does not see it. Hold the XIAO's small BOOT button while you plug the cable in, and upload.

## Putting it together

1. Glue the spring half of the contacts into the tower in the case, with its wires led through the opening into the upper bay.
2. Solder the charger board's wires while the cell is **not** connected: OUT+ and OUT− to the flat half of the contacts. Finish all soldering in the pack before the cell goes in. Then connect the cell, red to B+ and black to B−. Keep its bare wires apart all the time, and do not solder onto the cell itself.
3. **Check with a meter before you glue the pack's contacts:** plus must meet plus, and the magnets must attract. The other way round destroys the board. Let this half find its place on the other one, and then glue it. Screw on the pack's cover. Take the pack out again.
4. With the [circuit board](#circuit-board), follow its own steps instead of this one. By hand: solder the XIAO's battery wires, the two resistors, the button and the screen's cable. Cover every bare joint with heat-shrink tube.
5. Load the program, unplug the USB cable, connect the pack by its contacts, and try everything on the table.
6. Lay the front face down. Put the screen in, with its glass toward the window, and hold it with the four clips and the 6 mm screws. Tighten them only until the board no longer moves, because **the glass breaks easily.** Longer screws would come out at the front.
7. Fix the button in the hole at the top. Without the circuit board, stick the XIAO to the floor with thick mounting tape, between the four small posts, and the antenna flat to a side wall.
8. Take the pack out. Drive **all four** wall screws through the back into plugs: two in the upper bay and two behind the pack. Check for pipes and cables in the wall first. Their heads must not touch a wire, so put a piece of tape over the upper two.
9. Screw on the front. Fix the turning bar on it with the M3 × 16 screw, just tight enough that it still turns by hand but does not turn by itself.
10. Turn the bar to the side, below the screen. Put the pack's two tabs into the slots, and press the other end down until it clicks. **Turn the bar over the pack.**

Hang it indoors, dry, out of direct sun, and away from the stove.

## Setting it up from a phone

1. The first time, the display shows a set-up page by itself. Later, hold the button for five seconds.
2. Join the Wi-Fi **WallDisplay** with the password on the screen. It is a new one each time. Stay on it if the phone says that there is no internet.
3. The page opens by itself, or go to the address on the screen. Fill in your home Wi-Fi (2.4 GHz), its password and the receiver's address, which stands on the receiver's screen after the word "Home".
4. Press Save. The display shows your sensors after about half a minute, or says what is wrong.

**Give the receiver a fixed address in your router** ("address reservation"). Otherwise it may get another one after a power cut, and the display will say "No receiver".

If you have no home Wi-Fi, the display can join the receiver's own: Wi-Fi `SensorReceiver` with the receiver's password, address `192.168.4.1`. It then has no clock and shows only ages.

| Setting | First value | Meaning |
|---|---|---|
| Minutes between updates | 30 | 5 to 240. A longer time saves battery |
| Time zone | `IST-5:30` | India. Others are in the "POSIX TZ" form |

Names, limits and alarms belong to the sensors, and you set them on the receiver's page. Names in other scripts than the western European ones can't be drawn. The display then shows the kind of sensor and its number.

## Using LoRaWAN sensors

LoRaWAN sensors talk to a network server and not to the home receiver. [`gateway/bridge.py`](gateway/bridge.py) takes their reports from The Things Stack or ChirpStack 4 and hands them to the display in the receiver's form. It runs on any computer at home that is always on, such as a Raspberry Pi, and needs only Python 3.8.

1. Start it with a long random secret of your own, from a full copy of this repository:
   ```sh
   BRIDGE_SECRET=your-long-random-text python3 gateway/bridge.py --port 8080
   ```
2. In the network server, add a webhook (ChirpStack: an HTTP integration, JSON) to `http://<that computer>:8080/uplink` with the header `X-Bridge-Secret: your-long-random-text`. The sensors' payload formatter must be installed there.
3. In the display's set-up, give that computer's address with the port, such as `192.168.1.20:8080`.

A sensor counts as silent after three hours. `--silent-minutes` changes that. A display shows either the receiver's sensors or the bridge's, not both.

If the network server is in the cloud, it has to reach your computer from outside. **Do not open the port in your router:** anybody could then read your sensors, and the secret would travel unencrypted. Use a tunnel with HTTPS that lets through `/uplink` only, or run ChirpStack at home. The bridge has been tested with example messages, not with a live server.

## Battery

| Update every | One charge lasts about |
|---|---|
| 15 minutes | 2½ months |
| 30 minutes | 4 to 5 months |
| 60 minutes | 8 months |

This is **calculated and not measured:** about 0.19 mAh for each update and 1.3 mAh a day asleep, from 1500 usable mAh. A weak Wi-Fi signal, many presses of the button and an ageing cell shorten it. The current while asleep is the least certain number, so measure it first.

To charge, turn the bar to the side, push the latch at the pack's end toward the pack, lift that end, and connect any 5 V USB charger to the pack's USB-C socket. A full charge takes about two hours. The screen keeps its old picture meanwhile. Put the pack back until it clicks, and **turn the bar over it again.** The display then starts by itself.

> [!WARNING]
> - Charge the pack where you can see it, on a hard surface, at room temperature, and never beside a gas cylinder. Its charger board gets warm, so keep the slots open.
> - Do not use a swollen, dented or unprotected cell. If the pack bulges or its cover no longer sits flat, stop using it.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## More cautions

- **Alarms come late.** The display learns of a leak at its next update, not when it happens. Use the [Remote Buzzer](https://github.com/boodskap/remote-buzzer) or the receiver's warnings for news that can't wait.
- **Anyone in the room can read it,** also that nobody opened the front door for a week. Choose the place and the names with that in mind.
- **Your Wi-Fi password is stored unencrypted** in the display. Whoever takes the display can read it. Erase the chip before you give the display away.
- **Readings cross your home network unencrypted** and without a password. Anybody on your Wi-Fi can read them, or pretend to be the receiver.
- **Small parts and magnets.** Keep the opened display and loose contacts away from small children.

## Packaging

![The open box from above, with the wall display and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 235 x 170 x 90 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

It is meant as a starting point that a company can take further.

- **Test first:** the current while asleep and during an update, months on one charge, Wi-Fi range from inside the case, the screen's fit, a year of pushing the pack in and out, and how well people understand an old picture.
- **Next circuit board:** one with its own certified Wi-Fi module and the screen's driver on it, in place of the bought boards.
- **Make it cheaper:** a bare panel on that board, which also makes the case flatter. The module is over two thirds of the cost.
- **Make alarms arrive sooner:** a radio that can be woken by the receiver, or a short Wi-Fi check between the full updates.
- **Protect it:** encrypted storage and signed updates over the air, a password for the receiver's readings, and a clock chip so that "valid until" also works without the internet.
- **Add:** Indian scripts, a stand for a shelf, receiver and LoRaWAN sensors together on one screen.
- **Look into:** WPC equipment type approval for the Wi-Fi radio, BIS registration for the cell (IS 16046 Part 2), UN 38.3 for shipping the cells, safety of small magnets, and the rules for battery and electronic waste. Rules change, so ask for the current list.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/wall_display`](firmware/wall_display) | The program. `home_view.h` decides what is said, `picture.h` draws it, `kept_home.h` keeps the readings while the chip sleeps, and `epaper.h` is our own driver for the screen. `sensor_link.h` is shared with other sensor products and comes from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`gateway`](gateway) | The bridge for LoRaWAN sensors |
| [`hardware`](hardware) | STL, 3MF and STEP files, the circuit board in `pcb`, and the source of the 3D model and its strength tests in `source` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE), also for the screen's driver, which we wrote ourselves. Its commands and values are those of [Waveshare's example](https://github.com/waveshareteam/e-Paper), which may be used freely.

If you pass on the finished program, keep to these licenses too. None of them asks you to publish your own code:

| Used | License |
|---|---|
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | MIT |
| [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library), [U8g2_for_Adafruit_GFX](https://github.com/olikraus/U8g2_for_Adafruit_GFX) | BSD. The Helvetica fonts in it carry Adobe's and DEC's own free license. Name them all in your documentation |
| [Arduino core for the ESP32](https://github.com/espressif/arduino-esp32) | **LGPL 2.1.** You have to let your customers replace this part, which usually means giving them the object files to link again. A company that does not want that can move the program to Espressif's ESP-IDF, which is under Apache 2.0 |

The standard parts in `hardware/pcb/wall_display.step` are drawings from KiCad's library (CC BY-SA 4.0, with an exception for using them in designs).

This is our reading and not legal advice.
