# PWM motor control

Drives one DC motor through an L298N H-bridge from a slider on a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The rules below passed a test with simulated parts. Nothing has been run on a real board or motor.

## What it does

- Speed from -255 to 255 with a slider, 5 kHz PWM
- **The motor runs only while the page keeps asking.** The page repeats the speed four times a second. The board stops the motor one second after the last one, so also when the page is closed, the phone sleeps or Wi-Fi drops
- The slider keeps its speed while the page is open and visible. Switching to another tab or app stops the motor
- After a stop, whatever caused it, nothing starts again by itself. A start that was delayed on the network and arrives after the stop is refused
- One page drives at a time. Every page can stop the motor
- The page shows the speed the board reports. It says so when STOP has not reached the board, and keeps trying
- STOP lets the motor turn freely. BRAKE brakes at full strength until the next command

## Parts and wiring

| L298N        | Connect to                                   |
| ------------ | -------------------------------------------- |
| ENA (speed)  | GPIO 25. Take the jumper off ENA             |
| IN1 / IN2    | GPIO 26 / 27                                 |
| OUT1 / OUT2  | The motor                                    |
| Motor supply | Its own supply that suits the motor          |
| GND          | Motor supply ground and ESP32 ground, joined |

## Set up

1. Set `ssid` and `password` in `src/main.cpp`.
2. Make sure the motor can turn freely for the first test.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud, shows the address of the page
```

Web requests: `/motor?speed=100` (runs for one second, repeat it to go on), `/motor?speed=0`, `/motor?speed=0&brake=1`, `/status`.

## Limits

- **Don't rely on this to keep people safe.** If the board hangs, the motor keeps its last speed. Add a switch that cuts the motor supply.
- The web page is the only control. Without Wi-Fi the motor cannot be started.
- A weak Wi-Fi link that loses more than a second of requests stops the motor. Move the slider again to go on.
- The web page has no login: anyone on the same network can drive the motor.
- BRAKE short-circuits the motor through the driver. It slows a load down but does not hold it like a mechanical brake.
- Speed changes apply at once, there is no ramp.
- The other environments in `platformio.ini` (`esp32s3`, `esp32c5`, `esp32cam`, `esp8266`) do not build.
