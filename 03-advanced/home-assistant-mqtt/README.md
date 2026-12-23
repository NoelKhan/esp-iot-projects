# Home Assistant over MQTT

A relay, an LED and three sensor values that appear in Home Assistant by themselves, through MQTT discovery.

**Status: compiles, not tested on hardware.** `esp32`, `esp32s3` and `esp8266`, all environments in `platformio.ini`, compiled
and linked on 2026-12-24. The rules below passed a test with simulated parts and a simulated broker. Nothing has been run on a
real board, broker or Home Assistant.

## What it does

- Registers a relay switch, an LED switch, temperature, humidity and Wi-Fi signal in Home Assistant
- **Temperature and humidity are random example values.** Replace them in `publishState()` with your own sensor
- After every connection the board publishes what the relay and the LED really do, and repeats it every 30 seconds
- Home Assistant shows the board as unavailable when it is gone. The board needs about 20 to 30 seconds without contact for that
- **The relay goes off after 5 minutes without the broker**, whether the broker, Wi-Fi or the network is the reason. Change `RELAY_OFF_AFTER_MS` if you need another time. When the connection is back, Home Assistant is told OFF. The LED keeps its state
- The relay is off after a restart and stays off until a new ON arrives
- Old commands do not switch it on. On each connection the board removes a command that the broker has kept (retained), and ignores ON for the first 2 seconds. OFF always works
- Only the exact payloads `ON` and `OFF` count. Anything else is ignored, with a message on the serial monitor
- A missing Wi-Fi network or broker does not stop the sketch. It tries the broker again 5 seconds after each failed attempt

## Parts and wiring

| Part                | Connect to                                          |
| ------------------- | --------------------------------------------------- |
| Relay module input  | GPIO 5 (D1 on a NodeMCU)                            |
| Relay module supply | What the module needs, ground shared with the board |
| LED with a resistor | GPIO 2 (D4 on a NodeMCU)                            |

A classic ESP32 pulls GPIO 5 up while it resets, before the sketch runs, so an active-high relay may switch on for a moment. If
yours does, put a 10 kOhm resistor from GPIO 5 to ground, or change `RELAY_PIN` to a pin without a pull-up, such as GPIO 26 on a
classic ESP32. Many NodeMCU boards have an LED on GPIO 2 that lights when the pin is low: it shows the opposite.

## Set up

1. Set the Wi-Fi name and password and the MQTT server, user and password in `src/main.cpp`. If the board does not find `homeassistant.local`, use the IP address of the broker.
2. Give each board its own `DEVICE_ID`. Two boards with the same one throw each other off the broker.
3. Check the relay type **before you connect a load**. Power the board and wait until Home Assistant shows the relay as OFF. If the relay is on now (most modules have a light, or measure between COM and NO), it is an active-low module: set `RELAY_ACTIVE_LOW` to `true`. The default is `false`, for modules that switch on when the input is high. With the wrong setting the relay is on whenever Home Assistant shows OFF, also after a restart or a long disconnect.
4. Switch it on and off once in Home Assistant, then connect the load.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Topics, with the default `DEVICE_ID`: `esp/esp32_001/relay/set` and `/relay/state`, `/led/set` and `/led/state`,
`/availability` (`online` or `offline`) and `/state` (sensor values as JSON).

## Limits

- **Don't rely on this to keep people safe.** If the board hangs, the relay keeps its state. Use a relay and a load that may stay on, or add a switch that cuts the supply.
- The 5 minutes only count while the board is without the broker. If Home Assistant stops but the broker runs, or nobody sends OFF, the relay stays on without limit.
- The relay can go off later than the 5 minutes: the board takes up to about 30 seconds to notice a dead network behind the access point, and an attempt to connect can block the sketch for a few seconds, or for about half a minute when it cannot look up the name of the broker. With an IP address there is nothing to look up.
- PubSubClient does not say whether a message is an old, retained one. So the board removes retained commands before it subscribes. If the broker does not let it write to its own `set` topics, only the 2 seconds are left (`IGNORE_ON_MS`), and a retained ON that arrives later switches the relay on. Don't send commands with the retain flag.
- If the network behind the access point fails for less than about 30 seconds, the connection survives, and an ON sent meanwhile is still carried out when it arrives.
- An ON within 2 seconds after a reconnect is lost. Press again.
- The connection is not encrypted. Anyone who can log in to the broker can switch the relay.
