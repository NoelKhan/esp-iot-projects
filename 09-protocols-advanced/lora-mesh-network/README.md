# 🔧 Lora Mesh Network

**This is an outline, not a working project.** Only the sender is here. Without a second board that receives, every message ends in "Routing failed".

## 📋 Overview

**Category**: 09 Protocols Advanced

### What is there

- A node with address 1 that sends to address 2 with RadioHead's RHMesh
- Missing: the program for address 2, which receives and confirms with `recvfromAck()`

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

## 📚 Dependencies

Libraries (auto-installed by PlatformIO):

- `mikem/RadioHead`

## 📁 Project Structure

```
lora-mesh-network/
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
