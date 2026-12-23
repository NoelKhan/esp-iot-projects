# Alexa integration

Lets Alexa switch a relay, dim an LED and read a temperature, through the Sinric Pro cloud service.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The switch and light commands were checked on a computer with a simulated board. It has not been run on
a real board or with Alexa, and the other environments in `platformio.ini` were not built.

## What it does

- "Alexa, turn on/off the switch" switches the relay
- "Alexa, turn on/off the light" and "set the light to 50%" control the LED. Setting a brightness
  also switches the light on. A light that was at 0% comes on at 100%
- Reports the chip's own temperature once a minute, with a made-up humidity of 50%

## Parts and wiring

| Part         | Connect to                                                                                   |
| ------------ | -------------------------------------------------------------------------------------------- |
| Relay module | GPIO 25. For a module that switches on when the pin is low, set `RELAY_ACTIVE_LOW` to `true` |
| LED          | GPIO 26, through a 220 to 330 ohm resistor                                                   |

Check the relay with nothing connected to it first: it should be off at power-up and off after "turn off". If it is
the other way round, change `RELAY_ACTIVE_LOW`.

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD` in `src/main.cpp`.
2. At [sinric.pro](https://sinric.pro), create a switch, a light and a temperature sensor.
3. Copy the app key, app secret and the three device IDs into `src/main.cpp`.
4. Enable the Sinric Pro skill in the Alexa app and discover devices.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `sinricpro/SinricPro@^2.10.3`.

## Limits

- The relay stays on if the board loses Wi-Fi, until "turn off" gets through or the board restarts. Don't connect a
  heater, a pump or anything else that is dangerous when left on.
- The relay is off after a restart, but the Alexa app may still show it as on.
- The app key and secret sit in the firmware in plain text.
