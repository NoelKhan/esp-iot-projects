# Light with Matter-style state (simulated)

A light with on/off, brightness, hue and saturation, controlled by a button and serial commands that stand in for a Matter controller. **It does not speak Matter** and cannot be added to Apple Home, Google Home or Alexa. For a real device use the Matter library in Arduino core 3.x, or Espressif's esp-matter SDK.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Callbacks shaped like Matter's On/Off, Level Control and Color Control clusters
- The BOOT button toggles the light
- Serial commands: `on`, `off`, `b:0-254`, `h:0-359`, `s:0-254`, `status`

## Parts and wiring

| Part   | Connect to              |
| ------ | ----------------------- |
| LED    | GPIO 2 (PWM brightness) |
| Button | GPIO 0 (BOOT)           |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- The pairing code it prints is a fixed example and pairs with nothing.
- Hue and saturation are stored and printed, but a single-colour LED cannot show them.
