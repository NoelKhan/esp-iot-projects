# Secure OTA

Checks your server for new firmware at every start and installs it only if you signed it.

**Status: compiles, not tested on hardware.** The `esp32` environment compiled and linked on 2026-12-24. The checks below were tested on a
computer with a simulated board and real signatures. It has not
been run on a real board, and the other environments in `platformio.ini` were not built.

## What it does

- Downloads only over HTTPS, and only from a server whose certificate matches `ROOT_CA`
- Installs only firmware signed with your key (ECDSA P-256). The signature covers the version, the size and the SHA-256
  of the file
- Installs only a higher version, so old firmware with known bugs cannot be put back
- Keeps new firmware only if it reaches Wi-Fi within a minute of its first start. If not, or if it crashes or loses
  power before that, the board goes back to the old one. It tries the same version 3 times, then waits for a higher one

## Set up

1. Make a key pair. Keep `ota-key.pem` private and out of git: whoever has it can sign firmware.

   ```bash
   openssl ecparam -name prime256v1 -genkey -noout -out ota-key.pem
   ```

   ```bash
   openssl ec -in ota-key.pem -pubout
   ```

2. In `src/main.cpp`, set the Wi-Fi details, `VERSION_URL`, `ROOT_CA` (your server's CA certificate) and `PUBLIC_KEY`
   (the text the second command printed).
3. Flash it once over USB.

## Release an update

1. Raise `FIRMWARE_VERSION`, for example to `1.1.0`, and run `pio run`.
2. Sign the file, with the same version and the address it will have:

   ```bash
   ./make-update.sh .pio/build/esp32/firmware.bin 1.1.0 https://your-server.com/firmware/1.1.0.bin ota-key.pem > version.json
   ```

3. Put the `.bin` file and `version.json` on your server. Boards install it at their next start.

Libraries, installed by PlatformIO: `bblanchon/ArduinoJson`.

## Limits

- Only the update is protected. Someone who holds the board can read its flash, Wi-Fi password included, or flash it over
  USB. That needs the ESP32's own secure boot and flash encryption, which this sketch does not set up.
- If you lose the private key or the server changes to another CA, boards can only be updated over USB.
- The certificate's expiry date is not checked.
- A running board looks for updates every hour, but installs one only after a restart.
- The self-test only checks Wi-Fi. Add your own tests in `setup()`.
