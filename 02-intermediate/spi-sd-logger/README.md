# 🔗 Spi Sd Logger

SPI SD Card Data Logger

## 📋 Overview

**Category**: 02 Intermediate

### Features

- ✅ Web Dashboard
- ✅ SD Card Logging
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
   const char* ssid = "your-ssid";
   const char* password = "your-password";
   const char* WEB_PASSWORD = "your own password, 8 characters or more";
   const char* TIME_ZONE = "AEST-10AEDT,M10.1.0,M4.1.0/3";  // Sydney. The default is UTC
   ```

3. **Build**: `pio run`
4. **Upload**: `pio run -t upload`
5. **Monitor**: `pio device monitor`

## 🔒 Login

The web page asks for a login: user `admin`, with the `WEB_PASSWORD` you set. While that is still `changeme` or shorter than
8 characters, the page refuses everything.

The page uses plain HTTP. Someone who can record the traffic can reuse a login, so use it only on a network
you trust and don't open it to the internet. The login was checked on a computer with a simulated board, not on a real one.

Scripts have to send a `POST` to `/log` or `/clear` with the login and the header `X-Web-UI: 1`.

## 📝 The log

- The time in `/datalog.csv` is the date and time, for example `2026-12-26 15:00:20`. Until the board has the time from the
  internet it writes the seconds since the start instead, for example `start+123s`.
- **Start New File** on the page (`/clear`) deletes nothing: the old log stays on the card as `/datalog_1.csv`,
  `/datalog_2.csv` and so on. Take old files off the card yourself.
- A missing sensor shows `--` on the page. Nothing is written to the file until it works again.

## 📚 Dependencies

Libraries (auto-installed by PlatformIO):

- `me-no-dev/ESPAsyncWebServer`
- `me-no-dev/AsyncTCP`
- `adafruit/DHT sensor library`

## 🔌 Pin Configuration

| Pin Name | GPIO   |
| -------- | ------ |
| DHT_PIN  | GPIO 4 |

## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:

1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

## 📁 Project Structure

```
spi-sd-logger/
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
