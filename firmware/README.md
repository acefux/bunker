# Irrigation controller (Node 1, UNO version)

> **Do not load or wire this up. It is for the wrong board.** The live irrigation controller is an ESP32 running
> ESPHome. This UNO version was written by mistake and is kept only as a reference for the screen layout.

UNO R3 + 4-channel relay board + TJC3224T028 2.8" touchscreen, in the Hammond 1591XXF box.
It runs the dashboard's P0-P3 timetable for Rooms A and B on its own, with no network.
It does not talk to the dashboard or Home Assistant.

![Screen pages](screens.png)

## Before you start

**Do sections 1 to 3 with the mains plug out and in sight, and the pump and valves disconnected.** Power the
UNO, screen and relay board only from a computer, through the UNO's USB socket. Never plug the box into the wall
with its lid off.

## 1. Prepare the screen (once)

The UNO draws every page. The screen itself only needs a blank page and two fonts.

**TJC screens need the "USART HMI" editor from tjc1688.com (Windows).** The English
Nextion Editor only accepts NX models and refuses this one.

1. New project > model **TJC3224T028_011** > display direction **90** (landscape, 320 x 240).
2. Font tool: make a **16 px** high ASCII font, then a **32 px** high ASCII font, both bold
   and fixed width. They must be font **0** (16 px) and font **1** (32 px), in that order.
3. Leave page 0 empty. Compile.
4. Copy the one `.tft` file to a FAT32 microSD card (32 GB or smaller, nothing else on it).
   Power the screen with the card in, wait until it says it is done, power off, remove the card.

If the picture is upside down in the lid, choose 270 in place of 90 and repeat.

## 2. Wire it

**The box must be unplugged from the wall.** It has mains inside. Unplug the USB cable too while you change wires.

| From | To |
|---|---|
| Screen +5V | UNO 5V, or better the 5 V supply directly |
| Screen GND | GND, shared with the UNO |
| Screen TX | D2 |
| Screen RX | D3 |
| Relay IN1 pump | D4 |
| Relay IN2 recirculation valve | D5 |
| Relay IN3 Room A solenoid | D6 |
| Relay IN4 Room B solenoid | D7 |
| DS3231 clock module SDA / SCL | A4 / A5 (plus 5V and GND) |
| Float switch, optional | D8 to GND, closed while there is water |

The relay pins and order are guesses: compare them with your existing ribbon cable, and change
`irrigation_controller/config.h` to match.

The DS3231 module costs a few dollars and is strongly recommended. Without it the clock is lost in
every power cut, and **nothing is watered until someone sets it again**. The UNO's own timing can also drift
by minutes a day.

## 3. Load and test the sketch

Open `irrigation_controller/irrigation_controller.ino` in the Arduino IDE, choose Arduino UNO, upload.
No extra libraries are needed.

Still on USB power only, with the pump and valves **disconnected**, listen for the relays: MANUAL > ROOM A should click the
Room A relay, then the pump relay one second later. Then set the clock, both rooms' values, and turn AUTO on.
It starts with AUTO off.

Then unplug the USB cable, reconnect the pump and valves, close the lid, and only then plug into a GFCI outlet.

## How it behaves

- The pump only runs with a valve open, one path at a time, and never longer than 10 minutes.
- If both rooms are due together, they water one after the other. A shot also waits for a manual run to end.
- STOP ends the current run. AUTO OFF stops everything until it is turned on again.
- Shot length 0 turns a room off.
- A shot missed during a power cut is skipped, not made up later.
- If the screen fails, watering carries on.

**These are software limits, and there is no daily limit.** The 10 minutes is per run: long shots set close together can
run the pump for most of the day. A relay can also weld shut. So fit a high-water or leak cutoff that
breaks the pump's power by itself, and test it before you leave the pump unattended. The optional float switch on D8
doesn't do that job: it only senses a low tank, and works through this code.

## Fault finding

Serial Monitor at 115200 baud reports `screen: no reply` (check TX/RX aren't swapped) and `screen: error 4`
(a font is missing from the screen project).

## Tests

`test/run.sh` runs the real sketch against a simulated screen, clock and relay board (needs g++).
