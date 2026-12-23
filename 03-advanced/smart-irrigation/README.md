# Smart irrigation

Waters a pot or bed when the soil is dry, using a capacitive soil sensor, a rain sensor and a pump relay. A web page shows the soil and has manual controls.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The rules below passed a test with simulated parts. Nothing has been run on a real board or pump.

## What it does

- The pump is off at power-on, and no single run is longer than 2 minutes
- **Stop switches the pump and auto mode off. Auto mode then stays off, even after a restart, until you switch it on again**
- If the board could not save that, the page says so and the board tries again every 10 seconds
- Unticking Auto Mode lets a run that has started finish. Stop ends it
- Auto mode waters for 30 seconds when the soil is below the threshold, then waits 10 minutes for the water to soak in
- Auto mode switches itself off, and stays off, when 3 runs in a row do not make the soil at least 3 % wetter, for example because the sensor fell out of the pot or the tank is empty
- At most 20 automatic runs (10 minutes of water) in any 24 hours, also across restarts. Watering by hand does not count
- Each run is saved in flash before the pump goes on. If the board restarts during a run or before its result was checked, for example because the pump pulls the supply down, that run counts as one that did not help. If a run cannot be saved, auto mode switches off instead of watering
- The moisture is the average of the last 10 seconds. There is no automatic watering while the sensor reads outside its range or jumps by more than 300 raw values (`MAX_SPREAD`) within 10 seconds, as an unplugged pin often does
- Rain stops a run and blocks new ones
- A Water or auto-on request that was delayed on the network and arrives after Stop, after auto mode was unticked or switched itself off, or after a restart of the board is refused
- The page gives up on a request after 3 seconds. It then says that the values shown are old, or that Stop got no answer

## Parts and wiring

| Part                        | GPIO |
| --------------------------- | ---- |
| Capacitive soil sensor      | 34   |
| Pump relay (HIGH = pump on) | 25   |
| Rain sensor (LOW = rain)    | 26   |

Use an active-high relay module: an active-low one would run the pump all the time. Put a 10 kOhm resistor from GPIO 25 to ground, so the pump stays off during reset and flashing.

## Set up

1. Set `ssid` and `password` in `src/main.cpp`.
2. Read the soil sensor in dry air and in a glass of water, and set `SOIL_AIR` and `SOIL_WATER` to those raw values. The defaults, 3500 and 1500, are only typical.
3. Check how much water your pump moves in 30 seconds and adjust `RUN_MS`, `SOAK_MS` and `MAX_RUNS_PER_DAY` to your pot.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Requests that switch off, change the threshold or only read: `/data`, `/pump?duration=0` (Stop), `/settings?auto=0`, `/settings?threshold=40`.

Requests that start something: `/pump?duration=30000&stops=N` (time in ms), `/settings?auto=1&stops=N`. For N, ask `/data` first and copy the number after `"stops"`. It changes with every Stop, every time auto mode goes off, and every restart. Without it the request is refused with error 400, with an old number with error 409.

## Limits

- **Don't leave it where a flood would do damage.** The code cannot see a leak, a relay that sticks on or a siphon. Use a small tank, so the worst case is an empty tank.
- An unplugged sensor pin can also float to a steady value that looks like dry soil. Auto mode then gives up after 3 runs. If the value also drifts slowly, it can look like soil that gets wetter, and then only the limit of 20 runs a day holds.
- The board does not know how long it was without power. After a restart the runs of the last 24 hours therefore look newer than they are, by up to 6 hours plus the time without power. A board that restarts often waters less than 20 times a day, and one that never stays on for 6 hours may stop watering once it has reached 20. The page shows the count.
- After a restart with runs in the count, automatic watering waits 10 minutes, otherwise 1 minute.
- Changing `MAX_RUNS_PER_DAY` or erasing the flash starts the count again. Switching auto mode on by hand starts the count of runs that did not help again, but not the daily count.
- The threshold goes back to 40 after a restart.
- The board waits for Wi-Fi at power-on. Until it connects there is no watering at all.
- The sketch needs auto mode to be off if you want no watering: it is on the first time you flash it.
- The web page has no login: anyone on the same network can run the pump.
- Only the `esp32` environment builds. The others in `platformio.ini` are missing their libraries or a valid board name, and GPIO 34 and 25 are not usable on an ESP32-S3.
