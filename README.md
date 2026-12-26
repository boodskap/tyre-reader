# Tyre Pressure Reader

A small battery box for the cab of a vehicle that you can print and build yourself. It listens to bought Bluetooth valve caps on up to six tyres, beeps when a tyre is low, and sends pressure and temperature by radio to your yard, farm or office.

![The reader on a panel in the cab, opened, beside a wheel with a Bluetooth valve cap](docs/images/cutaway.png)

The case is 83 × 81 × 24 mm, plus 1.4 mm at the battery latch and 6 mm at the turning bar.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!IMPORTANT]
> This is a proof of concept, meant for a company to take and develop into a finished product. The program compiles and its logic is tested on a computer, but nothing has been printed, wired, heard a real valve cap or been in a vehicle yet. Have someone qualified check the design and the wiring before you use it.

> [!CAUTION]
> - **It does not replace checking your tyres.** It is not an approved tyre pressure monitoring system. A quiet reader does not mean that the tyres are good. Check them with a gauge as the vehicle's maker says.
> - **It is too slow for a burst or a fast leak.** Caps can stay silent for minutes. If the vehicle pulls to a side or feels wrong, stop where it is safe, whatever the reader says.
> - **A driver must not look at it, press anything on it or read messages while driving.** When it beeps, stop at the next safe place and look at the tyre.
> - **Never connect it to the vehicle's 12 V or 24 V, or leave it charging in the vehicle.** A parked cab gets too hot for charging lithium cells.

## Who it is for

| Industry | Vehicles |
|---|---|
| Transport, delivery, post | Vans, small trucks, trailers with a cab reader |
| Taxis, schools, public transport | Cars, vans, small buses |
| Farming and dairies | Tractors on the road, tankers, trailers |
| Building, mining, waste | Site vehicles, tippers, loaders in a yard |
| Airports, ports, warehouses | Tugs, forklifts with air tyres |
| Hospitals, police, municipalities | Ambulances and fleets that stand a lot |

**Do not use it for:**

- **Tyres above the pressure that your caps are made for.** Many caps are made for cars, up to about 3.5 bar. Trucks and buses often have 7 to 9 bar. Read the cap's own limit first.
- **Aircraft, racing, or places with explosive gas, dust or fuel vapour.**
- **Vehicles that are not yours,** without the owner's and the drivers' agreement.

## What it does

