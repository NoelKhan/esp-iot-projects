# RFID access control

Opens an electric lock for 3 seconds when a known RFID card is held to an RC522 reader. Stores up to 10 cards.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The card rules were checked on a computer with a simulated reader. It has not been run on a real board,
and the other environments in `platformio.ini` were not built.

## What it does

- A known card opens the lock. An unknown card gives three beeps and the red light
- `prog` starts programming mode for 30 seconds. The next card is added, or removed if it was already known

| Sound              | Meaning in programming mode                                       |
| ------------------ | ----------------------------------------------------------------- |
| Two short beeps    | Card added                                                        |
| One long beep      | Card removed                                                      |
| One very long beep | Card not added: all 10 places are used, or its number is too long |

Serial commands, each followed by Enter: `list`, `prog`, `exit`, `clear` (forgets every card).

## Parts and wiring (ESP32)

| Part                  | Connect to                                                                                   |
| --------------------- | -------------------------------------------------------------------------------------------- |
| RC522 SDA (SS)        | GPIO 21                                                                                      |
| RC522 RST             | GPIO 22                                                                                      |
| RC522 SCK, MISO, MOSI | GPIO 18, 19, 23                                                                              |
| RC522 power           | 3.3 V only                                                                                   |
| Relay for the lock    | GPIO 25. For a module that switches on when the pin is low, set `RELAY_ACTIVE_LOW` to `true` |
| Buzzer                | GPIO 4                                                                                       |
| Green, red LED        | GPIO 2, GPIO 15, each through a 220 to 330 ohm resistor                                      |

**The relay used to be on GPIO 5.** Move the wire to GPIO 25: an ESP32 pulls GPIO 5 high while it starts, which could
release the lock for a moment. Before you connect a lock, press reset a few times and check that the relay stays off.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

## Limits

- This is for learning, not for a door that has to be secure. It checks only the card's number, and cheap cards that
  copy a number are easy to buy.
- Anyone who can plug into the board's USB port can add cards.
- Make sure people can always get out by hand when the board or the power fails.
