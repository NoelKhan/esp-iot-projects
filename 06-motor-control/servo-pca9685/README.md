# 🔧 Servo Pca9685

Moves 16 servos on a PCA9685 board, one after the other.

The pulses stay between 1000 and 2000 µs, which is safe for common servos. Many can turn further, but a servo pushed past its
end stop gets hot and breaks, so change `SERVO_MIN_US` and `SERVO_MAX_US` in small steps. Give the servos their own 5 V supply.

## 📋 Overview

**Category**: 06 Motor Control

### Features

- ✅ PlatformIO build system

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

- `adafruit/Adafruit PWM Servo Driver Library`

## 📁 Project Structure

```
servo-pca9685/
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
