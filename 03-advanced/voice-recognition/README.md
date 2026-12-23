# Voice command demo (simulated)

Reads an I2S microphone on an ESP32-S3 and picks a command from **how long the sound lasted**. There is no speech recognition or trained model in it: 300-800 ms of any noise is "Light On". Use it as a starting frame for a real model.

**Status: compiles, not tested on hardware.** The `esp32s3` environment (`esp32-s3-devkitc-1`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator.

## What it does

- I2S capture at 16 kHz, RMS level and zero-crossing rate
- Switches the outputs for light on/off and fan on/off

## Parts and wiring

| Part                  | Connect to                                                                                              |
| --------------------- | ------------------------------------------------------------------------------------------------------- |
| INMP441 WS / SCK / SD | GPIO 15 / 2 / 13. Power it from 3.3 V, not 5 V, and tie L/R to ground                                   |
| LED                   | GPIO 4                                                                                                  |
| Relays 1 / 2          | GPIO 5 / 18, active-high modules only. Active-low modules work in reverse and would be on from power-up |

## Set up

1. Wi-Fi credentials are optional; it carries on without them.
2. Replace `detectCommand()` with an Edge Impulse or TensorFlow Lite Micro model.

```bash
pio run                 # compile for esp32s3
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

It uses only libraries that ship with the ESP32 Arduino core.

## Limits

- ESP32-S3 only. The source stops with `#error` on other chips.
- Any noise can switch the relays, so don't connect anything that matters.
