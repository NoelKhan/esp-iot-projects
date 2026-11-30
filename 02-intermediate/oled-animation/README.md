# 💡 Oled Animation

OLED Animation Display

## 📋 Overview

**Category**: 02 Intermediate

### Features

- ✅ Sensor Integration

## 🎯 Supported Boards

- `esp32` - ESP32 DevKit
- `esp32cam` - ESP32-CAM
- `esp8266` - ESP8266 (NodeMCU)

## 🚀 Quick Start

### Prerequisites

- [PlatformIO IDE](https://platformio.org/install/ide)
- USB cable for programming

### Installation

1. **Open project** in PlatformIO
2. **Configure** WiFi credentials in `src/main.cpp`:

   ```cpp
   const char* WIFI_SSID = "your-ssid";
   const char* WIFI_PASSWORD = "your-password";
   ```

3. **Build**: `pio run`
4. **Upload**: `pio run -t upload`
5. **Monitor**: `pio device monitor`

## 📚 Dependencies

Libraries (auto-installed by PlatformIO):

- `adafruit/Adafruit GFX Library`
- `adafruit/Adafruit SSD1306`
- `adafruit/Adafruit GFX Library`
- `adafruit/Adafruit SSD1306`

## 📁 Project Structure

```
oled-animation/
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

MIT License - See [LICENSE](../../LICENSE) for details.
