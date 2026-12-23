# BLE gamepad

Appears as a Bluetooth LE gamepad and presses button 1 when you press the BOOT button.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Pairs with devices that support BLE HID gamepads

## Parts and wiring

| Part   | Connect to    |
| ------ | ------------- |
| Button | GPIO 0 (BOOT) |

## Set up

1. Add more buttons and axes with the [ESP32-BLE-Gamepad](https://github.com/lemmingDev/ESP32-BLE-Gamepad) calls.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `h2zero/NimBLE-Arduino @ ^1.4.3`, `lemmingdev/ESP32-BLE-Gamepad @ 0.5.4`.

## Limits

- One button only; no sticks.
- The library is pinned to 0.5.4 with NimBLE 1.4. Version 0.5.6 has a syntax error, and later NimBLE versions changed the callbacks.
