# PID temperature controller

Holds a temperature with a DS18B20 sensor and a PWM-driven heater, using the Arduino PID library and a web page.

**Never run a heater unattended, and fit a separate thermal fuse.** The code has no over-temperature cut-off. See Limits.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Setpoint from 20 to 100 C and a live chart on the page
- Gains through `/api/tunings?kp=2&ki=0.5&kd=1`. The page's Kp/Ki/Kd boxes are refreshed every second, which overwrites what you type
- A simple relay auto-tune. When it finishes it applies its gains and starts PID, even if PID was off before
- The Stop button and `/api/pid?enable=false` stop both PID and a running auto-tune
- Heater off when the sensor stops answering, and whenever neither PID nor auto-tune is running
- An auto-tune that times out (15 minutes) or loses its sensor switches the heater and PID off
- Targets and gains that are not numbers are refused, and so are gains with both `kp` and `ki` at 0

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

- The heater-off rules above compile and passed a test with simulated parts, but have not been tried on real hardware. Check them yourself before relying on them.
- **Not safe for an unattended heater.** There is no over-temperature cut-off, and the code cannot detect a sensor that has come loose from the heater but still answers, or a MOSFET that fails switched on. Use a separate thermal fuse.
- While the sensor is not answering, the page keeps showing the last temperature (0 C if there never was one). If PID was on, heating resumes when the sensor answers again.
- A DS18B20 with a bad supply wire can keep answering 85 C, its power-on value. With a target above 85 C the heater would then stay on.
- The web page has no login: anyone on the same network can use it.
- Auto-tune is rough. It times half an oscillation as if it were a full one, so Ki comes out about twice too high and Kd about half, and it uses a fixed estimate for the amplitude. Watch the first run with new gains.
- 1 kHz PWM suits a MOSFET, not a zero-cross solid-state relay.
