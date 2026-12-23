# InfluxDB logger

Writes a point to InfluxDB 2 every ten seconds and reads the last values back once a minute. Grafana can chart the bucket; no dashboard is included.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Tags each point with a device ID and location
- Sends Wi-Fi signal, uptime and free heap
- A batch-writing example, `writeBatchData()`, that is not called

## Parts and wiring

| Part    | Connect to                      |
| ------- | ------------------------------- |
| Nothing | The sketch runs on a bare board |

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. Set `INFLUXDB_URL`, `INFLUXDB_TOKEN`, `INFLUXDB_ORG` and `INFLUXDB_BUCKET`.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `tobiasschuerg/ESP8266 Influxdb@^3.13.2`.

## Limits

- Temperature, humidity, pressure, light and battery are random numbers. Replace the `read...()` functions.
- The token sits in the firmware in plain text; give it access to one bucket only.
