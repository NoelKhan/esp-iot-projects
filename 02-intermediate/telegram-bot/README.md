# Telegram bot

Polls the Telegram bot API and answers commands from an allow-list of user IDs.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24 with PlatformIO 6.2.0 and `espressif32` 6.13.0. The relay commands were checked on a
computer with a simulated board and bot. It has not been run on a real board, and the other environments in `platformio.ini` were not built.

## What it does

- `/status`, `/sensor` and `/temp` report readings
- `/led_on`, `/led_off`, `/relay_on`, `/relay_off` switch two pins
- Ignores a `/relay_on` older than 60 seconds and says so. `/relay_off` is always obeyed
- Sends an alert when the analog input is above 3000 (checked once a minute)
- `/notify_on` and `/notify_off` control alerts

## Parts and wiring

| Part          | Connect to                                                                                   |
| ------------- | -------------------------------------------------------------------------------------------- |
| LED           | GPIO 2                                                                                       |
| Relay module  | GPIO 25. For a module that switches on when the pin is low, set `RELAY_ACTIVE_LOW` to `true` |
| Analog sensor | GPIO 34                                                                                      |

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

- The relay stays on if the board loses Wi-Fi or Telegram, until `/relay_off` gets through or the board restarts.
  Don't connect a heater, a pump or anything else that is dangerous when left on.
- Messages of more than about 3,400 characters are not read, or fewer with emoji. On an ESP8266 it is about 900. A
  command sent as a reply also counts the message it replies to. If you sent it, the relay switches off, in case it was
  `/relay_off`, and the bot tells you.
- Commands behind such a message can arrive half a minute late or more, and each further one adds to that. Anyone who
  finds the bot can send them.
- `/relay_on` is refused until the board has the time from the internet (NTP, UDP port 123).
- `/temp` is the chip's own temperature sensor, not the room's.
- The token sits in the firmware in plain text.
