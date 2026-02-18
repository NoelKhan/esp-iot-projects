# ESP32/ESP8266 IoT, Security & Cloud Projects

Complete development environment for ESP32-S3, ESP32, and ESP8266 boards.

## 🔧 VS Code Extensions to Install

### Essential Extensions (Install These First)

```
platformio.platformio-ide          - PlatformIO IDE (main development platform)
espressif.esp-idf-extension        - ESP-IDF official extension
ms-vscode.vscode-serial-monitor    - Serial Monitor
wokwi.wokwi-vscode                 - Wokwi Simulator (test without hardware!)
```

### Additional Helpful Extensions

```
marus25.cortex-debug               - ARM debugging
mcu-debug.memory-view              - Memory view for debugging
mcu-debug.rtos-views               - FreeRTOS debugging views
rpdswtk.vsmqtt                     - MQTT Client for testing
anweber.vscode-httpyac             - REST/MQTT/WebSocket testing
vsciot-vscode.azure-iot-toolkit    - Azure IoT integration
```

## 🛠️ Setup Instructions

### 1. Install PlatformIO

1. Install Python 3.9+ on your Mac
2. Install VS Code extension: `platformio.platformio-ide`
3. PlatformIO will auto-install when you open a project

### 2. Install ESP-IDF (For Advanced Development)

```bash
# Install prerequisites
brew install cmake ninja dfu-util python3

# Clone ESP-IDF
mkdir -p ~/esp
cd ~/esp
git clone -b v5.2 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32,esp32s3,esp8266
source export.sh
```

### 3. Board Specifications

| Board | CPU | Flash | RAM | WiFi | BLE | USB |
|-------|-----|-------|-----|------|-----|-----|
| ESP32-S3 | Xtensa LX7 Dual-Core @240MHz | 8-16MB | 512KB SRAM + 8MB PSRAM | Yes | BLE 5.0 | Native USB |
| ESP32 | Xtensa LX6 Dual-Core @240MHz | 4MB | 520KB SRAM | Yes | BLE 4.2 | CP2102/CH340 |
| ESP8266 | Xtensa L106 Single-Core @80MHz | 4MB | 50KB | Yes | No | CH340/CP2102 |

## 📁 Project Structure

```
esp-iot-projects/
├── 01-beginner/              # Basic projects
├── 02-intermediate/          # IoT and connectivity
├── 03-advanced/              # Security and cloud
├── 04-security-projects/     # Cybersecurity focused
├── 05-cloud-integration/     # AWS/Azure/GCP projects
├── templates/                # Project templates
├── libraries/                # Common libraries
└── tools/                    # Helper scripts
```

## 🚀 Quick Start Commands

```bash
# Create new PlatformIO project
pio project init --board esp32dev
pio project init --board esp32-s3-devkitc-1
pio project init --board esp8266

# Build and upload
pio run                    # Build
pio run -t upload          # Upload to board
pio device monitor         # Serial monitor

# ESP-IDF commands
idf.py create-project my_project
idf.py build
idf.py flash
idf.py monitor
```

## 🔗 Resources

### Documentation

- [ESP-IDF Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [PlatformIO ESP32 Docs](https://docs.platformio.org/en/latest/platforms/espressif32.html)
- [Arduino ESP32](https://github.com/espressif/arduino-esp32)

### Tutorials & Learning

- [Random Nerd Tutorials](https://randomnerdtutorials.com/)
- [ESP32.com Forums](https://esp32.com/)
- [Espressif GitHub](https://github.com/espressif)

### Cloud Platforms

- [AWS IoT Core](https://aws.amazon.com/iot-core/)
- [Azure IoT Hub](https://azure.microsoft.com/services/iot-hub/)
- [Google Cloud IoT](https://cloud.google.com/iot-core)
- [Blynk IoT](https://blynk.io/)
- [ThingsBoard](https://thingsboard.io/)
