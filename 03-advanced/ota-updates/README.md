# OTA updates

Installs new firmware over Wi-Fi, from a web page or from PlatformIO.

**Status: compiles, not tested on hardware.** The `esp32` environment compiled and linked on 2026-12-24. The login and upload rules were
checked on a computer with a simulated board. It has not
been run on a real board, and the other environments in `platformio.ini` were not built.

## What it does

- Web page to upload a `.bin` file, see the version and restart the board
- PlatformIO and Arduino IDE uploads over Wi-Fi (ArduinoOTA)
- Both need `OTA_PASSWORD`. Updates stay off until you set your own, with 8 characters or more
- An upload that breaks off, or a second one at the same time, is not installed

## Set up

1. Set `WIFI_SSID`, `WIFI_PASSWORD` and `OTA_PASSWORD` in `src/main.cpp`.
2. Flash it once over USB.
3. Open the address from the serial monitor and log in as `admin` with that password.
4. Choose `.pio/build/esp32/firmware.bin`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer`, `esp32async/AsyncTCP`, `bblanchon/ArduinoJson`.

## Limits

- The page uses plain HTTP. The password itself is not sent in readable form, but someone who records the traffic can
  reuse a login and can read the firmware. Use it only on a network you trust.
- It accepts any firmware from someone who has the password. For signed firmware see
  [secure-ota](../../04-security-projects/secure-ota/).
- New firmware must contain an update function too, or the next update needs USB.
