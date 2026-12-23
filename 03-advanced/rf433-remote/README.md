# RF 433 MHz remote

Records the codes of 433 MHz remotes and sends them again from the serial monitor.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The typed commands were checked on a computer against a simulated radio. Nothing has been run on a
board or with a real remote, and the other environments in `platformio.ini` were not built.

## What it does

Type a command in the serial monitor and press Enter. Nothing runs before Enter.

| Command     | Effect                                                                   |
| ----------- | ------------------------------------------------------------------------ |
| `record`    | Saves the next button press it hears, with its protocol and pulse length |
| `list`      | Shows the saved codes                                                    |
| `1` to `10` | Sends that saved code                                                    |
| `delete 3`  | Forgets code 3. The other codes keep their numbers                       |
| `test`      | Sends a made-up test code five times                                     |

Every code it hears is printed, but only the one after `record` is saved.

## Parts and wiring

| Part                                  | Connect to |
| ------------------------------------- | ---------- |
| Receiver data (RXB6 or similar)       | GPIO 4     |
| Transmitter data (FS1000A or similar) | GPIO 2     |

Many receivers run on 5 V and put 5 V on their data pin. ESP32 pins take 3.3 V only, so use a voltage divider or a
receiver that runs on 3.3 V.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `sui77/rc-switch@^2.6.4`.

## Limits

- Check with `list` that the recorded code is yours: after `record` it saves whatever remote it hears first.
- The radio is one-way. The sketch cannot tell whether a device really switched, so don't use it for heaters,
  garage doors or anything else that must not be left on or open.
- Codes are kept in memory only and are gone after a restart.
- Rolling codes (most modern garage doors and car keys) cannot be copied.
- Only record and send codes for devices you own.
