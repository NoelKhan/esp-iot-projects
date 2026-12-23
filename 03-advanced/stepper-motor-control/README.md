# Three-axis stepper control

Moves three stepper motors on A4988 or DRV8825 drivers from a web page, with jog buttons and simple G-code.

**Status: compiles, not tested on hardware.** The `esp32` environment (`esp32dev`) compiled and linked on
2026-12-24. The moves, stop and homing were checked on a computer with simulated motors and switches. It has not been
run on a real board, and the other environments in `platformio.ini` were not built.

## How it behaves

- **STOP** ends any move or homing at once and drops everything that was waiting. The motors keep holding
- **Motors OFF** also acts at once. After that the position is unknown, because the axes can be pushed or can sink
- Moves to a position (`G90`) need a known position first: use Home All or Zero Position. Jogging always works
- One jog or `G0` value can be at most 300 mm. Once the position is known, no move goes further than 300 mm from zero.
  Set `MAX_TRAVEL_MM` to the length of your longest axis
- After homing, zero is at the endstops and moves below zero are refused
- Moves are refused while the motors are off. The page shows why something was refused

## G-code

`G0`/`G1` with `X`, `Y`, `Z` in mm, `G28` home, `G90` absolute, `G91` relative, `M17` motors on, `M18`/`M84` motors
off, `M114` print the position. Text after `;` is a comment.

The whole program is checked first. If one line is not understood, nothing runs and the page names the line. A
program can have up to 64 commands and 4096 bytes. `F` (feed rate) is accepted but not used: every move runs at
`MAX_SPEED`, without slow starts and stops.

## Parts and wiring

| Driver | STEP    | DIR     | ENABLE  | Endstop |
| ------ | ------- | ------- | ------- | ------- |
| X      | GPIO 25 | GPIO 26 | GPIO 27 | GPIO 34 |
| Y      | GPIO 32 | GPIO 33 | GPIO 14 | GPIO 35 |
| Z      | GPIO 12 | GPIO 13 | GPIO 15 | GPIO 36 |

- **Each endstop needs its own 10k resistor from the pin to 3.3 V**, and a switch from the pin to ground. These three
  pins have no pull-up inside the chip. Without the resistor an open switch gives random readings
- Put a 10k resistor from each ENABLE pin to 3.3 V, so the drivers stay off while the board starts
- GPIO 12 must be low while an ESP32 starts. If the board does not boot with the Z driver connected, use another pin
- The motors need their own supply. Join its ground to the board's ground

## Set up

1. Set `WIFI_SSID` and `WIFI_PASSWORD`, `STEPS_PER_MM` and `MAX_TRAVEL_MM` in `src/main.cpp`.
2. Try it with the motors off the machine first. Check that a jog of 10 mm in minus X turns towards the X switch.

```bash
pio run                 # compile for esp32
pio run -t upload       # flash
pio device monitor      # serial output at 115200 baud
```

## Limits

- The endstops are used only while homing. Before homing, or after Zero Position, a move can drive past a switch into
  the end of the axis. Before the position is known, several jogs together can also go further than 300 mm.
- The STOP button needs Wi-Fi. Fit a real switch in the motor supply that you can reach.
- The board only counts steps. If an axis hits something or a motor skips, the shown position is wrong until you home.
- If an endstop fails, homing pushes for up to `MAX_TRAVEL_MM` (about 48 seconds) before it gives up.
- One `MAX_TRAVEL_MM` covers all three axes, so a shorter axis can still hit its end.
- There is no password. Anyone on the same network can move the axes.
