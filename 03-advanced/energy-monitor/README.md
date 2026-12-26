# ⚡ Energy Monitor

Energy Monitor for a CT clamp on GPIO 34 and an AC voltage sensor on GPIO 35.

Without a voltage sensor, remove the `VOLTAGE_PIN` line in `src/main.cpp`: it then uses a fixed voltage and power factor. Set
`CT_CALIBRATION` and `VOLTAGE_CALIBRATION` for your sensors, or the numbers are wrong.

## 📋 Overview

**Category**: 03 Advanced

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
   const char* TIME_ZONE = "AEST-10AEDT,M10.1.0,M4.1.0/3";  // Sydney. The default is UTC
   ```

3. **Build**: `pio run`
4. **Upload**: `pio run -t upload`
5. **Monitor**: `pio device monitor`

## 📅 Totals

The day and month totals start again at midnight and on the 1st in your `TIME_ZONE`. They are saved every 10 minutes, so a power
cut loses at most that much. Until the board has the time from the internet, the page says "Since Start".

The page has no login: anyone on your network can read it. Only a reset needs one: send a `POST` to `/api/reset` as user
`admin` with your `WEB_PASSWORD` and the header `X-Web-UI: 1`. It is refused while the password is `changeme` or shorter than 8
characters. The page uses plain HTTP, so don't open it to the internet.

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

| Pin Name    | GPIO    |
| ----------- | ------- |
| CT_PIN      | GPIO 34 |
| VOLTAGE_PIN | GPIO 35 |

## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:

1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

## 📁 Project Structure

```
energy-monitor/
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
