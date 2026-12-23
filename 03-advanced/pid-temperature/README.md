# PID temperature controller with a thermocouple

Heats to a target temperature with a K-type thermocouple (MAX6675 board), a solid-state relay (SSR), the Arduino PID library and a web page.

**Never run a heater unattended, and fit a separate thermal fuse or cut-out.** No code can switch off an SSR that has failed switched on. See Limits.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The safety rules below passed a test with simulated parts and a simple computer model of a water bath. Nothing has been run on a real board.

## What it does

- The heater is off at power-on. It starts only when you set a target on the page
- Stop switches the heater off and keeps it off until you set a new target
- Targets must be a number from 1 to 300 C (`MAX_TARGET`). Anything else is refused
- A target that was delayed on the network and arrives after Stop, after a fault switched the heater off, or after a restart of the board, is refused
- The page gives up on a request after 3 seconds. It then says that the values shown are old, or that Stop got no answer

The heater goes to zero power on the first bad sensor reading. It switches off, and stays off until you set a new target, when:

- 5 readings in the last minute were bad (there is one reading a second). A broken thermocouple wire counts as bad, and so does anything below 1 C or above 1000 C, because a dead MAX6675 board reads 0
- the temperature passes 325 C (`CUTOFF`)
- heating does not raise the temperature by 2 C, for example because the sensor fell out. The limit is 5 minutes at full power, 10 minutes at half power, and so on. The rise is measured from the lowest point, so adding cold food is not a fault. Reaching the target starts the count again. Closer than 5 C to the target only full power counts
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

Requests: `/data`, `/stop`, `/set?temp=200&stops=N`. For N, ask `/data` first and copy the number after `"stops"`. It changes with every Stop, fault and restart: a target without it is refused with error 400, one with an old number with error 409. `/stop` never needs it.

## Limits

- **Not safe for an unattended heater.** The code cannot detect an SSR that fails switched on, a sensor that is loose but still warms up, a reading that is stuck near the target, or a crash of the board itself.
- The no-rise check can be fooled when the sensor lies in the open and its reading wanders up by 2 C every few minutes by itself. Each such rise starts the count again.
- The check also stops a heater that is too weak to get near its target, and one that cannot bring 2 C in 5 minutes at full power. Raise `STALL_SECONDS` for a very large or slow load.
- While you tune with `Ki` = 0 the temperature settles below the target. If that is more than 5 C below, the check switches the heater off after a while. Set the target again to go on.
- It cannot heat anything that starts below 1 C.
- Only a lost Wi-Fi connection is noticed. If your phone leaves or the page is closed, heating to the last target continues.
- The web page has no login: anyone on the same network can start the heater.
- Only the `esp32` environment builds. The others in `platformio.ini` are missing their libraries or a valid board name, and GPIO 25 does not exist on an ESP32-S3.
