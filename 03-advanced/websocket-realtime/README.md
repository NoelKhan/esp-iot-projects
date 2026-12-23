# WebSocket live dashboard

Reads its inputs once a second, pushes the latest values to every connected browser ten times a second over a WebSocket, and takes commands back.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Live charts, client count, uptime and free heap
- LED and relay switches, and a restart button
- The same data at `/api/status`

## Parts and wiring

| Part                     | Connect to                                                                                            |
| ------------------------ | ----------------------------------------------------------------------------------------------------- |
| Analog temperature input | GPIO 34                                                                                               |
| Light sensor             | GPIO 35                                                                                               |
| LED                      | GPIO 2                                                                                                |
| Relay module             | GPIO 25, active-high module only. An active-low module works in reverse and would be on from power-up |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Replace the temperature formula in `readSensors()` with the one for your sensor.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`, `bblanchon/ArduinoJson@^6.21.3`.

## Limits

- The web page has no login: anyone on the same network can use it. That includes the relay and the restart.
- Humidity is a random walk, not a reading.
- The browser needs internet access: the page loads Chart.js from a CDN.
