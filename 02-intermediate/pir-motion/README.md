# Motion detector

Counts motion from a PIR sensor, shows it on a web page and can call a webhook.

**Status: compiles, not tested on hardware.** The `esp32` and `esp8266` environments compiled and linked on 2026-12-25. The
counting and the webhook rules were checked on a computer with a simulated board. It has not been run on a real board, and
the other environments in `platformio.ini` were not built.

## What it does

- Web page with the total since the start, today's count, a chart by hour and the last 20 events
- Today's count and the chart start again at midnight in your time zone
- LED and a short beep at each detection, at most one every 5 seconds
- Optional: a JSON `POST` to a webhook, at most one a minute

## Parts and wiring

| Part              | Connect to                 |
| ----------------- | -------------------------- |
| PIR sensor output | GPIO 14                    |
| LED               | GPIO 2, through a resistor |
| Buzzer (passive)  | GPIO 4                     |

## Set up

1. Set `WIFI_SSID`, `WIFI_PASSWORD` and `TIME_ZONE` in `src/main.cpp`.
2. For alerts, set `WEBHOOK_URL`. An `https://` address also needs `WEBHOOK_CA`, the certificate of the authority that signed
   the server's certificate. Without it nothing is sent.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `esp32async/ESPAsyncWebServer`, `esp32async/AsyncTCP`.

## Limits

- It needs Wi-Fi and the time from the internet to start, and then warms up for 30 seconds.
- Motion is not noticed while a message is being sent, which can take up to about 20 seconds if the server does not
  answer. A message that failed is not sent again.
- The page has no login: anyone on the same network can see when there was motion.
- Counts and events are lost at a restart.
- The webhook address, with any key in it, is stored in the firmware in plain text.
