# Servo controller

Moves up to four hobby servos from a web page or the serial monitor, smoothly and one step at a time.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The commands were checked on a computer with simulated servos. It has not been run on a real board, and
the other environments in `platformio.ini` were not built.

## What it does

- A slider for each servo, one for all of them, and the presets center, wave, sweep and random
- A new command from the page interrupts a running preset. A serial command waits until it has finished
- Angles must be whole numbers from 0 to 180. Anything else is refused and nothing moves

| Serial command, then Enter | Effect                |
| -------------------------- | --------------------- |
| `s1:90`                    | Servo 1 to 90 degrees |
| `all:45`                   | All servos to 45      |
| `center`, `wave`, `sweep`  | Run that preset       |

## Parts and wiring

| Part                    | Connect to                                                          |
| ----------------------- | ------------------------------------------------------------------- |
| Servo 1, 2, 3, 4 signal | GPIO 13, 12, 14, 27                                                 |
| Servo power             | A separate 5 V supply, with its ground joined to the board's ground |

GPIO 12 must be low while an ESP32 starts. If the board does not boot with servo 2 connected, use another pin.

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Flash the board and open the address it prints in the serial monitor.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

## Limits

- All servos jump to 90 degrees when the board starts, at full speed. Keep fingers and linkages clear.
- Nothing works until the board has joined Wi-Fi, serial commands included.
- There is no password. Anyone on the same network can move the servos.
- The board does not know where a servo really is, or whether it is blocked.
