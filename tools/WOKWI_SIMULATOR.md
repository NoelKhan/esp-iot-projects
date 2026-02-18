# Wokwi Simulator Configuration

# Test ESP32 projects without hardware!

## What is Wokwi?

Wokwi is a free online simulator that lets you test ESP32/ESP8266 code 
without physical hardware. The VS Code extension integrates it directly 
into your development workflow.

## Setup

1. Install the Wokwi extension: `wokwi.wokwi-vscode`
2. Get a free license at: https://wokwi.com/license
3. Press F1 → "Wokwi: Request a new License"

## Usage

1. Create `wokwi.toml` in your project root
2. Create `diagram.json` for your circuit
3. Press F1 → "Wokwi: Start Simulator"

---

## Example: wokwi.toml

```toml
[wokwi]
version = 1
firmware = ".pio/build/esp32/firmware.bin"
elf = ".pio/build/esp32/firmware.elf"
```

---

## Example: diagram.json (ESP32 with LED and DHT22)

```json
{
  "version": 1,
  "author": "Your Name",
  "editor": "wokwi",
  "parts": [
    {
      "type": "board-esp32-devkit-c-v4",
      "id": "esp",
      "top": 0,
      "left": 0,
      "attrs": {}
    },
    {
      "type": "wokwi-led",
      "id": "led1",
      "top": -50,
      "left": 100,
      "attrs": { "color": "green" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -30,
      "left": 80,
      "attrs": { "value": "220" }
    },
    {
      "type": "wokwi-dht22",
      "id": "dht1",
      "top": -80,
      "left": 200,
      "attrs": {}
    }
  ],
  "connections": [
    ["esp:2", "r1:1", "green", ["h0"]],
    ["r1:2", "led1:A", "green", ["v0"]],
    ["led1:C", "esp:GND.1", "black", ["v10", "h-20"]],
    ["dht1:VCC", "esp:3V3", "red", ["h0"]],
    ["dht1:GND", "esp:GND.2", "black", ["h0"]],
    ["dht1:SDA", "esp:4", "green", ["h0"]]
  ]
}
```

---

## Available Simulated Parts

### Boards

- `board-esp32-devkit-c-v4` - ESP32 DevKit
- `board-esp32-s2-devkitm-1` - ESP32-S2
- `board-esp32-s3-devkitc-1` - ESP32-S3

### Sensors

- `wokwi-dht22` - Temperature/Humidity
- `wokwi-pir-motion-sensor` - Motion Sensor
- `wokwi-hc-sr04` - Ultrasonic Distance
- `wokwi-potentiometer` - Analog Input
- `wokwi-photoresistor-sensor` - Light Sensor
- `wokwi-analog-joystick` - Joystick

### Output

- `wokwi-led` - Simple LED
- `wokwi-rgb-led` - RGB LED
- `wokwi-neopixel` - Addressable LED
- `wokwi-buzzer` - Passive Buzzer
- `wokwi-servo` - Servo Motor
- `wokwi-lcd1602` - 16x2 LCD
- `wokwi-ssd1306` - OLED Display

### Input

- `wokwi-pushbutton` - Button
- `wokwi-slide-switch` - Switch
- `wokwi-membrane-keypad` - 4x4 Keypad

### Communication

- `wokwi-hc-05` - Bluetooth Module (simulated)
- Serial Terminal (built-in)

---

## Tips

1. **Build First**: Always run `pio run` before starting simulation
2. **Check Paths**: Ensure wokwi.toml points to correct firmware
3. **Use Serial**: Serial output appears in the simulator terminal
4. **Interactive**: Click buttons and adjust sensors in real-time
5. **Export**: Export your circuit to share with others
