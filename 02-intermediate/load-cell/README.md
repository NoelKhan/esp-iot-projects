# 🔧 Load Cell

Load Cell Weight Scale (HX711)

Calibrate it once: press Tare with nothing on the scale, put a known weight on it and enter that weight in grams. Calibrate again
if you did so with a version from before 26 December 2026, because that one calculated the factor wrongly.

## 📋 Overview

**Category**: 02 Intermediate

### Features

- ✅ Web Dashboard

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

| Pin Name          | GPIO    |
| ----------------- | ------- |
| LOADCELL_DOUT_PIN | GPIO 16 |
| LOADCELL_SCK_PIN  | GPIO 4  |

## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:

1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

## 📁 Project Structure

```
load-cell/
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
