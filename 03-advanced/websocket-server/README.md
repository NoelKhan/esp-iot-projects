# WebSocket server

Shares the state of an LED and a relay with every open browser over a WebSocket.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- LED on/off with PWM brightness, relay on/off
- Ping button that shows the round trip
- The same state at `/api/state`

## Parts and wiring

| Part         | Connect to |
| ------------ | ---------- |
| LED          | GPIO 2     |
| Relay module | GPIO 5     |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- The web page has no login: anyone on the same network can use it.
- Temperature and humidity are random numbers. Replace `updateSensors()`.
