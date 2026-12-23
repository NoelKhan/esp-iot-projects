# Node-RED over MQTT

Publishes JSON to an MQTT broker for a Node-RED flow, and takes commands back.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Publishes `esp32/sensors` every ten seconds, plus `esp32/status` and `esp32/events`
- Listens on `esp32/commands`, for example `{"action":"led","state":true}`
- Last-will message on `esp32/status` when the board drops off. It is retained and not cleared on reconnect, so a new subscriber can see `"online":false` for a board that is running

## Parts and wiring

| Part                    | Connect to                                                       |
| ----------------------- | ---------------------------------------------------------------- |
| LED                     | The on-board LED (GPIO 2 unless the board defines `LED_BUILTIN`) |
| Light sensor (optional) | GPIO 34                                                          |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Set `MQTT_BROKER`, and `MQTT_USER` and `MQTT_PASS` if the broker needs them.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson@^7.0.4`, `knolleary/PubSubClient@^2.8`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- MQTT runs unencrypted on port 1883, so the user name and password travel in plain text. Anyone who can publish to the broker can switch the LED or restart the board with `{"action":"reboot"}`.
- Temperature and humidity are random numbers.
- The relay and brightness commands only update the reported state; no pin is driven.
- `publishInterval` on `esp32/config` is printed, not applied.
- No flow file is included; the end of `src/main.cpp` describes one.
