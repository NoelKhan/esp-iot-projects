# Modbus RTU master

A Modbus RTU master over RS485. Type commands in the serial monitor to read or write registers and coils.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-23 with PlatformIO 6.2.0 and `espressif32` 6.13.0. It has not been run on a board or in
a simulator, and the other environments in `platformio.ini` were not built.

## What it does

- `rh`, `ri`, `rc <addr> <count>` read holding registers, input registers and coils
- `wh <addr> <value>` writes a register, `wc <addr> <0/1>` a coil
- A command runs when you press Enter. Set your terminal to send a line ending
- `sdm` reads voltage, current, power and energy from an Eastron SDM120 meter

## Parts and wiring

| Part                            | Connect to                                     |
| ------------------------------- | ---------------------------------------------- |
| MAX485 RO                       | GPIO 16 (divider if the module runs on 5 V)    |
| MAX485 DI                       | GPIO 17                                        |
| MAX485 DE and RE, tied together | GPIO 4                                         |
| A / B                           | The bus, with 120 ohm termination at both ends |

## Set up

1. Set `SLAVE_ID` and `MODBUS_BAUD` to match the device.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor --echo   # 115200 baud, shows what you type
```

Libraries, installed by PlatformIO: `4-20ma/ModbusMaster@^2.0.1`.

## Limits

- The command checks below compile and passed a test with simulated parts, but have not been tried on real hardware. Check them yourself before relying on them.
- Every command except `sdm` needs exactly two decimal numbers in range. Anything else, such as `wh 5` or `wh 0x10 5`, is refused and nothing is sent. Backspace is not handled, and Enter sends whatever valid command is on the line. To cancel a line, type `x` and then Enter. A valid command is sent at once, so try writes first on a device where a wrong value does no harm.
- One slave at a time, with the address fixed at compile time.
- A read is limited to 64 registers or 1024 coils, the ModbusMaster buffer size.
- Energy meters are wired to mains voltage. Have a qualified person do that part.
