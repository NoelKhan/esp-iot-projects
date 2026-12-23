# PID temperature controller with a thermocouple

Heats to a target temperature with a K-type thermocouple (MAX6675 board), a solid-state relay (SSR), the Arduino PID library and a web page.

**Never run a heater unattended, and fit a separate thermal fuse or cut-out.** No code can switch off an SSR that has failed switched on. See Limits.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23. The safety rules below passed a test with simulated parts. Nothing has been run on a real board.

## What it does

- The heater is off at power-on. It starts only when you set a target on the page
- Stop switches the heater off and keeps it off until you set a new target
- Targets must be a number from 1 to 300 C (`MAX_TARGET`). Anything else is refused
- A target that was delayed on the network and arrives after Stop is refused

The heater goes to zero power on the first bad sensor reading. It switches off, and stays off until you set a new target, when:

- there are 5 bad readings in a row (5 seconds). A broken thermocouple wire counts as bad, and so does anything below 1 C or above 1000 C, because a dead MAX6675 board reads 0
- the temperature passes 325 C (`CUTOFF`)
- 5 minutes of full power do not raise the temperature by 2 C, for example because the sensor fell out
- Wi-Fi has been down for a minute, because Stop could not reach the board

The page shows why the heater is off.

## Parts and wiring

| Part                    | Connect to                                                                                       |
| ----------------------- | ------------------------------------------------------------------------------------------------ |
| MAX6675 SO, CS, SCK     | GPIO 19, 23, 18                                                                                  |
| SSR control input       | GPIO 25 (1 kHz PWM), with a 10 kOhm resistor to ground so it stays off during reset and flashing |
| Thermal fuse or cut-out | In series with the heater, separate from this board                                              |

The fast PWM needs a random-turn-on SSR, or a MOSFET for a DC heater. A zero-crossing SSR gives far more power than asked for.

## Set up

1. Set `ssid` and `password` in `src/main.cpp`.
2. Lower `MAX_TARGET` to the highest temperature your heater, container and wiring can take. The page's own limit of 300 is only a hint, the board checks the value.
3. Tune `Kp`, `Ki` and `Kd` for your heater. The notes at the end of `src/main.cpp` describe how.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Requests: `/set?temp=200`, `/stop`, `/data`.

## Limits

- **Not safe for an unattended heater.** The code cannot detect an SSR that fails switched on, a sensor that is loose but still warms up, or a crash of the board itself.
- The 5-minute check also stops a heater that is too weak to get near its target. Raise `STALL_MS` for a very large or slow load.
- It cannot heat anything that starts below 1 C.
- Only a lost Wi-Fi connection is noticed. If your phone leaves or the page is closed, heating to the last target continues.
- The web page has no login: anyone on the same network can start the heater.
- Only the `esp32` environment builds. The others in `platformio.ini` are missing their libraries or a valid board name, and GPIO 25 does not exist on an ESP32-S3.
