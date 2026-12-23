# LVGL touch GUI

An LVGL 8 demo screen on a 320x240 ILI9341 with an XPT2046 touch controller: a temperature arc, a humidity box and two buttons.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Display and touch drivers connecting TFT_eSPI to LVGL
- Buttons that change colour and label when touched

## Parts and wiring

| Part                                  | Connect to        |
| ------------------------------------- | ----------------- |
| MOSI / SCK / MISO (display and touch) | GPIO 23 / 18 / 19 |
| Display CS / DC / RESET               | GPIO 15 / 2 / 4   |
| Touch CS                              | GPIO 21           |
| Backlight                             | 3.3 V             |

## Set up

1. Pins and LVGL options are `build_flags` in `platformio.ini` (`[env:esp32]`), so there is no `User_Setup.h` or `lv_conf.h` to edit.
2. Replace `calData` with values from TFT_eSPI's touch calibration example.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `lvgl/lvgl@^8.3.11`, `bodmer/TFT_eSPI@^2.5.43`.

## Limits

- The readings are random, the status bar text is fixed, and the buttons only print to serial.
- Only `[env:esp32]` has the display flags and libraries; the other environments will not build as they are.
