# 👀 Motion Gesture Recognition

**This is an outline, not a working project.** The gestures it prints come from random numbers. There is no motion sensor and no trained model.

## 📋 Overview

**Category**: 15 Tinyml Ai

### What is there

- A loop that prints one of three gesture names
- Missing: an accelerometer, recorded training data and a trained model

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

## 📁 Project Structure

```
motion-gesture-recognition/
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
