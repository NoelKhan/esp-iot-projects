# DC motor controller

Drives two DC motors through an L298N, L293D or TB6612 H-bridge, from a web page or the serial monitor.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Speed from -255 to 255 per motor, 20 kHz PWM. An L293D is rated for about 5 kHz: lower `PWM_FREQ` for it
- Forward, reverse, left, right, stop and brake
- Web page on port 80, polling `/api/status` once a second
- Serial commands: `a:100`, `b:-50`, `forward`, `reverse`, `left`, `right`, `brake`, `stop`

## Parts and wiring

| Part                             | Connect to                                            |
| -------------------------------- | ----------------------------------------------------- |
| Motor A enable (PWM) / IN1 / IN2 | GPIO 25 / 26 / 27                                     |
| Motor B enable (PWM) / IN1 / IN2 | GPIO 14 / 12 / 13                                     |
| Motor supply                     | The driver's own supply, ground shared with the ESP32 |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson@^7.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- `brake` keeps the last PWM duty, so it brakes weakly after a low speed and does nothing after `stop`. Do not use it to hold a load.
- It waits for Wi-Fi at start, so serial commands do not work until it has connected once.
- The web page has no login: anyone on the same network can use it.
- Motors keep running if Wi-Fi drops; there is no watchdog.
- Speed changes apply at once. The ramp code (`updateRamps()`) is there but never has anything to do.
- GPIO 12 is a boot strapping pin and must be low at reset.
