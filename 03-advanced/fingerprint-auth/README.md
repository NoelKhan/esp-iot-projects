# Fingerprint door lock

Opens a relay for 5 seconds when an enrolled finger is placed on an R307 or AS608 sensor. A web page adds and deletes fingerprints.

**You must set an admin password first.** The sketch ships without one, and until you set it the web page is off and no fingerprint can be added.

**Status: compiles, not tested on hardware.** The `esp32` and `esp32s3` environments compiled and linked on
2026-12-23. The rules below passed a test with a simulated sensor. Nothing has been run on a real board or lock.

## What it does

- The door is locked at power-on, and every opening ends by itself after 5 seconds
- Adding, deleting, clearing and viewing the user list all need the admin login (`admin` and your password)
- An enrolment needs two presses of the same finger. Each step waits 20 seconds, then the enrolment is dropped and nothing is stored. The page has a cancel button
- An ID must be a whole number from 1 to 127. An ID that is in use is refused, so nobody is replaced by accident
- Delete and Clear All take the access away first and then erase the sensor. If the sensor or the flash fails, the page says so
- Enrolled users are kept in flash, so they still get in after a restart, and the door works without Wi-Fi

## Parts and wiring

| Part               | GPIO |
| ------------------ | ---- |
| Sensor TX (yellow) | 16   |
| Sensor RX (green)  | 17   |
| Lock relay         | 25   |
| Green LED          | 26   |
| Red LED            | 27   |
| Buzzer             | 14   |

HIGH opens the lock, so use an active-high relay module. An active-low module would hold the door open.
Put a 10 kOhm resistor from GPIO 25 to ground, so the relay stays off during reset and flashing.

These pins are for a plain ESP32. An ESP32-S3 has no GPIO 25 and uses 26 and 27 for its flash or memory, so change `RELAY_PIN`, `GREEN_LED` and `RED_LED` before you use one.

## Set up

1. Set `WIFI_SSID`, `WIFI_PASSWORD` and `ADMIN_PASSWORD` (8 characters or more) in `src/main.cpp`. Don't commit them.
2. Flash the board, open the address shown in the serial monitor and log in as `admin`.
3. Enrol each finger.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Fingers enrolled with an older version of this sketch are refused until you enrol them again.

To add a finger from a script, send the login and an `X-Admin` header:

```bash
curl --digest -u admin -H 'X-Admin: 1' -d 'id=5&name=Ann' http://<address>/api/enroll
```

The others are `/api/delete` (with `id`), `/api/clear` and `/api/cancel`, all POST.

## Limits

- **Don't make this the only lock on anything that matters.** An optical sensor can be fooled by a copy of a finger, and the wires to the relay open the door for anyone who reaches them.
- The page uses plain HTTP. The password is not sent in clear text, but names and the access log are.
- While an enrolment runs, up to about a minute, nobody can get in.
- If the sensor does not answer at power-on, the sketch stops with the door locked.
- Have another way in and out: with no power the relay stays off.
- `esp32c5`, `esp32cam` and `esp8266` in `platformio.ini` do not build.
