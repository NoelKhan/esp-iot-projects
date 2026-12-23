# Water level monitor

Measures a tank with an HC-SR04 (default), float switches or a capacitive probe, and shows level, volume and history on a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Low alert below 20 %, high alert above 90 %, with a buzzer
- Pump output, switched from the page or by `pump on` and `pump off`
- Keeps the pump off while the high alert is active, and refuses to start it. The alert ends when the level is back at 85 % or lower. The high float triggers the alert directly
- Stops the pump after 6 missed HC-SR04 readings in a row (3 seconds). The pump cannot start until there are 3 good readings in a row, also after power-on
- One history point per minute, 60 kept in RAM

## Parts and wiring

| Part                            | Connect to                                                                                           |
| ------------------------------- | ---------------------------------------------------------------------------------------------------- |
| HC-SR04 trigger / echo          | GPIO 5 / 18 (echo is 5 V: use a divider)                                                             |
| Float switches low / mid / high | GPIO 14 / 27 / 26                                                                                    |
| Capacitive probe                | GPIO 34                                                                                              |
| Buzzer                          | GPIO 25                                                                                              |
| Pump relay                      | GPIO 4, active-high module only. An active-low module works in reverse and would be on from power-up |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Choose the sensor with the `USE_...` defines. Each of the three was compiled.
3. Set `TANK_HEIGHT` and `SENSOR_OFFSET`. The volume assumes a 50 x 50 cm tank. An echo from clearly beyond the tank bottom (about 5 %) counts as a missed reading, so a height that is set too low can keep the pump off.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- The pump-off rules above compile and passed a test with simulated parts, but have not been tried on real hardware. Check them yourself before relying on them.
- **Do not rely on it to prevent an overflow.** Fit an independent cut-out.
- The pump output is for filling the tank. A pump that empties it would be blocked while the tank is full.
- The low alert does not stop the pump, so a pump that empties the tank can run dry.
- The web page has no login: anyone on the same network can use it.
- **Many sensor faults go unnoticed.** The code only sees a missing HC-SR04 echo, or one from beyond the tank bottom. A wrong distance inside the tank looks normal. A broken float switch wire reads as "not full", so that switch can no longer stop the pump. A disconnected capacitive probe gives a random level.
- If the HC-SR04 stops answering, the last level stays on screen with the status NO SENSOR. If it has not answered since power-on, the level shows 0 and the low alert sounds.
