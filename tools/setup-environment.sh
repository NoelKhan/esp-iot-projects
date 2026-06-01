#!/usr/bin/env bash
set -euo pipefail

# ESP-IDF & PlatformIO Tools Setup Script
# Run this on your Mac to set up the development environment

#!/bin/bash

echo "🚀 ESP32/ESP8266 Development Environment Setup"
echo "================================================"

# Check if Homebrew is installed
if ! command -v brew &> /dev/null; then
    echo "📦 Installing Homebrew..."
    /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
fi

# Install prerequisites
echo "📦 Installing prerequisites..."
brew install cmake ninja dfu-util python3 esptool

# Install PlatformIO CLI
echo "📦 Installing PlatformIO Core..."
pip3 install platformio

# Verify installation
echo ""
echo "✅ Verifying installations..."
echo "─────────────────────────────"
echo "Python: $(python3 --version)"
echo "PlatformIO: $(pio --version)"
echo "CMake: $(cmake --version | head -1)"
echo "esptool: $(esptool.py version 2>/dev/null | head -1)"

# Platform installations
echo ""
echo "📦 Installing ESP platforms for PlatformIO..."
pio pkg install -g -p espressif32
pio pkg install -g -p espressif8266

# List installed platforms
echo ""
echo "📋 Installed Platforms:"
pio platform list

# Create udev rules reminder (for Linux only, skip on Mac)
if [[ "$OSTYPE" == "darwin"* ]]; then
    echo ""
    echo "💡 macOS detected - USB drivers usually work out of the box"
    echo "   If you have issues, install CH340 or CP210x drivers"
fi

echo ""
echo "✅ Setup complete!"
echo ""
echo "🔧 Recommended VS Code Extensions:"
echo "   - platformio.platformio-ide"
echo "   - espressif.esp-idf-extension"
echo "   - ms-vscode.vscode-serial-monitor"
echo "   - wokwi.wokwi-vscode"
echo ""
echo "📖 Quick Commands:"
echo "   pio project init --board esp32dev      # New ESP32 project"
echo "   pio run                                # Build"
echo "   pio run -t upload                      # Upload"
echo "   pio device monitor                     # Serial monitor"
echo "   pio device list                        # List connected devices"
