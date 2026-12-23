# Email alerts

Sends email through an SMTP server when an analog input crosses a threshold, when the BOOT button is pressed, or on a serial command.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- HTML alert and status report messages
- One startup message at each boot
- Serial commands: `test`, `report`, `startup`, `help`

## Parts and wiring

| Part          | Connect to    |
| ------------- | ------------- |
| Analog sensor | GPIO 34       |
| Button        | GPIO 0 (BOOT) |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Set `SENDER_EMAIL`, `SENDER_PASSWORD` and `RECIPIENT_EMAIL`. Gmail needs an app password.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `mobizt/ESP Mail Client@^3.4.18`.

## Limits

- The connection uses TLS, but the sketch does not set a certificate to check the server against.
- The password sits in the firmware in plain text.
- There is no timer for the "daily" report; it is sent by the `report` command.
