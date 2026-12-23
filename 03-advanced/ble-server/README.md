# BLE server

A Bluetooth Low Energy GATT server with one writable LED characteristic and one that notifies a value every two seconds. Test it with an app such as nRF Connect or LightBlue.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Advertises as `ESP32-IoT-Device`
- Write `1`, `on`, `0` or `off` to the LED characteristic
- Starts advertising again after a disconnect

## Parts and wiring

| Part | Connect to                           |
| ---- | ------------------------------------ |
| LED  | GPIO 2 (on-board on many dev boards) |

## Set up

1. Generate your own UUIDs for a real device.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

It uses only libraries that ship with the ESP32 Arduino core.

## Limits

- The temperature it sends is a random number. Replace it with a sensor.
- No pairing or encryption: anyone in range can connect and write.
