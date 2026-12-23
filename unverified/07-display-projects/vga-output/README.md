# 🔧 Vga Output

> **Not working firmware.** `bitluni ESP32Lib` 0.3.3 is not in the PlatformIO registry. Version 0.4.0 is, but its I2S driver does not compile on Arduino core 2.x (`rtc_clk_apll_coeff_set`) or on platform 9.x (`driver/periph_ctrl.h`). The sketch only prints a message.

ESP32/ESP8266 Vga Output project with PlatformIO

## 📋 Overview

**Category**: 07 Display Projects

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

- `bitluni/bitluni ESP32Lib`

## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:

1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

## 📁 Project Structure

```
vga-output/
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