- **Warns in the cab.** One long beep and then short beeps: three short ones mean tyre 3. While you drive on, it repeats this twice, 10 minutes apart.
- **Tells the receiver** the pressure of each tyre and its temperature, at once when a tyre gets low, and otherwise every 15 minutes.
- **Knows when the vehicle moves,** from the accelerometer on its board, and listens all the time then. In a parked vehicle it listens for 10 minutes every 4 hours, to save the battery.
- **Says when it doesn't know.** If a cap has been silent for 30 minutes of driving, it tells a fault, and doesn't repeat an old number.
- **Runs for about five weeks on one charge** at four hours of driving a day, by our calculation. The battery pack snaps out and charges from a USB charger. [More below](#battery).
- **Uses our receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform, or to a LoRaWAN gateway. You can switch later without opening it.

```mermaid
flowchart LR
  C[Bluetooth caps on up to 6 tyres] -- Bluetooth --> S[Tyre reader in the cab]
  S -- beeps --> D[Driver]
  S -- LoRa --> R[LoRa receiver in the yard]
  S -- LoRaWAN --> G[Gateways and network server]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

On the road it is usually out of the receiver's range. The buzzer works everywhere, and the numbers arrive when the vehicle is back, or wherever a LoRaWAN gateway hears it. It does not keep a history of the trip.

## Which valve caps work

The caps of different brands speak different languages. This program knows two. Several people have worked both out independently and published them, and our program reads their recordings correctly. We have not had a cap in our hands.

| Kind | How to recognise it | Tyres in one pack |
|---|---|---|
| **1** | The phone app is called **TPMSII**. In a Bluetooth scanner app the caps are called `TPMS1_`, `TPMS2_`, and so on, and then six digits or letters | Usually 4 |
| **2** | The phone app is called **SYTPMS**. In a scanner app the caps are called `BR` | 2 or 4 |

- **Ask the seller which app the caps use, before you buy.** Listings often don't say. In December 2026 we found packs of four Bluetooth caps in India from about ₹1,900 to ₹5,000, but could not confirm the kind of any.
- Caps with their own small display and no phone app usually use another radio (433 MHz). They don't work with this reader. Neither do the sensors that a car has inside its wheels.
- **For five or six tyres,** buy two packs of the same kind.
- Kind 2 measures absolute pressure, and the reader takes off 101 kPa for the air around it. High in the hills it then shows too little, by about 11 kPa at 1,000 m.
- The reader only listens. A cap that waits for a phone to ask it would not be heard.

The program [`cap_finder`](firmware/cap_finder) shows every cap that it can read, so that you know in a minute whether yours work.

## How it fits together

![Exploded view of the tyre reader with every part named](docs/images/exploded.png)

Both pictures are drawn from the 3D model. Small details on the bought boards are simplified. In the first one the lid, the turning bar and the pack's shell are cut away, the wheel is drawn much too small, and the antenna, the thin wires and the spring contacts are not shown.

## Parts and cost

About **₹3,100** for one hand-wired unit, **without the valve caps** and before delivery. Prices were on Indian shops' pages or in search results in December 2026, and those marked "est." are our estimates. The receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 **Sense** ([DigiKey India](https://www.digikey.in/en/products/detail/seeed-technology-co-ltd/102010469/16652896)) | 1,490 |
| Seeed Wio-SX1262 for XIAO, LoRa radio ([Evelta](https://evelta.com/wio-sx1262-lora-module-for-xiao-seeed-studio)) | 617 |
| LoRa antenna for 865 MHz with a U.FL plug, and pin headers, if they don't come with the boards | 150 (est.) |
| Active buzzer board, 3 pins, 3.3 to 5 V, "low level trigger" | 25 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb). Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Screws: 3 M2.5 × 8 mm pan head, 4 M2.5 × 8 mm countersunk, 1 M3 × 16 mm pan head with a washer | 35 (est.) |
| For the cab: two M4 pan head and two M3 countersunk, with washers and lock nuts, or screws that suit the panel | 20 (est.) |
| Only for the [circuit board](#circuit-board): three M2 × 5 mm screws. The board maker prices the board and its parts | 15 (est.) |
| About 75 g of ASA filament | 100 (est.) |
| Wire, heat-shrink tube, foam tape, epoxy | 120 (est.) |
| **Bluetooth valve caps,** see [above](#which-valve-caps-work) | 1,900 to 5,000 for four |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**It must be the Sense version.** The plain XIAO nRF52840 has no accelerometer. The reader then tells a fault and listens all the time, and the battery lasts only about 9 days.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board and the battery cell before you print. Their sellers do not state every size. If yours differ, change `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt), and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm. Do not press in a larger one.

**Use ASA,** with 0.2 mm layers. PLA gets soft in a parked vehicle, and PETG comes close to it. Nothing needs supports, and the files already lie the right way up. ASA smells while it prints, so give the room fresh air.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls | Infill |
|---|---|---|---|
| `case.stl` | 1 | 6 | 50 % |
| `lid.stl`, `pack_shell.stl` | 1 each | 4 | 30 % |
| `pack_cover.stl`, `turning_bar.stl` | 1 each | 4 | 60 % |

[`tyre_reader_plate.3mf`](hardware/tyre_reader_plate.3mf) holds all five with these settings, and [`tyre_reader.step`](hardware/tyre_reader.step) is for changing them in a CAD program. Print one battery pack first and try its latch: its release was calculated for PETG, not tried, and ASA is a little stiffer. Interior plastics in vehicles usually have to pass a burning test, which common filament has not. For more than a trial, use a material made for it.

**Strength in a simulation** of ASA parts at 60 °C. Our goal was 3 or more. These are estimates, not tests of printed parts, and a poor print could break at a third of these loads:

| Load | Weakest part | Safety factor |
|---|---|---|
| 20 N (about 2 kg) at the battery pack, held by the turning bar | bar | 3.6 |
| 20 N at the bar and 20 N at the lid together, with all four screws in | case, at the bar's post | 3.1 |
| 1 N for ten years at the bar, more than the pack weighs | bar | 6.3 |
| 1 N for ten years at the bar and at the lid | case | 5.4 |

