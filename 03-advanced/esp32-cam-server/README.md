# 📷 Esp32 Cam Server

ESP32-CAM Web Server

## 📋 Overview

**Category**: 03 Advanced

### Features

- ✅ Web Dashboard
- ✅ ESP32-CAM Camera
- ✅ Sensor Integration

## 🎯 Supported Boards

- `esp32cam` - ESP32-CAM

## 🚀 Quick Start

### Prerequisites

- [PlatformIO IDE](https://platformio.org/install/ide)
- USB cable for programming

### Installation

1. **Open project** in PlatformIO
2. **Configure** WiFi credentials and the web password in `src/main.cpp`:

   ```cpp
   const char* WIFI_SSID = "your-ssid";
   const char* WIFI_PASSWORD = "your-password";
   const char* WEB_PASSWORD = "at-least-8-characters";
   ```

3. **Build**: `pio run`
4. **Upload**: `pio run -t upload`
5. **Monitor**: `pio device monitor`

## 🔒 Login

The web page asks for a login: user `admin`, with the `WEB_PASSWORD` you set. While that is still `changeme` or shorter than
8 characters, the page refuses everything.

The page uses plain HTTP. Someone who can record the traffic can see the pictures and reuse a login, so use it only on a network
you trust and don't open it to the internet. The login was checked on a computer with a simulated board, not on a real one.

## 📚 Dependencies

Libraries (auto-installed by PlatformIO):

- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`

## 🔌 Pin Configuration

| Pin Name | GPIO   |
| -------- | ------ |
| LED_PIN  | GPIO 4 |

## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:

1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

## 📁 Project Structure

```
esp32-cam-server/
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
