# Brushless motor with a knob

Sets the speed of a brushless motor through an ESC (electronic speed controller) with a potentiometer.

**Status: compiles, not tested on hardware.** The `esp32` environment compiled and linked on 2026-12-24. The start rules were checked on a
computer with a simulated board. It has not
been run on a real board, and the other environments in `platformio.ini` were not built.

**Take the propeller off** while you test. An ESC can start a motor at full force.

## What it does

- Holds the ESC at zero for 5 seconds after power-up, so it can arm
- Keeps the motor off until the knob has been at zero for a second. After that the motor follows the knob

## Parts and wiring

| Part                          | Connect to                               |
| ----------------------------- | ---------------------------------------- |
| ESC signal wire               | GPIO 18                                  |
| ESC ground                    | GND of the board                         |
| Potentiometer, middle pin     | GPIO 34                                  |
| Potentiometer, two outer pins | 3.3 V and GND                            |
| Motor battery                 | The ESC's power wires, never a board pin |

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `madhephaestus/ESP32Servo`.

## Limits

- There is no stop button. If the knob's wire comes off while the motor runs, the reading is random and so is the speed.
  Have a way to disconnect the battery.
- The ESC is not calibrated. If it does not arm, calibrate it for 1000 to 2000 µs first.
