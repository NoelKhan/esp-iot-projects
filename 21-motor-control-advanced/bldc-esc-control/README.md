# Brushless motor ramp

Runs one speed ramp on a brushless motor through an ESC (electronic speed controller), when you ask for it.

**Status: compiles, not tested on hardware.** The `esp32` environment compiled and linked on 2026-12-24. The start and stop rules were
checked on a computer with a simulated board. It has not
been run on a real board, and the other environments in `platformio.ini` were not built.

**Take the propeller off** while you test. An ESC can start a motor at full force.

## What it does

- Holds the ESC at zero after power-up. The motor does not start by itself
- `start` and Enter in the serial monitor: ramps from 10% to 50% in 2 seconds, holds 1 second and stops
- Any character while it runs, Enter too, stops the motor. Some serial monitors send it only when you press Enter

## Parts and wiring

| Part            | Connect to                               |
| --------------- | ---------------------------------------- |
| ESC signal wire | GPIO 13                                  |
| ESC ground      | GND of the board                         |
| Motor battery   | The ESC's power wires, never a board pin |

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `madhephaestus/ESP32Servo`.

## Limits

- If the serial cable comes off, the ramp still runs to its end, at most 3 seconds.
- The ESC is not calibrated, and some need longer than 2 seconds to arm.
