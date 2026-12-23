# Four-channel relay controller

Switches four relays (Light, Fan, Heater, Pump) from a web page or the serial monitor, with an optional timer for each.

**Status: compiles, not tested on hardware.** The `esp32` and `esp32s3` environments compiled and linked on
2026-12-24. The rules below passed a test with simulated parts. Nothing has been run on a real board or relay.

## What it does

- All relays are off at power-on. Nothing is switched back on after a restart
- The buttons ask for "on" or "off", never "toggle", so a late tap on Turn OFF cannot switch a relay back on. Older scripts that call `/api/toggle` get a 404
- Switching a relay by hand cancels its timer
- **The Heater switches off after 2 hours and the Pump after 30 minutes at the latest**, also when you did not set a timer. Change `maxOnSeconds` to suit your loads. Light and Fan have no limit
- An "on" that was delayed on the network and arrives after a newer "off" is refused. An "off" from the page, the serial monitor or a timer counts, and so does a restart of the board
- The page gives up on a request after 3 seconds. When the board does not answer, it shows `?` for every relay and a warning, and it says so when an "off" got no answer
- Relay numbers and times that are not whole numbers in range are refused and change nothing
- Timers and serial commands keep working without Wi-Fi

## Parts and wiring

| Relay  | GPIO | Longest time on |
| ------ | ---- | --------------- |
| Light  | 16   | no limit        |
| Fan    | 17   | no limit        |
| Heater | 18   | 2 hours         |
| Pump   | 19   | 30 minutes      |

The sketch is written for active-low relay modules, where LOW switches the relay on. For an active-high module set `RELAY_ACTIVE_LOW` to `false`. With the wrong setting every relay is on when the page says off, so check it before you connect a load.

On ESP32 modules with PSRAM (WROVER), GPIO 16 and 17 are taken. Use other pins there.

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Check `RELAY_ACTIVE_LOW` and `maxOnSeconds`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Serial commands: `1 on`, `1 off` (1 to 4), `all on`, `all off`.

Web requests that switch off or only read: `/api/set?index=0&state=0`, `/api/all?state=0`, `/api/status`. The index runs from 0 to 3.

Web requests that switch on: `/api/set?index=0&state=1&offs=N`, `/api/timer?index=2&seconds=600&offs=N`. For N, ask `/api/status` first and copy the number of that relay from the list `"offs"` (the first is index 0). It changes every time the relay is switched off and with every restart. Without it the request is refused with error 400, with an old number with error 409. There is no request that switches all relays on: `/api/all?state=1` is refused.

## Limits

- **Don't rely on this to keep a heater or pump safe.** Relays can weld shut, and the code cannot see that. Add a thermal fuse, a float switch or whatever the load needs.
- Light and Fan stay on if Wi-Fi drops, until you switch them off from the serial monitor, or cut the power.
- The web page has no login: anyone on the same network can switch the relays.
- Mains wiring can kill. Have it done or checked by somebody qualified.
- `esp32c5` and `esp32cam` in `platformio.ini` do not build. `esp8266` is not supported: it has no GPIO 17, 18 or 19 for relays.
