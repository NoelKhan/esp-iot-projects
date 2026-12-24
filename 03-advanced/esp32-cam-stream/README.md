# ESP32-CAM video stream

Shows live video from an ESP32-CAM on a web page, with snapshot, flash, resolution and quality controls.

**Anyone on the same network can watch.** This sketch has no login. Use it only on a network you trust and never open it to the
internet. For a similar page with a login see [camera-webserver](../../05-esp32-cam-projects/camera-webserver/).

**Status: compiles, not tested on hardware.** The `esp32cam` environment compiled and linked on 2026-12-25. It has not been
run on a real board, and the `esp32s3cam` environment was not built.

## What it does

- Web page on port 80, video on port 81 (`/stream`)
- `/capture` for a single picture
- `/control` and `/flash` for the camera settings and the flash LED

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Flash an AI-Thinker ESP32-CAM and open the address from the serial monitor.

```bash
pio run                 # compile for esp32cam
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

## Limits

- No face detection.
- One viewer at a time: the video server handles one request after the other.
- The camera pins are those of the AI-Thinker board. For another board, such as an ESP32-S3, change them first.
