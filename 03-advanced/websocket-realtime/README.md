# WebSocket live dashboard

Reads its inputs once a second, pushes the latest values to every connected browser ten times a second over a WebSocket, and takes commands back.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24 with PlatformIO 6.2.0 and `espressif32` 6.13.0. The commands and the page were checked on a
computer with a simulated board and browser. It has not been run on a real board, and the other environments in `platformio.ini` were not built.

## What it does

- Live charts, client count, uptime and free heap
- ON and OFF buttons for the LED and the relay, and a restart button. The page shows what the board confirmed, or `-`
  while disconnected
- The same data at `/api/status`

## Parts and wiring

| Part                     | Connect to                                                                                   |
| ------------------------ | -------------------------------------------------------------------------------------------- |
| Analog temperature input | GPIO 34                                                                                      |
| Light sensor             | GPIO 35                                                                                      |
| LED                      | GPIO 2                                                                                       |
| Relay module             | GPIO 25, for a module that switches on when the pin is low, set `RELAY_ACTIVE_LOW` to `true` |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Replace the temperature formula in `readSensors()` with the one for your sensor.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`, `bblanchon/ArduinoJson@^6.21.3`.

## Commands over the WebSocket

`{"command":"relay","value":true}` or `false`, and the same for `led`. The value must be a real `true` or `false`: the
text `"off"` is refused and changes nothing.

## Limits

- The relay stays on if the page is closed or Wi-Fi is lost, until OFF gets through or the board restarts. Don't
  connect a heater, a pump or anything else that is dangerous when left on.
- The web page has no login: anyone on the same network can use it. That includes the relay and the restart.
- Humidity is a random walk, not a reading.
- The browser needs internet access: the page loads Chart.js from a CDN.
