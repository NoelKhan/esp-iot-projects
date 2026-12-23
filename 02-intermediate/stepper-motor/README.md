# Stepper motor axis with G-code commands

Drives one linear axis with an A4988 or DRV8825 driver from the serial monitor: homing, moves in mm and a demo. It uses the AccelStepper library.

**Status: compiles, not tested on hardware.** The `esp32`, `esp32s3`, `esp32cam` and `esp8266` environments compiled and
linked on 2026-12-24. The rules below passed a test with a simulated axis. Nothing has been run on a real motor.

## What it does

- `M18` stops the motor at once and switches the driver off, also during homing and the demo
- Homing gives up and switches the driver off if the endstop does not appear within one axis length, stays pressed after backing off, or the whole run takes too long
- The driver is off at power-on. Moves are refused until you send `M17` and then home with `G28`, or set the position with `G92`
- Switching the driver off cancels the move and forgets the position, because the axis can then be moved by hand
- Moves outside 0 to `AXIS_LENGTH_MM` are refused
- If the endstop is hit during a normal move, the motor stops and wants homing again
- A line is used only after Enter. If any part of it is not understood, nothing moves

## Commands

| Command              | What it does                                                                  |
| -------------------- | ----------------------------------------------------------------------------- |
| `M18`, `M84`, `M112` | Stop at once and switch the motor off                                         |
| `M17`                | Switch the motor on                                                           |
| `G28`                | Home the axis                                                                 |
| `G92 X0`             | Set the position by hand                                                      |
| `G0 X50 F30`         | Move to 50 mm at 30 rpm. `F` is rpm here, not mm per minute. `G1` is the same |
| `G90`, `G91`         | X is absolute, or relative to the last target                                 |
| `M114`, `M119`       | Show the position, or the endstop                                             |
| `demo`               | Move to 50 mm and back three times                                            |

## Parts and wiring

| Part                     | GPIO |
| ------------------------ | ---- |
| STEP                     | 2    |
| DIR                      | 4    |
| ENABLE (LOW = on)        | 5    |
| Endstop switch to ground | 15   |

Put a 10 kOhm resistor from ENABLE to 3.3 V. These drivers are on when the pin floats, as it does during reset and flashing.

A normally closed endstop is safer. Set `ENDSTOP_PRESSED` to `HIGH` for it, and a broken wire then stops the axis instead of being ignored.

## Set up

1. Set `MICROSTEPS`, `STEPS_PER_REV` and `MM_PER_REV` to your driver and screw.
2. **Set `AXIS_LENGTH_MM` to the real travel of your axis.** With a value that is too large, the axis can still run into its far end.
3. Before the first `G28`, press the endstop by hand and check it with `M119`. Then check that the axis moves towards the endstop.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

## Limits

- With the endstop unplugged, homing still pushes against the end of the axis for up to one axis length (about 3 minutes at the default speed) before it gives up. Send `M18` as soon as you see it.
- There is no switch at the far end, and lost steps are not noticed until the next time the endstop is hit.
- `M18` needs a working serial connection. Keep a switch in the motor supply within reach.
- With the driver off, nothing holds the axis. A vertical one can fall.
- GPIO 2, 5 and 15 also select the boot mode. If the board does not start with the driver connected, use other pins.
- `esp32c5` in `platformio.ini` does not build. The pins were only chosen for a plain ESP32.
