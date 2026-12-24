# DC motor controller

Drives two DC motors through an L298N, L293D or TB6612 H-bridge, from a web page or the serial monitor.

**Status: compiles, not tested on hardware.** The `esp32`, `esp32s3` and `esp8266` environments compiled and linked on
2026-12-24. The rules below passed a test with simulated parts. Nothing has been run on a real board or motor.

## What it does

- Speed from -255 to 255 per motor, 20 kHz PWM. An L293D is rated for about 5 kHz: lower `PWM_FREQ` for it
- **The motors run only while the page keeps asking.** The page repeats its command four times a second. The board stops the motors one second after the last one, so also when the page is closed, the phone sleeps or Wi-Fi drops
- A slider keeps its speed while the page is open and visible. Switching to another tab or app stops the motors
- The arrow buttons drive while you hold them. Letting go anywhere, a cancelled touch or a change of window stops the motors
- After a stop, whatever caused it, nothing starts again by itself. A start that was delayed on the network and arrives after the stop is refused
- One page drives at a time. Every page can stop the motors
- The page says so when STOP has not reached the board, and keeps trying. A start that the board has not confirmed within a second is dropped, and the page then also sends STOP until it arrives, so the motors do not start later when the network returns
- STOP lets the motors turn freely. BRAKE brakes at full strength until the next command
- Serial commands work without Wi-Fi. **They end after 10 seconds**, because nothing repeats them. Change `SERIAL_RUN_MS` if you need longer

## Parts and wiring

| Part                             | Connect to                                            |
| -------------------------------- | ----------------------------------------------------- |
| Motor A enable (PWM) / IN1 / IN2 | GPIO 25 / 26 / 27                                     |
| Motor B enable (PWM) / IN1 / IN2 | GPIO 14 / 12 / 13                                     |
| Motor supply                     | The driver's own supply, ground shared with the ESP32 |

These pins are for a classic ESP32. An ESP32-S3 has no GPIO 25 and uses 26 and 27 for its flash, and an ESP8266 has none of the
three: choose other pins there. GPIO 12 is a boot strapping pin and must be low at reset.

10 kOhm from GPIO 25 to GND and from GPIO 14 to GND keeps the motors off while the board starts or is being flashed. Without them a motor may turn for a moment, or for the whole time of flashing, so switch the motor supply off before you flash.

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Lift the wheels off the ground for the first test.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Serial commands: `stop`, `brake`, `a:100`, `b:-50`, `forward`, `reverse`, `left`, `right`.

Web requests: `/api/move?dir=stop`, `/api/move?dir=brake`, `/api/status` and `/api/drive?a=100&b=-50&stops=N`. A drive request runs
for one second, repeat it to go on. `N` is the number `stops` from `/api/status`. It changes with every stop, and a request with an
old number is refused, so STOP also holds against a script. Don't read the number again just to go on. Older scripts that call `/api/motor`, or `/api/move` with a direction, no longer drive the motors.

## Limits

- **Don't rely on this to keep people safe.** If the board hangs, the motors keep their last speed. Add a switch that cuts the motor supply.
- A weak Wi-Fi link that loses more than a second of requests stops the motors. Press again to go on.
- The web page has no login: anyone on the same network can drive the motors.
- BRAKE short-circuits the motor through the driver. It slows a load down but does not hold it like a mechanical brake.
- Speed changes apply at once, there is no ramp.
- `esp32c5` and `esp32cam` in `platformio.ini` do not build.
