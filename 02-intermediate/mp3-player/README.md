# DFPlayer MP3 player

Controls a DFPlayer Mini module, which plays MP3 files from its own microSD card, from the serial monitor.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- `play`, `pause`, `next`, `prev`, `track N`, `loop N`, `random`, `folder F T`
- `vol 0-30`, `+`, `-`, `eq 0-5`, `status`, `help`

## Parts and wiring

| Part          | Connect to                         |
| ------------- | ---------------------------------- |
| DFPlayer TX   | GPIO 16                            |
| DFPlayer RX   | GPIO 17, through a 1 kOhm resistor |
| DFPlayer BUSY | GPIO 4                             |
| Power         | 5 V, ground                        |

## Set up

1. Name the files `0001.mp3`, `0002.mp3` and so on, on a FAT32 card.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `dfrobot/DFRobotDFPlayerMini@^1.0.6`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- `stop` and `s` pause the track, so `play` resumes it.
- `track` only knows the number of files found at start.
