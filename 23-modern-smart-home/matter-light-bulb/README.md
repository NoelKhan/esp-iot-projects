# 💡 Matter Light Bulb

ESP32/ESP8266 Matter Light Bulb project with PlatformIO

## 📋 Overview

**Category**: 23 Modern Smart Home

### Features

- ✅ PlatformIO build system
- ✅ WiFi connectivity

## 🎯 Supported Boards

- `esp32c6` - ESP32C6
- `esp32cam` - ESP32-CAM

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

MIT License - See [LICENSE](../../LICENSE) for details.
