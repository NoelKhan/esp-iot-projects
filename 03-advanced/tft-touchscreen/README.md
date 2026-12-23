# TFT touchscreen

Buttons, a slider and gauges on an ILI9341 display with XPT2046 touch, mirrored on a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Six touch buttons and a slider
- Two gauges that the buttons and the page change

## Parts and wiring

| Part                                  | Connect to        |
| ------------------------------------- | ----------------- |
| MOSI / SCK / MISO (display and touch) | GPIO 23 / 18 / 19 |
| Display CS / DC / RESET               | GPIO 15 / 2 / 4   |
| Touch CS / IRQ                        | GPIO 22 / 21      |
| Backlight                             | 3.3 V             |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Pins are `build_flags` in `platformio.ini` (`[env:esp32]`), so there is no `User_Setup.h` to edit.
3. Adjust the `map()` limits in `handleTouch()` for your panel.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bodmer/TFT_eSPI@^2.5.43`, `https://github.com/PaulStoffregen/XPT2046_Touchscreen.git#v1.4`, `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- The web page has no login: anyone on the same network can use it.
- Temperature and humidity are numbers you change with the buttons, not readings.
- The relay button and the slider only change what is on screen; no pin is driven.
- The other environments have no display flags and need their own pins.
