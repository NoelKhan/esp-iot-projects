# 🔧 Apple Homekit Homespan

ESP32/ESP8266 Apple Homekit Homespan project with PlatformIO

## 📋 Overview

**Category**: 23 Modern Smart Home

### Features

- ✅ PlatformIO build system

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
5. **Connect to Wi-Fi**: type `W` in the serial monitor, press Enter and follow the questions. HomeSpan stores the network
   itself, so there is nothing to fill in in `src/main.cpp`.
6. **Pair**: add the accessory in the Home app. HomeSpan's standard setup code is `466-37-726`; change it with `S` followed by
   eight digits of your own.

## 📚 Dependencies

Libraries (auto-installed by PlatformIO):

- `homespan/HomeSpan`

## 📁 Project Structure

```
apple-homekit-homespan/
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
