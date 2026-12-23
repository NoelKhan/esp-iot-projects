# Web server

A web page that switches an LED and a relay and shows memory, uptime and Wi-Fi strength, live over a WebSocket.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The relay commands were checked on a computer with a simulated board. It has not been run on a real
board, and the other environments in `platformio.ini` were not built.

## Parts and wiring

| Part         | Connect to                                                                                  |
| ------------ | ------------------------------------------------------------------------------------------- |
| LED          | GPIO 2 (the built-in LED on many boards)                                                    |
| Relay module | GPIO 5. For a module that switches on when the pin is low, set `RELAY_ACTIVE_LOW` to `true` |

Check the relay with nothing connected to it first: it should be off at power-up and off after the OFF button. If it
is the other way round, change `RELAY_ACTIVE_LOW`.

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Flash the board and open the address it prints in the serial monitor.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson`, `esp32async/ESPAsyncWebServer`, `esp32async/AsyncTCP`.

## Limits

- There is no password. Anyone on the same network can switch the relay.
- The relay stays on if the page is closed or Wi-Fi is lost, until OFF gets through or the board restarts. Don't
  connect a heater, a pump or anything else that is dangerous when left on.
- GPIO 5 is pulled high by the chip while an ESP32 starts, so an active-high module may switch on for a moment at
  power-up. If that matters, change `RELAY_PIN` to GPIO 25 or 26.
