# AT24C256 EEPROM

Writes two bytes to an AT24C256 (32 KB) I2C EEPROM, reads them back and prints them.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- Uses the [I2C_EEPROM](https://github.com/RobTillaart/I2C_EEPROM) library

## Parts and wiring

| Part       | Connect to                                             |
| ---------- | ------------------------------------------------------ |
| VCC / GND  | 3.3 V / ground                                         |
| SDA / SCL  | GPIO 21 / 22, with 4.7 kOhm pull-ups to 3.3 V, not 5 V |
| A0, A1, A2 | Ground (address 0x50)                                  |
| WP         | Ground, to allow writes                                |

## Set up

1. Change the address and `I2C_DEVICESIZE_24LC256` for another chip.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

Libraries, installed by PlatformIO: `robtillaart/I2C_EEPROM @ ^1.8.2`.

## Limits

- It writes at every boot, which uses up write cycles.
- It does not check that the chip answered.