20 N is about the pull of the 60 g pack at 30 times gravity. If the pack's own latch and hinge don't help, the bar reaches 20 N at roughly half of that. A real crash was not simulated, and neither were the screws, your panel, knocks and years of vibration.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

Also as a [PDF to print](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads, on its underside |
| Buzzer board VCC, GND, I/O | 3V3, GND, D6 |

1. **First, cut the XIAO's D0 pin** flush with its black strip, before you join the two boards. The radio board has a button and a resistor there. Nothing is wired to D0 here, but it is our habit for every sensor, and it does no harm.
2. Solder the battery lead to the BAT pads before the radio board covers them.
3. Join the boards. With no battery and no USB, check with a meter: there **must not be about 10 kΩ between D0 and 3V3**.
4. Insulate every joint, and hold the wires with a drop of silicone or tape, so that vibration can't break them.

The radio board uses D1 to D5 and D8 to D10, so leave those free. If your buzzer sounds all the time, it wants a high level: set `BUZZER_ON` to `HIGH` in `config.h`.

## Circuit board

The pictures of the board are [at the top of this page](#tyre-pressure-reader).

The board replaces the wiring above, and D0 needs no cutting. The radio boards are the same bought ones, and the program does not change. In a vehicle it is the better choice, because fewer loose wires shake.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/tyre_reader_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

Everything is in [`hardware/pcb`](hardware/pcb): a KiCad 9 project, and in [`fabrication`](hardware/pcb/fabrication) the files for the board maker, the parts list, the [schematic](hardware/pcb/fabrication/tyre_reader_schematic.pdf) and an [assembly drawing](hardware/pcb/fabrication/tyre_reader_assembly_drawing.pdf). Order [`tyre_reader_gerbers.zip`](hardware/pcb/fabrication/tyre_reader_gerbers.zip) with 2 layers, 1.6 mm thick, with a lead-free finish. It is 64 × 35 mm with one corner cut out. The shop part numbers are left empty, because we have not checked any.

Compared with the hand wiring, it adds protection against a reversed battery (Q1), two capacitors at the radio's supply, and its own buzzer in place of the buzzer board.

1. Solder the small parts, or have the board maker do it. Then solder the battery plug and the buzzer. **The buzzer's plus goes to the left,** as printed on the board.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes marked + and −. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut everything below the board to 2 mm or less.
3. Solder two rows of 7 pins for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The other way round puts the supply on the wrong pins. Fit the antenna. Against vibration, put a strip of tape over the LoRa board, so that it cannot work itself loose.
4. Check with a meter that BAT+ and GND, and 3V3 and GND, are not joined.
5. Power it from USB alone first, and load the program. Then unplug USB, **check the battery's plus and minus with a meter**, and plug the battery in.
6. Put the two screws at the ends of the bay in before the board. Then fix the board on the three posts in the case with **M2 × 5 mm** screws. Longer ones can come through the floor.

Not confirmed: the height of the LoRa board's sockets (we assumed 8.5 mm) and the thickness of both radio boards. Measure them before you order.

## Loading the firmware

The programs load from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**, the ones without "mbed" in the name. In Library Manager, install **RadioLib 8.0.0**.
3. **Find your caps.** Open `firmware/cap_finder`, choose **Seeed XIAO nRF52840 Sense**, upload, and open the Serial Monitor. Screw on one cap at a time, wait for its line, and write down "number for the settings" with the tyre that it goes to. Mark the cap too. Caps talk when the pressure changes, so let a little air out if nothing comes.
4. Open `firmware/tyre_reader` and upload it. If the port does not appear, press the reset button twice quickly.
5. In the Serial Monitor, type `help`, and enter the numbers of your caps as `tag_number_1` to `tag_number_6`, and your `low_kpa`.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

The buzzer gives a short beep at the start. The light on the XIAO blinks green once when the radio works, and red five times when it does not.

For kind 1 you can also work the number out: take the last six digits of the cap's name, and turn them from hexadecimal into an ordinary number. `108A78` is 1084024.

## Putting it together

First load the firmware and try everything on the table.

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
2. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself.
3. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.
4. Hand-wired: lay the buzzer board on 2 mm of foam tape under the slots in the lid, and the radio on its side at the other end. With the circuit board, both have their place. Keep the antenna flat along a wall, away from the battery.
5. Charge the pack before you use it.

### Fitting it in the cab

1. **Choose the place.** Low and in the shade, such as the side of the centre console or the wall below the dashboard. **Never on the dashboard, behind the windscreen or on the ceiling.** Choose a face against which hard braking presses the unit, not one from which it pulls it.
2. **Keep it clear of** every airbag and its path, the pedals, the steering column, the gear lever, the driver's view, and places where knees or heads hit in a crash. If you are not sure where the airbags are, ask a workshop.
3. Find out what is behind the panel, such as wires, pipes or airbag parts, before you drill.
4. **Use all four screws:** two behind the pack, 32 mm apart, and two at the ends of the electronics bay, 71.6 mm apart. The last two go in before the electronics. Tape or magnets are not enough in a vehicle.
5. Screw on the lid. Put the pack's two tabs into the slots, press the other end down until it clicks, and **turn the bar over it**. Tighten its M3 screw until the bar moves only stiffly.
6. Pull at the case and at the pack with a hand. Nothing may move or rattle.

A cab of sheet metal weakens both radios. Try the place with tape on a standing vehicle first: drive a few hundred metres in a yard, and look on the receiver's page whether every tyre is there.

### Fitting the caps

1. With a gauge, set every tyre to its right pressure when it is cold.
2. Screw each cap on by hand, with its lock nut if it has one, and check with soapy water that no air leaks out. **A cap that sits badly lets the air out itself.** Look again after a day.
3. **A cap adds weight at the end of the valve.** On old or long rubber valves that can crack them. Ask a tyre shop about metal valves, above all for fast or heavy vehicles.
4. The caps have small coin cells. **Keep caps and cells away from children.** A swallowed cell burns inside within hours. Go to a hospital at once.

When you take a cap off to pump the tyre, the cap measures no pressure, and the reader warns. That is right, and it ends when the cap is back on and has spoken.

## Setting it up

Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The reader has its own card there. Open the card's settings to give it a name.

| Name | Meaning |
|---|---|
| `tyre_low` | yes when any tyre is below `low_kpa`. "No" is only told when every chosen tyre has been heard |
| `tyre_1` to `tyre_6` | pressure in kPa, as a tyre gauge shows it. 100 kPa is 1 bar or 14.5 psi |
| `tyre_temperature_1` to `_4` | temperature at the valve cap in °C, for up to four tyres. It is not that of the rubber |
| `warmest` | with five or six tyres, only the warmest one |
| `temperature` | roughly how warm the reader itself is |
| `sensor_fault` | a cap has been silent for 30 minutes of driving, no cap is chosen yet, or a part of the reader does not work |
| `battery_mv`, `battery_low` | the reader's battery, not those of the caps |

A tyre is low after two messages below the limit, and fine again 10 kPa above it. A number older than 6 hours is not told any more. The receiver doesn't warn when the reader is silent, because vehicles are often away.

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 900 | Time between reports when nothing happens |
| `low_kpa` | 180 | Warn below this. 0 for never |
| `tag_number_1` to `tag_number_6` | 0 | The number of the cap on each tyre, 0 for none |

**Set `low_kpa` for your vehicle.** 180 kPa (1.8 bar) is only a guess for a small car. The right pressures are on a plate in the door frame or in the handbook. A usual choice is a fifth below the cold pressure. There is one limit for all tyres, so take the one of the axle with the lower pressure, and know that the other axle then warns late.

Change settings on the receiver's web page, over LoRaWAN, or by USB as above. When you change wheels round, change the numbers too.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"low_kpa": 200}`. `{"link": "receiver"}` goes back to the home receiver.

LoRaWAN allows only a little sending each hour, so news can be some minutes late.

## Battery

**Expected life of one charge,** calculated and not measured, from about 1500 usable mAh and about 7 mA while it listens:

| Driving a day | Lasts about |
|---|---|
| 4 hours | 5 weeks |
| 10 hours | 19 days |

Sums like these tend to be hopeful. The receiver says when the battery is low. Below 3.3 V the reader stops listening and beeping, so **charge it once a month, or put it in the vehicle's service plan.**

Turn the bar aside, press the button at the pack's end and lift that end out. Charge the pack from a USB charger, in a room and not in the vehicle. It takes two to three hours. Then tabs in first, press down until it clicks, and **turn the bar back over it**. With a second pack this is a quick swap.

> [!WARNING]
> - **Heat:** a lithium cell may usually not get hotter than 60 °C in use and 45 °C while charging. Check your cell's data sheet. A closed vehicle in the sun can pass that. Fit the reader low and in the shade, look at `temperature` on the hottest days, and **take the pack out if it comes near 55 °C** or if the vehicle stands in the sun for days.
> - Let a hot pack cool before you charge it.
> - Do not carry a loose pack with keys, tools or coins. Its contacts are live.
> - After a crash or a hard knock, do not use the pack again.
> - Do not use a swollen, dented, wet or unprotected cell.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits

- **News can be late.** A cap speaks when its pressure changes, and otherwise every few minutes up to about half an hour. A parked reader looks only every 4 hours, so a tyre that goes flat overnight is often told only after you have started.
- **It only knows a limit.** It does not warn of heat, of a fast loss above the limit, or of a cap whose cell is nearly empty.
- **Warm tyres read higher.** 180 kPa cold can be 200 kPa and more after an hour on the road. Set and check pressures cold.
- **Anybody can hear the caps,** and somebody could send false readings for one, because the caps protect nothing. Reports to our receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **People:** the reports have no position, but they show when a vehicle is used. Tell the drivers what is recorded and who sees it.
- **Only for the inside** of a cab. It is not waterproof.
- **Radio rules.** The link to our receiver uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the tyre pressure reader and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 160 x 135 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

**Untested so far:** everything on real parts. First of all whether bought caps are heard at every wheel from inside a metal cab, at speed, and for how long they stay silent. Then the Bluetooth listener on a real board, which is our own small program for the chip's radio, the movement limit with an idling engine, the print and its latch in heat and vibration, the circuit board, and the battery life.

**What to improve**

- Agree on one cap with its maker, with a documented and signed message, made for your vehicles' pressures and with metal valves.
- A limit for each axle, a warning for heat, fast loss and a weak cap, and a memory for the trip.
- Power from the vehicle through a supply that is made and tested for its surges, with a cell or capacitor for 85 °C.
- An aerial outside the metal for long trailers, or a second reader.
- One circuit board with its own certified radio module, a different key in each unit, and software updates by radio.
- A moulded case in a material that passes the burning test for vehicle interiors, with a mount tested for crashes.

**What to look at for approval** (a starting point, not legal advice, so ask a test laboratory)

| For | Look at |
|---|---|
| Radio in India, for LoRa and Bluetooth | Equipment Type Approval (ETA) from the WPC wing |
| Tyre pressure monitoring | AIS 154 in India and UN Regulation 141, if you want to call it that |
| Electronics in vehicles: noise | AIS 004 Part 3 in India, UN Regulation 10 |
| Vehicle supply, shaking and heat | ISO 7637-2, ISO 16750 |
| Burning of interior materials | IS 15061, ISO 3795 |
| Battery in India | BIS registration, IS 16046, which follows IEC 62133 |
| Sending batteries, also the caps' coin cells | UN 38.3 |
| Europe | CE marking under the Radio Equipment Directive, with EN 300 220 and EN 300 328 |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/tyre_reader`](firmware/tyre_reader) | The program. `tyre_caps.h` reads the caps' messages, `ble_listener.h` works the Bluetooth radio, and `tyre_watch.h` decides about driving, low tyres and beeps. The accelerometer code comes from the [locker sensor](https://github.com/boodskap/shake-sensor). `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`firmware/cap_finder`](firmware/cap_finder) | Shows the numbers of the caps nearby |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

The caps' messages were worked out by others. We used what they published: [ra6070/BLE-TPMS](https://github.com/ra6070/BLE-TPMS), [ricallinson/tpms](https://github.com/ricallinson/tpms), [andi38/TPMS](https://github.com/andi38/TPMS) and [bkbilly/tpms_ble](https://github.com/bkbilly/tpms_ble). Product names belong to their owners, who have nothing to do with this project.

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license.
