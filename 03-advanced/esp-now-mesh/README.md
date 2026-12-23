# ESP-NOW sender and receiver

Sends a small struct between two ESP32 boards over ESP-NOW, without a router. Despite the folder name there is no mesh routing: it is one sender and any number of receivers in range.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Sender: one message every two seconds
- Receiver: prints the sender's MAC address and the fields
- Ignores packets of the wrong size

## Parts and wiring

| Part             | Connect to                |
| ---------------- | ------------------------- |
| Two ESP32 boards | USB power only, no wiring |

## Set up

1. Flash one board with `IS_SENDER true` and the other with `false`.
2. Put the receiver's MAC address in `receiverMAC`, or leave the broadcast address.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

It uses only libraries that ship with the ESP32 Arduino core.

## Limits

- Temperature, humidity and the button are random numbers.
- With the broadcast address the send status is always a success, even if nobody listens.
- Messages are not encrypted.
- The receive callback has the Arduino core 2.x signature; core 3.x changed it.
