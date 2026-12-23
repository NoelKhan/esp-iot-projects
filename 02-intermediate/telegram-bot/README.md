# Telegram bot

Polls the Telegram bot API and answers commands from an allow-list of user IDs.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- `/status`, `/sensor` and `/temp` report readings
- `/led_on`, `/led_off`, `/relay_on`, `/relay_off` switch two pins
- Sends an alert when the analog input is above 3000 (checked once a minute)
- `/notify_on` and `/notify_off` control alerts

## Parts and wiring

| Part          | Connect to                                                                                            |
| ------------- | ----------------------------------------------------------------------------------------------------- |
| LED           | GPIO 2                                                                                                |
| Relay module  | GPIO 25, active-high module only. An active-low module works in reverse and would be on from power-up |
| Analog sensor | GPIO 34                                                                                               |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Create a bot with @BotFather and set `BOT_TOKEN`.
3. Put your numeric Telegram user ID in `authorizedUsers`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `witnessmenow/UniversalTelegramBot@^1.3.0`.

## Limits

- `/temp` is the chip's own temperature sensor, not the room's.
- The token sits in the firmware in plain text.
