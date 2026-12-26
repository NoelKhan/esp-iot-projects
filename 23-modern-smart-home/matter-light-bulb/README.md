# 💡 Matter Light Bulb

**This is an outline, not a working project.** All Matter calls are commented out, so no smart home app can find it, and it does not switch an LED.

## 📋 Overview

**Category**: 23 Modern Smart Home

### What is there

- Comments that show where a Matter device would be started
- Missing: a Matter library or ESP-Matter, the pairing code and the LED

## 🎯 Supported Boards

- `esp32c6` - ESP32C6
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
matter-light-bulb/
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
