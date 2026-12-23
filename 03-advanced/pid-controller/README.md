# PID temperature controller

Holds a temperature with a DS18B20 sensor and a PWM-driven heater, using the Arduino PID library and a web page.

**The heater can stay on at full power when something goes wrong. Never run it unattended, and fit a separate thermal fuse.** See Limits.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Setpoint from 20 to 100 C and a live chart on the page
- Gains through `/api/tunings?kp=2&ki=0.5&kd=1`. The page's Kp/Ki/Kd boxes are refreshed every second, which overwrites what you type
- A simple relay auto-tune

## Parts and wiring

| Part          | Connect to                                                                                                  |
| ------------- | ----------------------------------------------------------------------------------------------------------- |
| DS18B20 data  | GPIO 4, with a 4.7 kOhm pull-up to 3.3 V                                                                    |
| Heater MOSFET | GPIO 25 (1 kHz PWM), with a 10 kOhm pull-down from gate to ground so it stays off during reset and flashing |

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

- **Not safe for an unattended heater.** If the sensor disconnects, the last temperature is reused and the heater can stay on. If no sensor is found at power-up, the temperature reads 0 C, so starting PID or auto-tune drives the heater to full power. There is no over-temperature cut-off. Use a separate thermal fuse.
- **An auto-tune that times out (15 minutes) can leave the heater on at full power** while the page shows PID and auto-tune off. To switch it off, open `/api/pid?enable=false` or cut the heater's power.
- The web page has no login: anyone on the same network can use it.
- Auto-tune is rough. It times half an oscillation as if it were a full one, so Ki comes out about twice too high and Kd about half, and it uses a fixed estimate for the amplitude. Check its gains before using them. Turning PID off does not stop a running auto-tune.
- 1 kHz PWM suits a MOSFET, not a zero-cross solid-state relay.
