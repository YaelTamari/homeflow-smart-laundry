# HomeFlow — Smart Laundry Assistant

[![CI](https://github.com/YaelTamari/homeflow-smart-laundry/actions/workflows/ci.yml/badge.svg)](https://github.com/YaelTamari/homeflow-smart-laundry/actions/workflows/ci.yml)

An Arduino Uno system that tracks the household laundry cycle end to end: it measures how full the basket is, detects when the washer is loaded, schedules a wash by **desired finish time**, and reminds people to unload wet laundry. Alerts are only raised when someone is home, and never during quiet hours.

![HomeFlow demo](docs/media/demo.jpg)

https://github.com/user-attachments/assets/25cf8b41-439a-473c-b2d9-45925723289b



## Features

- **Basket fill monitoring**: ultrasonic ranging with a median filter, reported as a percentage. The "full" alert requires three consecutive readings, so a hand passing over the basket is ignored. Hysteresis at 70 % / 50 % prevents flicker.
- **Washer state machine**: `EMPTY → LOADED → SCHEDULED → WASHING → SPINNING → DONE`.
- **Finish-time scheduling**: the user picks *when the laundry should be ready*, and the start time is derived so wet laundry waits as little as possible.
- **Presence-aware alerts**: a PIR sensor gates the buzzer, and urgent reminders repeat. Quiet hours (23:00–07:00) and snooze are supported.
- **Evening prompt**: at 22:00, if the basket is at least 30 % full, the system asks whether to wash tonight.
- **Fault tolerance**: sensor faults are detected and recovered from automatically, with a manual override.
- **Runtime calibration**: calibration is done over serial and persisted to EEPROM.
- **Fully non-blocking**: no `delay()` in the main loop, with interrupt-driven inputs and atomic ISR hand-off.
- **Host-side test suite**: the unmodified firmware is exercised on a PC against hardware fakes.

## Hardware

| Component | Pin(s) |
|---|---|
| HC-SR04 ultrasonic sensor (basket) | TRIG D7, ECHO D8 |
| HC-SR04 ultrasonic sensor (washer) | TRIG D9, ECHO D10 |
| PIR motion sensor | D2 (INT0) |
| Push button (acknowledge) | D3 (INT1, pull-up) |
| IR receiver + NEC remote | D4 |
| Green / red status LEDs | D11 / D12 (via `PORTB`) |
| Passive buzzer | D13 |
| 16×2 LCD, I²C backpack | SDA A4, SCL A5 (addr `0x27`) |

## Architecture

A strict layered design: each module depends only on the layers below it, and only the HAL touches hardware.

| Layer | Modules | Responsibility |
|---|---|---|
| 5 | `HomeFlow.ino` | Composition root, cooperative scheduler |
| 4 | `ui`, `console` | LCD/remote/button interaction, serial interface |
| 3 | `basket`, `washer`, `tasks`, `notifier` | Domain logic and alert policy |
| 2 | `clock`, `settings` | Software clock, EEPROM persistence |
| 1 | `hal` | Pins, interrupts, drivers |
| 0 | `config.h` | Pin map, thresholds, timing |

```mermaid
stateDiagram-v2
    direction LR
    [*] --> EMPTY
    EMPTY --> LOADED: load detected
    LOADED --> EMPTY: unloaded
    LOADED --> SCHEDULED: finish time confirmed
    SCHEDULED --> LOADED: cancel
    SCHEDULED --> WASHING: start time reached
    WASHING --> SPINNING: final 10 min
    SPINNING --> DONE: finish time reached
    DONE --> EMPTY: laundry removed
```

## Getting Started

1. Install the **Arduino IDE** and the libraries **LiquidCrystal I2C** and **IRremote** (v4.x) from the Library Manager.
2. Open `firmware/HomeFlow/HomeFlow.ino` and upload it to an Arduino Uno.
3. Open the Serial Monitor at **115200 baud**, with line ending set to *Newline*, and type `HELP`.

Demo mode is enabled by default: one real second equals one simulated minute.

### Calibration

Place each sensor in its reference state and record the reading:

```
CAL BASKET EMPTY    CAL BASKET FULL
CAL WASHER EMPTY    CAL WASHER LOADED
CAL SHOW            CAL RESET
```

### Serial Commands

| Command | Description |
|---|---|
| `STATUS` | Current time, washer state, basket fill, open tasks |
| `TIME hh:mm` | Set the clock |
| `READY hh:mm` / `READY NOW` | Schedule a cycle by finish time |
| `PROG 1-3` | Select program (30 / 90 / 120 min) |
| `PRESET A\|B hh:mm` | Configure remote shortcut presets |
| `CANCEL` | Cancel a scheduled cycle |
| `DEMO ON\|OFF` | Toggle accelerated time |
| `FAULT SENSOR` / `RESET` | Inject / clear a washer sensor fault |
| `MOTION` | Simulate a PIR motion event (test alerts without hardware) |
| `DIAG` / `DIAG RESET` | Worst-case loop time and free SRAM (and reset the maximum) |

State transitions are logged as `EVT ...` lines (for example, `EVT WASHER DONE`).

### Diagnostics

`STATUS` ends with a diagnostics line, which is also available on its own via `DIAG`:

```
DIAG loop_max_us=<worst-case main-loop duration> free_ram=<bytes between heap and stack>
```

The main loop never blocks for user input. Its longest step is ultrasonic ranging, which is bounded by `ECHO_TIMEOUT_US` per ping. Interrupt-to-handler latency is logged as `EVT PRESENCE_LAT_MS` and `EVT BTN_LAT_US`. For memory, all constant strings live in flash (`F()` / `PSTR`), there is no dynamic allocation, and LCD writes are cached to skip redundant I²C traffic.

### Remote Control

| Key | Action |
|---|---|
| `PLAY` | Open the finish-time editor / confirm / answer "yes" |
| `0`–`9` | Enter finish time as `HHMM` |
| `PREV` / `NEXT` | Presets A (07:00) / B (18:00) |
| `MENU` | Cycle wash program |
| `C` | Cancel / back / answer "no" |
| `−` | Snooze alerts for one hour (up to 3 times) |

## Testing

```bash
make -C test
```

17 scenario tests cover presence-gated alerts, obstruction filtering, the full wash cycle, finish-time clamping, the evening prompt, quiet hours, basket hysteresis, sensor fault recovery, remote input, serial input validation, calibration, and the `MOTION` / `DIAG` commands.

## Simulation

`simulation/` contains the [Wokwi](https://wokwi.com) wiring diagram. See [simulation/README.md](simulation/README.md).

## Project Structure

```
firmware/HomeFlow/   Arduino sketch (all modules)
test/                Host-side test harness and hardware fakes
simulation/          Wokwi diagram and library list
docs/                Media
.github/workflows/   Continuous integration
```

## Team

Yael Tamari · Tamar Mizrahi · Noa Galer
Embedded Systems final project.

## License

[MIT](LICENSE)
