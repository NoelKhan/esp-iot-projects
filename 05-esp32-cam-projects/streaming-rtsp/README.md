# ESP32-CAM video stream for VLC and browsers

Sends the camera picture as an MJPEG stream over HTTP. Despite the folder's name it has no RTSP server.

**Status: compiles, not tested on hardware.** The `esp32cam` environment compiled and linked on 2026-12-25. The login was
checked on a computer with a simulated board. It has not been run on a real board.

## What it does

- Web page with the picture, resolution and quality controls, frame rate and Wi-Fi strength
- `/stream.mjpg` for VLC, a browser or other programs that read MJPEG
- `/capture.jpg` for a single picture

## Set up

1. Set `WIFI_SSID`, `WIFI_PASSWORD` and `WEB_PASSWORD` in `src/main.cpp`. While `WEB_PASSWORD` is still `changeme` or shorter
   than 8 characters, the board refuses every request.
2. Flash an AI-Thinker ESP32-CAM.
3. Open the address from the serial monitor and log in as `admin` with that password. VLC and other programs need the same
   login for `http://[address]/stream.mjpg`.

```bash
pio run                 # compile for esp32cam
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer`, `esp32async/AsyncTCP`.

## Limits

- Recorders that need an `rtsp://` address cannot use it.
- It uses plain HTTP. Someone who can record the traffic can see the pictures and reuse a login, so use it only on a network
  you trust and don't open it to the internet.
- The number of viewers on the page only counts up. It shows how many streams were opened since the start.
- A picture that does not fit into one network buffer ends the stream. Choose a lower resolution if that happens.
