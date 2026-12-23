# PID temperature controller

Holds a temperature with a DS18B20 sensor and a PWM-driven heater, using the Arduino PID library and a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Setpoint from 20 to 100 C, live chart, Kp/Ki/Kd from the page
- A simple relay auto-tune

## Parts and wiring

| Part          | Connect to                               |
| ------------- | ---------------------------------------- |
| DS18B20 data  | GPIO 4, with a 4.7 kOhm pull-up to 3.3 V |
| Heater MOSFET | GPIO 25 (1 kHz PWM)                      |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Tune `DEFAULT_KP`, `DEFAULT_KI` and `DEFAULT_KD` for your heater.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `milesburton/DallasTemperature@^3.11.0`, `paulstoffregen/OneWire@^2.3.8`, `br3ttb/PID@^1.2.1`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- **Not safe for an unattended heater.** If the sensor disconnects, the last temperature is reused and the heater can stay on. There is no over-temperature cut-off. Use a separate thermal fuse.
- The web page has no login: anyone on the same network can use it.
- Auto-tune measures the period but uses a fixed estimate for the amplitude, so treat its gains as a starting point. Turning PID off does not stop a running auto-tune.
- 1 kHz PWM suits a MOSFET, not a zero-cross solid-state relay.
