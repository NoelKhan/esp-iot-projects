# 📷 Person Detection Cam

ESP32/ESP8266 Person Detection Cam project with PlatformIO

**Outline only.** The camera works, but there is no detection model: the "detections" it prints are random numbers.

## 📋 Overview

**Category**: 15 Tinyml Ai

### Features

- ✅ ESP32-CAM Camera

## 🎯 Supported Boards

- `esp32cam` - ESP32-CAM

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
person-detection-cam/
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
