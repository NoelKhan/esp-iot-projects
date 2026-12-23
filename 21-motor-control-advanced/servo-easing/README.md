# Servo easing

Moves a servo between 0 and 180 degrees with cubic ease-in and ease-out, using the [ServoEasing](https://github.com/ArminJo/ServoEasing) library.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Each move takes two seconds and is updated by a timer interrupt, so `loop()` could do other work

## Parts and wiring

| Part         | Connect to                             |
| ------------ | -------------------------------------- |
| Servo signal | GPIO 14                                |
| Servo power  | 5 V from its own supply, ground shared |

## Set up

1. Some servos cannot reach the full 0-180 range. Reduce the angles if yours buzzes at the end.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `arminjo/ServoEasing @ ^3.2.1`, `madhephaestus/ESP32Servo @ ^1.1.0`.

## Limits

- One servo, with no position feedback. The sketch does not know the starting angle, so the servo can jump at full speed at power-up. Keep the horn clear.
