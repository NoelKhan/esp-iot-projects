# 🔧 Littlefs File Manager

ESP32/ESP8266 Littlefs File Manager project with PlatformIO

Type these commands in the serial monitor and press Enter. A command only runs after Enter, so in
the Arduino IDE choose "New Line" as the line ending. A line can have at most 1000 characters:

| Command            | What it does                                    |
| ------------------ | ----------------------------------------------- |
| `list`             | Lists the files                                 |
| `read /name`       | Prints a file                                   |
| `write /name text` | Writes one line of text, replacing the old file |
| `delete /name`     | Deletes a file                                  |

## 📋 Overview

**Category**: 20 Database Storage

### Features

- ✅ File System Storage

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
2. **Build**: `pio run`
3. **Upload**: `pio run -t upload`
4. **Monitor**: `pio device monitor`

## 📁 Project Structure

```
littlefs-file-manager/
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
