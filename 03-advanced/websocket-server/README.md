# WebSocket server

Shares the state of an LED and a relay with every open browser over a WebSocket.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24 with PlatformIO 6.2.0 and `espressif32` 6.13.0. The commands and the page were checked on a
computer with a simulated board and browser. It has not been run on a real board, and the other environments in `platformio.ini` were not built.

## What it does

- ON and OFF buttons for the LED (with PWM brightness) and the relay. The page shows what the board confirmed, or `-`
  while disconnected
- Ping button: the reply appears in the page log. No round-trip time is calculated
- LED, relay, brightness, temperature and humidity as JSON at `/api/state`

## Parts and wiring

| Part         | Connect to                                                                                  |
| ------------ | ------------------------------------------------------------------------------------------- |
| LED          | GPIO 2                                                                                      |
| Relay module | GPIO 5, for a module that switches on when the pin is low, set `RELAY_ACTIVE_LOW` to `true` |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Commands over the WebSocket

`{"action":"set","device":"relay","on":false}`, and the same for `led`. The earlier `toggle` action is gone, because
two taps meant as "off" could cancel out and leave the relay on.

## Limits

- The relay stays on if the page is closed or Wi-Fi is lost, until OFF gets through or the board restarts. Don't
  connect a heater, a pump or anything else that is dangerous when left on.
- GPIO 5 is pulled high by the chip while an ESP32 starts, so an active-high module may switch on for a moment at
  power-up. If that matters, change `RELAY_PIN` to GPIO 25 or 26.
- The web page has no login: anyone on the same network can use it.
- Temperature and humidity are random numbers. Replace `updateSensors()`.
