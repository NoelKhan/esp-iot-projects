# MAX7219 7-segment counter

Counts from 0 to 9999 on an 8-digit 7-segment module driven by a MAX7219.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Leading digits stay blank

## Parts and wiring

| Part                  | Connect to                                               |
| --------------------- | -------------------------------------------------------- |
| DIN / CLK / LOAD (CS) | GPIO 23 / 18 / 5                                         |
| Power                 | 5 V. A level shifter on the three signals is recommended |

## Set up

1. Change the pins at the top of `src/main.cpp`. Avoid GPIO 6-11, which are wired to the flash chip.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `wayoda/LedControl @ ^1.0.6`.

## Limits

- LedControl was written for AVR boards; `include/avr/pgmspace.h` forwards the one AVR header it needs.
- Only `[env:esp32]` has the include path for that header.
