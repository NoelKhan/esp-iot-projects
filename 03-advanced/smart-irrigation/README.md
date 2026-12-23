# Smart irrigation

Waters a pot or bed when the soil is dry, using a capacitive soil sensor, a rain sensor and a pump relay. A web page shows the soil and has manual controls.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The rules below passed a test with simulated parts. Nothing has been run on a real board or pump.

## What it does

- The pump is off at power-on, and no single run is longer than 2 minutes
- **Stop switches the pump and auto mode off. Auto mode then stays off, even after a restart, until you switch it on again**
- Auto mode waters for 30 seconds when the soil is below the threshold, then waits 10 minutes for the water to soak in
- Auto mode switches itself off when 3 runs in a row do not make the soil at least 3 % wetter, for example because the sensor fell out of the pot or the tank is empty
- At most 20 automatic runs (10 minutes of water) in 24 hours
- No automatic watering while the sensor reads outside its range (unplugged or shorted)
- Rain stops a run and blocks new ones
- A Water or auto-on request that was delayed on the network and arrives after Stop is refused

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

Requests: `/data`, `/pump?duration=30000` (ms, 0 is Stop), `/settings?threshold=40`, `/settings?auto=0` or `1`.

## Limits

- **Don't leave it where a flood would do damage.** The code cannot see a leak, a relay that sticks on or a siphon. Use a small tank, so the worst case is an empty tank.
- An unplugged sensor pin can float to any value, also one that looks like dry soil. The limits above then end the watering, after up to 3 runs.
- The daily count starts again after a restart. The threshold goes back to 40.
- The board waits for Wi-Fi at power-on. Until it connects there is no watering at all.
- The sketch needs auto mode to be off if you want no watering: it is on the first time you flash it.
- The web page has no login: anyone on the same network can run the pump.
- Only the `esp32` environment builds. The others in `platformio.ini` are missing their libraries or a valid board name, and GPIO 34 and 25 are not usable on an ESP32-S3.
