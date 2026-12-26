# 🔧 Usb Hid Keyboard

ESP32-S3 Usb Hid Keyboard project with PlatformIO

## 📋 Overview

**Category**: 04 Expert

### Features

- ✅ PlatformIO build system

## 🎯 Supported Boards

- `esp32s3` - ESP32-S3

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
usb-hid-keyboard/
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
pio run -e esp32s3

# Upload firmware
pio run -t upload

# Clean build files
pio run -t clean

# Serial monitor
pio device monitor
```

## 📖 License

MIT License - See LICENSE for details.
