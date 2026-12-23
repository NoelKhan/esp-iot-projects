# Capacitive touch pads

Uses the ESP32's built-in touch inputs as five buttons, a slider or a swipe pad. Results go to the serial monitor and one LED per pad.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Measures a baseline for each pad at start
- Debounced press and release
- Tap, double tap, long press and swipe
- Serial commands: `raw`, `cal`, `slider`

## Parts and wiring

| Part                    | Connect to              |
| ----------------------- | ----------------------- |
| Pads 1-5 (wire or foil) | GPIO 4, 2, 15, 13, 12   |
| LEDs 1-5                | GPIO 16, 17, 18, 19, 21 |

## Set up

1. Adjust `TOUCH_THRESHOLD` (default 40) to your pads; `raw` prints the values.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

It uses only libraries that ship with the ESP32 Arduino core.

## Limits

- The threshold logic is for the original ESP32, where a touch lowers the reading. On the ESP32-S3 it rises.
- A double tap is reported as a tap first.
