# ⚙️ Dc Motor Encoder

ESP32/ESP8266 Dc Motor Encoder project with PlatformIO

Runs a motor until its encoder has counted 5000 steps, then stops it. There is no speed or position control (PID).

The motor also stops if the encoder does not move for half a second (motor stuck, encoder not connected) and after 30
seconds. It then stays off until you press reset. That was checked on a computer with a simulated motor, not a real one, so
keep a way to cut the motor's power within reach.

## 📋 Overview

**Category**: 06 Motor Control

## 🎯 Supported Boards

- `esp32` - ESP32 DevKit
- `esp32s3` - ESP32-S3
- `esp32c5` - ESP32-C5 (WiFi 6)
- `esp32cam` - ESP32-CAM
- `esp8266` - ESP8266 (NodeMCU)

## 🚀 Quick Start

### Prerequisites

- [PlatformIO IDE](https://platformio.org/install/ide)
- USB cable for programming

### Installation

1. **Open project** in PlatformIO
2. **Build**: `pio run`
3. **Upload**: `pio run -t upload`
4. **Monitor**: `pio device monitor`

## 📚 Dependencies

Libraries (auto-installed by PlatformIO):

- `madhephaestus/ESP32Encoder`

## 📁 Project Structure

```
dc-motor-encoder/
├── platformio.ini    # Build configuration
├── src/
│   └── main.cpp      # Main application code
└── README.md         # This file
```

## 🛠️ Build Commands

```bash
# Build for default board
pio run

# Build for specific board
pio run -e esp32
pio run -e esp32cam

# Upload firmware
pio run -t upload

# Clean build files
pio run -t clean

# Serial monitor
pio device monitor
```

## 📖 License

MIT License - See LICENSE for details.
