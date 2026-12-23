# Audio streamer

Plays a web radio URL or a file from an SD card through an I2S amplifier, controlled from a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Play, stop and volume
- Formats that [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) 2.0.6 decodes, such as MP3, AAC and WAV

## Parts and wiring

| Part                                      | Connect to            |
| ----------------------------------------- | --------------------- |
| MAX98357A or PCM5102A BCLK / LRC / DIN    | GPIO 27 / 26 / 25     |
| SD card CS / SCK / MISO / MOSI (optional) | GPIO 5 / 18 / 19 / 23 |

## Set up

1. Set `ssid` and `password` in `src/main.cpp`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`, `https://github.com/schreibfaul1/ESP32-audioI2S.git#2.0.6`.

## Limits

- The web page has no login: anyone on the same network can use it.
- The stream addresses on the page may have moved.
- The library comes from GitHub at tag 2.0.6, because it left the PlatformIO registry. It has its own licence (GPL-3.0).
- Only `[env:esp32]` lists the library, so the other environments will not build as they are.
