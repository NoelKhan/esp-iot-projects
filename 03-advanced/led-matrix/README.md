# MAX7219 LED matrix

Shows text, two icons and a clock on four chained 8x8 MAX7219 modules, controlled from a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Message, speed, brightness and 16 text effects
- Heart and smiley icons, and the NTP time (UTC)

## Parts and wiring

| Part  | Connect to                                               |
| ----- | -------------------------------------------------------- |
| DIN   | GPIO 23                                                  |
| CLK   | GPIO 18                                                  |
| CS    | GPIO 15                                                  |
| Power | 5 V. A level shifter on the three signals is recommended |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Set `MAX_DEVICES`, and `HARDWARE_TYPE` if the picture is mirrored or rotated.
3. The clock is UTC; change `configTime()` for your zone.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `majicdesigns/MD_Parola@^3.7.3`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- The web page has no login: anyone on the same network can use it.
- The clock shows the time when you press the button, it does not tick.
- The snake functions are not connected to any input.
