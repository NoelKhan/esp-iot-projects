# TFT dashboard

Draws a dashboard on a 320x240 ILI9341 with Adafruit GFX: two cards, a graph frame and a Wi-Fi icon.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Cards, bars, and an arc routine for the Wi-Fi icon
- Redraws the temperature every five seconds

## Parts and wiring

| Part            | Connect to      |
| --------------- | --------------- |
| CS / RESET / DC | GPIO 15 / 4 / 2 |
| MOSI / SCK      | GPIO 23 / 18    |
| Backlight       | 3.3 V           |

## Set up

1. Set `ssid` and `password` in `src/main.cpp`. It carries on without Wi-Fi after 10 seconds.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `adafruit/Adafruit GFX Library@^1.11.9`, `adafruit/Adafruit ILI9341@^1.6.0`.

## Limits

- All values are made up: random temperature, fixed 65 % humidity, random graph bars.
- There is no touch input. See [tft-touchscreen](../tft-touchscreen/).
