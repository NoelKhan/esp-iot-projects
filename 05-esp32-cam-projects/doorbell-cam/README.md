# ESP32-CAM doorbell

A button press takes a photo, alerts open browser pages and posts to a webhook. A web page shows the camera and the last five photos.

**Status: compiles, not tested on hardware.** The `esp32cam` environment (`esp32cam`) compiled and linked on
2026-12-25 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator.

## What it does

- Button with a five second cooldown, and a test button on the page
- Flash LED while the photo is taken
- JSON `POST` to a webhook such as IFTTT

## Parts and wiring

| Part                 | Connect to                 |
| -------------------- | -------------------------- |
| AI-Thinker ESP32-CAM | The camera is on the board |
| Button               | GPIO 12 to ground          |
| Flash LED            | GPIO 4 (on the board)      |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Set `WEBHOOK_URL`, or leave the placeholder and ignore the failed request.

```bash
pio run                 # compile for esp32cam
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`, `bblanchon/ArduinoJson@^6.21.3`.

## Limits

- An HTTPS webhook is called without checking the server's certificate, so someone intercepting the connection could read the URL and any key in it. The URL also sits in the firmware in plain text.
- The serial log says "Notification sent" even when the webhook request fails.
- The web page has no login: anyone on the same network can use it. That includes the camera.
- The "live" picture is one still, taken when the page loads. It is not a video stream.
- No motion sensor, audio or door lock. The buzzer pin (GPIO 15) is set up but never sounds.
- Photos are kept in RAM and lost on reset.
- GPIO 12 is a boot strapping pin: it must not be pulled high at reset.
