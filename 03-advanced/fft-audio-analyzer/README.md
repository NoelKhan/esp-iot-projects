# FFT audio analyser

Samples an analog microphone, runs a 512-point FFT and draws 16 bands on a 128x64 OLED.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Spectrum view with peak hold, a volume meter, or the strongest frequency on the serial monitor
- Serial commands: `m` changes the view, `p` prints the peak

## Parts and wiring

| Part                      | Connect to                 |
| ------------------------- | -------------------------- |
| MAX4466 or MAX9814 output | GPIO 34                    |
| SSD1306 SDA / SCL         | GPIO 21 / 22, address 0x3C |

## Set up

1. Adjust `NOISE_THRESHOLD` to your microphone.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `adafruit/Adafruit SSD1306@^2.5.13`, `adafruit/Adafruit GFX Library@^1.11.11`, `kosme/arduinoFFT@^2.0.4`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- It asks for 40 kHz using `analogRead()`, which is slower than that on an ESP32, so expect the frequencies shown to be wrong until `SAMPLING_FREQUENCY` matches the real rate or sampling moves to I2S.
- The lowest band includes the DC offset of the microphone.
- The I2S wiring in the source comment is not implemented.
