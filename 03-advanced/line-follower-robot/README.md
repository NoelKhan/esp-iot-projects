# Line follower robot

A two-wheeled robot that follows a line with three digital infrared sensors, an L298N motor driver and PID steering.

**Status: compiles, not tested on hardware.** The `esp32`, `esp32s3` and `esp32cam` environments compiled and linked on
2026-12-24. The rules below passed a test with simulated parts, including a simulated robot on straight and curved tracks.
Nothing has been run on a real board or robot.

## What it does

- **The robot does not drive by itself after power-on.** Press the button or type `start` in the serial monitor. The wheels turn at once
- It starts only when the sensors see a line. Otherwise it says so and stays where it is
- The first touch of the button stops it too, and so does `stop` in the serial monitor. After any stop the button does nothing for one second, so a second hurried press does not start it again
- **Both motors stop after half a second without a line** and stay off until you start it again, also when the line comes back into view. Until then it keeps steering the way it last did, so short gaps are bridged
- All three sensors on the line at once count as a crossing: it goes straight on. After half a second that is no line either, and it stops. With a black line, a robot that is lifted or hangs over a table edge often looks like this
- A button that is held down or stuck at power-on does not start the robot
- The steering memory (the integral) is limited, cleared when only the centre sensor sees the line, and left alone while there is no line

## Parts and wiring

| Part                              | Connect to                                            |
| --------------------------------- | ----------------------------------------------------- |
| Sensor left / centre / right      | GPIO 32 / 33 / 34, low when it sees the line          |
| Left motor ENA (PWM) / IN1 / IN2  | GPIO 25 / 26 / 27                                     |
| Right motor ENB (PWM) / IN3 / IN4 | GPIO 14 / 12 / 13                                     |
| Push button                       | GPIO 15 and GND                                       |
| Motor supply                      | The driver's own supply, ground shared with the ESP32 |

- Take the jumpers off ENA and ENB on the L298N, or the speed cannot be controlled.
- The sensor outputs may not be higher than 3.3 V.
- GPIO 34 has no pull-up resistor inside the chip. Add 10 kOhm from GPIO 34 to 3.3 V, or a loose wire there can look like a line.
- 10 kOhm from ENA to GND and from ENB to GND keeps the motors off while the board starts or is being flashed.
- GPIO 12 is a boot strapping pin and must be low at reset.

These pins are for a classic ESP32. GPIO 15 for the button is free on all three boards, but the other pins are not:

- **ESP32-S3:** it has no GPIO 25 and uses 26, 27 and 32 for its flash. The program compiles but cannot work with these pins. Choose others before you flash it.
- **ESP32-CAM:** GPIO 25, 26, 27, 32, 33 and 34 belong to the camera and the on-board LED and are not on the pin headers. The robot needs ten pins, which is every GPIO on the headers, serial and boot pins included. Use another board.

## Set up

1. Lift the wheels off the ground for the first test.
2. Hold a line under the centre sensor and press the button. Take the line away: the wheels must stop within about half a second.
3. If a wheel turns backwards, swap its two motor wires.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Serial commands: `start` and `stop`, each followed by Enter. A line with `stop` anywhere in it stops the robot.

`baseSpeed`, `Kp`, `Ki`, `Kd`, `LINE_LOST_MS` and the pins are at the top of `src/main.cpp`.

## Limits

- **Don't rely on this to keep people safe.** If the board hangs, the motors keep their last speed. Add a switch that cuts the motor supply.
- The robot drives on for up to half a second after the line ends, and then rolls out, because the motors are not braked. In the simulation the sensors ended up about 20 cm past the end of the line, at an assumed 0.35 m/s. Keep it away from table edges and stairs. There is no sensor for obstacles.
- It cannot tell a line from something that looks like one. A dark patch, a patterned floor or a sensor that is stuck on "line" can keep it driving.
- A broken button wire is not noticed: the button then neither starts nor stops the robot. Test it before each run.
- `stop` in the serial monitor needs the USB cable. Without it, only the button, the lost line and the power switch stop the robot.
- A start marker that covers all three sensors is not a line. Put the robot just behind or in front of it.
- `esp32c5` and `esp8266` in `platformio.ini` do not build.
