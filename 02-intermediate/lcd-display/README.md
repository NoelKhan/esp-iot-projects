# 📺 Lcd Display

LCD Character Display (16x2 / 20x4)

## 📋 Overview

**Category**: 02 Intermediate

### Features

- ✅ Sensor Integration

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

- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`
- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`
- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`
- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/ESPAsyncTCP`

## 🔌 Pin Configuration

| Pin Name                | GPIO                              |
| ----------------------- | --------------------------------- |
| BUTTON_PIN              | GPIO 0                            |
| SDA / SCL, ESP32 DevKit | GPIO 21 / 22                      |
| SDA / SCL, ESP32-S3     | GPIO 8 / 9                        |
| SDA / SCL, ESP32-CAM    | GPIO 14 / 15 (without an SD card) |
| SDA / SCL, ESP8266      | GPIO 4 / 5 (D2 / D1)              |

The sketch prints the pins it uses when it starts.

## 📁 Project Structure

```
lcd-display/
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
