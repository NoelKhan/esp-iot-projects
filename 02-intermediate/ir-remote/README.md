# 🔧 Ir Remote

IR Remote Control Receiver

## 📋 Overview

**Category**: 02 Intermediate

### Features

- ✅ Web Dashboard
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
2. **Configure** `src/main.cpp`:

   ```cpp
   const char* WIFI_SSID = "your-ssid";
   const char* WIFI_PASSWORD = "your-password";
   const char* WEB_PASSWORD = "your own password, 8 characters or more";
   ```

3. **Build**: `pio run`
4. **Upload**: `pio run -t upload`
5. **Monitor**: `pio device monitor`

## 🔒 Login

The web page asks for a login: user `admin`, with the `WEB_PASSWORD` you set. While that is still `changeme` or shorter than
8 characters, the page refuses everything.

The page uses plain HTTP. Someone who can record the traffic can reuse a login, so use it only on a network
you trust and don't open it to the internet. The login was checked on a computer with a simulated board, not on a real one.

Scripts have to send a `POST` to `/api/learn?name=TV`, `/api/delete?index=0` or `/api/clear` with the login and the header `X-Web-UI: 1`.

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

| Pin Name       | GPIO    |
| -------------- | ------- |
| IR_RECEIVE_PIN | GPIO 15 |
| LED_PIN        | GPIO 2  |

## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:

1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

## 📁 Project Structure

```
ir-remote/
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
