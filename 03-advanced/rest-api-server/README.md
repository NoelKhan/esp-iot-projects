# REST API server

A JSON API on the ESP32 with an API key: read sensors, manage a list of up to ten devices and switch an LED. `/` serves a page that documents and calls each endpoint.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- `GET /api/status` (no key needed) and `GET /api/sensors`
- `GET` and `POST /api/devices`; `GET`, `PUT` and `DELETE /api/devices/<id>`
- `POST /api/led` with `{"action":"on"}`, `off` or `toggle`

## Parts and wiring

| Part          | Connect to |
| ------------- | ---------- |
| LED           | GPIO 2     |
| Analog sensor | GPIO 34    |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Change `API_KEY`. The buttons on the page send the placeholder key, so they stop working once you do; use curl (examples at the end of `src/main.cpp`) and don't paste the real key into the page, which anyone can open.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- Plain HTTP: the key travels unencrypted. It is also printed on the serial port.
- Devices are records in RAM; their `state` does not switch any pin.
- `sensor2` is a random number.
- Request bodies are read as a single packet, so keep them small.
