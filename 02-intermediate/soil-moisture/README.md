# Soil moisture and watering

Reads a soil moisture sensor and runs a small pump for 5 seconds when the soil is too dry, with a web page.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The watering rules were checked on a computer with a simulated board. It has not been run on a real
board, and the other environments in `platformio.ini` were not built.

## What it does

- Waters for 5 seconds when the soil is drier than the chosen plant profile, at most once an hour
  and 6 times in any 24 hours
- Waits an hour after every start before it waters by itself, so repeated power cuts cannot flood the pot
- Switches auto watering off after 3 waterings that did not make the soil wetter, and says so on the page. That
  covers a sensor that fell out, an empty tank and a blocked pipe
- Does not water by itself while the reading is far outside the calibrated range
- Works without Wi-Fi. The page is there once the connection is back
- **Water Now** runs the pump once for 5 seconds. Switching auto off also stops a running pump
- On an ESP32, auto on/off and the profile are kept after a restart. An ESP8266 starts with auto on and Custom

Serial commands, each followed by Enter: `water`, `auto on`, `auto off`, `status`.

## Parts and wiring

| Part                     | Connect to                                                                                    |
| ------------------------ | --------------------------------------------------------------------------------------------- |
| Capacitive soil sensor   | GPIO 34                                                                                       |
| Relay or MOSFET for pump | GPIO 25. For a module that switches on when the pin is low, set `PUMP_ACTIVE_HIGH` to `false` |
| Pump power               | Its own supply, never a board pin                                                             |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Hold the sensor in air, then in water, and put the two raw values from the page in `SENSOR_AIR_VALUE` and
   `SENSOR_WATER_VALUE`.
3. Test with the pump in a bucket first: it should be off at power-up.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

## Limits

- Use a pot and tank small enough that a few extra waterings cannot do damage. If the relay sticks, no program can
  stop the pump.
- There is no password. Anyone on the same network can run the pump, 5 seconds at a time.
- Only waterings the board started itself count towards the 3. **Water Now** has no such limit.
- The counts of 3 and 6 start again after a restart.
- A broken signal wire can give random readings that look normal. Then only the limits of 3 and 6 protect the pot.
- The upper number of a plant profile only sets when the page shows WET. Every watering lasts 5 seconds.
