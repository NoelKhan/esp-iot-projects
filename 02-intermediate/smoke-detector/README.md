# Smoke and gas sensor

Reads an MQ-2 or MQ-135 module, sounds a buzzer above a threshold and publishes the change over MQTT. It is a learning sketch, not a certified alarm: do not rely on it for safety.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Averages and smooths the analog reading
- Warning above 2000 and danger above 2500 (raw ADC counts)
- Sends each status change to `home/smoke`, and the current status after each new connection
- Reads the sensor and sounds the alarm without Wi-Fi or the broker too
- Serial commands: `calibrate`, `test`, `status`, `reset`

## Parts and wiring

| Part         | Connect to                                                   |
| ------------ | ------------------------------------------------------------ |
| MQ module AO | GPIO 34, through a voltage divider if the module runs on 5 V |
| MQ module DO | GPIO 35, same divider                                        |
| Buzzer       | GPIO 25                                                      |
| LED          | GPIO 2                                                       |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Set `MQTT_BROKER`, or make it an empty string to run without MQTT.
3. Pick `SMOKE_THRESHOLD` and `GAS_THRESHOLD` from readings of your own sensor.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `knolleary/PubSubClient@^2.8`, `esp32async/ESPAsyncWebServer@^3.6.0`, `esp32async/AsyncTCP@^3.3.2`.

## Limits

- `calibrate` only records a baseline for the status output and the MQTT message. It does not change the alarm thresholds.
- The module's DO pin is only printed. It does not trigger the alarm.
- It warms up for 60 seconds and calibrates for 5 more, and does not monitor until that is over. It also does not monitor
  for 5 seconds during `calibrate`.
- An unplugged sensor can read as clean air. Nothing warns you about that.
- A warning that comes and goes while the broker is unreachable is not sent later. Only the current status is.
- It cannot tell gases apart; the two levels are two thresholds on one reading.
