# 🔧 Battery Monitor

Battery Monitor for Portable IoT Devices

Connect the TP4056's `CHRG` pin to GPIO 32. It is LOW while charging.

Below 5% the board sleeps and looks again every 15 minutes, before it switches Wi-Fi on. An ESP8266 wakes up only if GPIO 16
(D0) is connected to RST.

## 📋 Overview

**Category**: 03 Advanced

### Features

- ✅ Web Dashboard
- ✅ Deep Sleep Mode
- ✅ JSON API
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

- `bblanchon/ArduinoJson`
- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`
- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`
- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`
- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/ESPAsyncTCP`

## 🔌 Pin Configuration

| Pin Name     | GPIO    |
| ------------ | ------- |
| BATTERY_PIN  | GPIO 34 |
| CHARGING_PIN | GPIO 32 |

## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:

1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

## 📁 Project Structure

```
battery-monitor/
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
