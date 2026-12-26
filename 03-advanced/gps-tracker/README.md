# GPS tracker

Reads a NEO-6M or NEO-7M GPS module and shows position, speed and track on a Google Maps page served by the ESP32.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Logs a point every 5 seconds while moving faster than 1 km/h, also without Wi-Fi
- Says so when the GPS signal is lost, and shows the last known position
- Distance, top speed and altitude
- GPX download at `/api/gpx`, clear the track with the button on the page

## Parts and wiring

| Part      | Connect to    |
| --------- | ------------- |
| GPS TX    | GPIO 16       |
| GPS RX    | GPIO 17       |
| GPS power | 3.3 V, ground |

## Set up

1. Set `WIFI_SSID`, `WIFI_PASSWORD` and your own `WEB_PASSWORD` (8 characters or more) in `src/main.cpp`.
2. Replace `YOUR_API_KEY` in the page with a Google Maps JavaScript API key.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `mikalhart/TinyGPSPlus@^1.1.0`, `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- The web page asks for a login: user `admin`, with your `WEB_PASSWORD`. While that is still `changeme` or shorter than 8
  characters, it refuses everything.
- It uses plain HTTP. Someone who can record the traffic can reuse a login, so don't open it to the internet.
- Scripts have to send a `POST` to `/api/clear` with the login and the header `X-Web-UI: 1`.
- Up to 500 points, in RAM only: a reset loses the track.
- The JSON and GPX replies are built in memory, so a full track may run out of heap.
