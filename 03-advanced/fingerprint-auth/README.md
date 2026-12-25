# Fingerprint door lock

Opens a relay for 5 seconds when an enrolled finger is placed on an R307 or AS608 sensor. A web page adds and deletes fingerprints.

**You must set an admin password first.** The sketch ships without one, and until you set it the web page is off and no fingerprint can be added.

**Status: compiles, not tested on hardware.** The `esp32` and `esp32s3` environments compiled and linked on
2026-12-24. The rules below passed a test with a simulated sensor that talks to the real sensor library, and with the
library's real login check. The login and the page were also tried on a Mac with Firefox, Chromium and WebKit (the engine
of Safari), against the sketch's own web code. They were not tried in the Safari app or on a phone.
Nothing has been run on a real board, sensor or lock.

## What it does

- The door is locked at power-on, and every opening ends by itself after 5 seconds
- Adding, deleting, clearing and viewing the user list all need the admin login (`admin` and your password)
- An enrolment needs two presses of the same finger. Each step waits 20 seconds, then the enrolment is dropped and nothing is stored. The page has a cancel button
- Each login is good for one request. A copy of an admin request that somebody recorded on the network is refused. Your browser logs in again by itself
- An ID must be a whole number from 1 to 127. If the sensor reports fewer places, the higher IDs are refused. If it cannot say, only 1 to 63 work. The serial monitor shows the highest one at start-up. An ID that is in use is refused, so nobody is replaced by accident
- Delete and Clear All take the access away first and then erase the sensor. If the sensor or the flash fails, the page says so
- When an answer from the sensor is missing or broken, the board stops using the sensor until the line has been quiet for 5 seconds. Otherwise a late answer could be taken for "finger found". The board also waits these 5 seconds at start-up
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
- **The traffic is not encrypted.** Anyone who can listen on your network can read the names, the access log and what you send. The password itself is not sent, but a short or common one can be guessed from what is, so use a long random one.
- **Someone who can change your traffic, not only listen, can still do harm.** The login does not protect the values in a request, so they could turn your enrolment into one for another name and ID, or change the page itself. The same goes for someone fast enough to send a copy of your request before the original reaches the board, or who keeps the original from arriving. Use the page only on a network you trust.
- Anyone on the network can slow the page down or make it unusable with many requests. The door keeps working.
- Only web logins of the digest kind work. A script that sends the password in the open (Basic) is refused.
- After a missing sensor answer nobody can get in for about 6 seconds. With constant noise on the sensor wires the door stays shut.
- 5 seconds is a guess at the slowest answer, no sensor was measured. For an even later answer there is a second check: a match with confidence 0 never opens the door.
- While an enrolment runs, up to about a minute, nobody can get in.
- If the sensor does not answer at power-on, the sketch stops with the door locked.
- Have another way in and out: with no power the relay stays off.
- `esp32c5`, `esp32cam` and `esp8266` in `platformio.ini` do not build.
