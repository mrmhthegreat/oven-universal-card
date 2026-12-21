# Oven Universal Card

An STM32-based controller card for a small oven. It sets a cooking timer with a single button, drives a heating output through a relay or MOSFET, watches the door, gives audible feedback, and shows the remaining time on a 3-digit 7-segment display.

> **Status:** prototype, tested on hardware (April 2024). This controls mains-powered heating elements. Read the [Safety](#safety) section before building it.

## Demo

| Working demo | PCB walkthrough |
|---|---|
| [demo-working.mp4](docs/media/demo-working.mp4) | [demo-pcb.mp4](docs/media/demo-pcb.mp4) |

## Features

- **One-button timer**: each press adds 30 seconds.
- **Auto-start**: heating begins after 2 seconds with no further presses.
- **Door sensor**: opening the door pauses the cycle.
- **Stop button**: first press pauses, a second press (or holding it) resets.
- **Buzzer**: beep on button press, and a beep each second for the last 3 seconds.
- **3-digit 7-segment display**: seconds below 1 minute (`45`), then `M.SS` (`1.30`, `12.05`).
- **Status LED**: on while the cycle is running.

## Firmware variants

Each variant is its own Arduino sketch folder, because the Arduino IDE requires the folder and `.ino` name to match.

| Sketch | What it does |
|---|---|
| [`firmware/OvenUniversalCard_Bulb`](firmware/OvenUniversalCard_Bulb/OvenUniversalCard_Bulb.ino) | Drives the bulb output on **PB7** while a cycle runs. The bulb also lights when the door is open (oven lamp). |
| [`firmware/OvenUniversalCard_Grill`](firmware/OvenUniversalCard_Grill/OvenUniversalCard_Grill.ino) | Timer, display, door and buzzer logic with a mode button on **PB7**. See [Known limitations](#known-limitations): the grill output is not wired up in code yet. |

## Hardware

- **MCU**: STM32F103C8 "Blue Pill" (or any board supported by STM32duino)
- **Display**: 3-digit common-anode 7-segment, with current-limiting resistors on the segments
- **Buttons**: active-LOW start and stop buttons
- **Door switch**: reads HIGH when the door is open
- **Buzzer**: active piezo buzzer
- **Output**: relay or MOSFET module for the bulb / heating element

### Pin mapping

| Function | Pin | Notes |
|---|---|---|
| Start button | PA9 | Active LOW |
| Stop button | PA10 | Active LOW |
| Door sensor | PA11 | HIGH = door open |
| Bulb output (Bulb sketch) | PB7 | HIGH = on |
| Mode button (Grill sketch) | PB7 | Active LOW |
| Start LED | PB6 | On while running |
| Buzzer | PB5 | HIGH = on |
| Digit 1 / 2 / 3 | PA0 / PA3 / PA4 | Common anodes |
| Segments A, B, C, D, E, F, G, DP | PA1, PA5, PA14, PB3, PB4, PA2, PA13, PA15 | See note below |
| Auxiliary output | PB1 | Driven HIGH at boot |

> **Note on PA13, PA14, PA15, PB3, PB4:** these are SWD/JTAG debug pins. Using them for the display means an ST-Link may stop working after the first upload; flash through the USB/serial bootloader instead. PA11 is also the USB D- line, so USB is unavailable while the door sensor is connected.

## Getting started

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and add STM32 support (**STM32duino**, "STM32 MCU based boards" in the Boards Manager).
2. Install the **SevSeg** library (Library Manager, "SevSeg" by Dean Reading).
3. Select **Tools → Board → STM32 boards → Generic STM32F103C series**, then your chip variant (for example F103C8).
4. Select an upload method (STM32CubeProgrammer or serial).
5. Open the sketch folder you want, then **Upload**.

## Usage

| Goal | Steps |
|---|---|
| Set 10 minutes | Press Start 20 times, about once per second. It auto-starts 2 s after the last press. |
| Pause | Press Stop once (output off, timer frozen). |
| Resume | Press Start. |
| Cancel | Press Stop twice, or hold it for half a second. |
| Open door mid-cycle | Cycle pauses. Close the door and press Start to resume. |

Presses faster than about 0.5 s apart are ignored (debounce), and a press more than 1.9 s after the previous one does not add time, so keep a steady rhythm.

## How it works

The code is a cooperative loop with no blocking delays (except a short startup beep in the Bulb sketch). Every pass it reads the door, start and stop inputs, advances the countdown, and refreshes the multiplexed display.

1. **Idle**: display shows `0`.
2. **Set time**: each Start press adds 30 s.
3. **Auto-start**: 2 s after the last press the cycle starts.
4. **Running**: output on, timer counts down, status LED on.
5. **Last 3 s**: the buzzer sounds each second.
6. **Done**: output off, reset to idle.

Key functions: `handleStartButton`, `handleStopButton`, `handleDoorButton`, `handleCountdown`, `handleDisplay`, plus the helpers `startSystem`, `pauseSystem`, `resumeSystem`, `resetSystem`.

## Known limitations

- The **Grill sketch does not drive a heating output yet**. The mode button toggles an internal flag only, so only the timer, display and buzzer work in that sketch.
- **Combined (Bulb + Grill) mode is not implemented yet.**
- Buttons are read with `INPUT` (no internal pull-up), so external pull-up resistors are required.
- The display refreshes the value once per second and can lag the real countdown by up to a second.
- No over-temperature protection or hardware watchdog.

## Troubleshooting

| Issue | Check |
|---|---|
| Timer doesn't increase | Start button wiring on PA9 and its pull-up. Press about once per second. |
| Blank display | Digit/segment wiring, common-anode type, segment resistors. |
| Buzzer silent | Wiring on PB5 and that it is an *active* buzzer. |
| Door seems inverted | PA11 must read HIGH when open. |
| Output never switches | PB7 wiring and relay/MOSFET supply voltage. |
| Can't re-flash with ST-Link | Debug pins are used by the display. Use the bootloader. |

## Safety

This project switches mains voltage. Use a properly rated, isolated relay or SSR, fuse the supply, keep mains and low-voltage wiring separated, and add an independent thermal cutoff. Never leave a prototype unattended while heating. You build and use it at your own risk.

## Roadmap

- [ ] Implement Grill output and Combined mode in a single sketch
- [ ] Door-close auto-resume option
- [ ] Debounced, edge-triggered button handling
- [ ] Schematic and PCB files in `docs/`

## License

[MIT](LICENSE) © Hassaan Ahmad

## Author

Hassaan Hamd, mrmhthegreat@gmail.com
