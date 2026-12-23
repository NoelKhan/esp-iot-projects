# HUB75 RGB matrix

Fills a 64x32 HUB75 RGB panel with red, green and blue, then prints one line of text, using the I2S DMA driver.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- A short test pattern to check the wiring; `loop()` is empty

## Parts and wiring

| Part           | Connect to                             |
| -------------- | -------------------------------------- |
| R1 / G1 / B1   | GPIO 25 / 26 / 27                      |
| R2 / G2 / B2   | GPIO 14 / 12 / 13                      |
| A / B / C / D  | GPIO 23 / 19 / 5 / 17                  |
| LAT / OE / CLK | GPIO 4 / 15 / 16                       |
| Panel power    | 5 V from its own supply, ground shared |

## Set up

1. Change width, height and chain length in `HUB75_I2S_CFG`. A 64x64 panel also needs an E pin.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `mrfaptastic/ESP32 HUB75 LED MATRIX PANEL DMA Display @ ^3.0.0`, `adafruit/Adafruit GFX Library @ ^1.11.11`.

## Limits

- These are the library's default pins; the sketch does not set its own.
- The text is wider than one 64 pixel panel and may wrap.
