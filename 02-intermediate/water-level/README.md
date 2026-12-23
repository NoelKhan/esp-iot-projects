# Water level monitor

Measures a tank with an HC-SR04 (default), float switches or a capacitive probe, and shows level, volume and history on a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Low alert below 20 %, high alert above 90 %, with a buzzer
- Pump output, switched from the page or by `pump on` and `pump off`
- Stops a running pump at the high alert
- One history point per minute, 60 kept in RAM

## Parts and wiring

| Part                            | Connect to                               |
| ------------------------------- | ---------------------------------------- |
| HC-SR04 trigger / echo          | GPIO 5 / 18 (echo is 5 V: use a divider) |
| Float switches low / mid / high | GPIO 14 / 27 / 26                        |
| Capacitive probe                | GPIO 34                                  |
| Buzzer                          | GPIO 25                                  |
| Pump relay                      | GPIO 4                                   |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Choose the sensor with the `USE_...` defines. Each of the three was compiled.
3. Set `TANK_HEIGHT` and `SENSOR_OFFSET`. The volume assumes a 50 x 50 cm tank.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- The web page has no login: anyone on the same network can use it.
- If the sensor stops answering, the last level stays on screen and a running pump is not stopped.
- The smoothed level starts at 0, so a low alert at power-on is normal.
