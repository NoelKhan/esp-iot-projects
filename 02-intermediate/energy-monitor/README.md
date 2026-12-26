# ⚡ Energy Monitor

Energy Monitor (ACS712 Current Sensor). It measures AC current and works out the power with a fixed voltage.

**Use a voltage divider with a 5 V supply**: 10k from the sensor's output to GPIO 34, 10k from GPIO 34 to ground, and halve
`SENSITIVITY` (0.033 for the 30 A module). The ESP32 measures correctly only up to about 2.45 V, and the output is already
2.5 V without any current. Without a divider the values can be 5 to 25% wrong, and above about 12 A peak (30 A module) the
output passes 3.3 V, the most the pin may see.

**Mains voltage can kill.** Do not work on live wires, and leave the mains side to an electrician.

## 📋 Overview

**Category**: 02 Intermediate

### Features

- ✅ Web Dashboard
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

## 🔌 Pin Configuration

| Pin Name   | GPIO    |
| ---------- | ------- |
| ACS712_PIN | GPIO 34 |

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
