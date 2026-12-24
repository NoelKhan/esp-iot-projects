# ESP32-CAM Telegram camera

Sends photos to one Telegram chat, on request or when a PIR sensor triggers.

**Status: compiles, not tested on hardware.** The `esp32cam` environment (`esp32cam`) compiled and linked on
2026-12-24 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator.

## What it does

- `/photo` takes and sends a photo; the caption arrives as a separate message
- `/motion` turns motion alerts on or off (off at start)
- `/flash`, `/hd`, `/sd`, `/status`, `/help`

## Parts and wiring

| Part                 | Connect to                 |
| -------------------- | -------------------------- |
| AI-Thinker ESP32-CAM | The camera is on the board |
| PIR sensor output    | GPIO 13                    |
| Flash LED            | GPIO 4 (on the board)      |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Create a bot with @BotFather and set `BOT_TOKEN`.
3. Set `CHAT_ID`; other chats get "Unauthorized".

```bash
pio run                 # compile for esp32cam
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `witnessmenow/UniversalTelegramBot@^1.3.0`, `bblanchon/ArduinoJson@^6.21.3`.

## Limits

- The token sits in the firmware in plain text.
- `/hd` needs a board with PSRAM.
- Messages of more than about 3,400 characters are not read, or fewer with emoji. A command sent as a reply also counts
  the message it replies to. The bot tells you if yours was skipped. Commands behind one can arrive half a minute late or
  more.
