# 📄 Epaper Weather Station

**This is an outline, not a working project.** It shows a fixed example text on a 2.9" e-paper display, not real weather.

## 📋 Overview

**Category**: 19 Epaper Displays

### What is there

- The layout on the display, connected to CS 5, DC 17, RST 16, BUSY 4
- Missing: Wi-Fi, a weather service and regular updates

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

- `zinggjm/GxEPD2`
- `adafruit/Adafruit GFX Library`

## 📁 Project Structure

```
epaper-weather-station/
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
