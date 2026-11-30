#!/usr/bin/env python3
"""
ESP IoT Projects - Auto README Generator
Scans all projects and generates comprehensive README.md files
"""

import os
import re
from pathlib import Path

BASE_DIR = Path(os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))


def extract_project_info(project_path):  # noqa: C901
    """Extract project information from platformio.ini and main.cpp"""
    info = {
        "name": project_path.name,
        "category": project_path.parent.name,
        "boards": [],
        "libs": [],
        "description": "",
        "features": [],
        "pins": [],
        "has_webui": False,
        "has_mqtt": False,
        "has_ble": False,
        "has_wifi": False,
    }

    # Parse platformio.ini
    pio_file = project_path / "platformio.ini"
    if pio_file.exists():
        content = pio_file.read_text()

        # Extract boards
        for match in re.finditer(r"\[env:(\w+)\]", content):
            info["boards"].append(match.group(1))

        # Extract libraries
        for match in re.finditer(r"lib_deps\s*=\s*([\s\S]*?)(?=\[|$)", content):
            libs = match.group(1).strip().split("\n")
            for lib in libs:
                lib = lib.strip()
                if lib and not lib.startswith("#") and not lib.startswith("["):
                    # Extract library name
                    lib_name = re.sub(r"[@^~>=<].*", "", lib).strip()
                    if lib_name and lib_name not in ["${env.lib_deps}"]:
                        info["libs"].append(lib_name)

    # Parse main.cpp
    main_cpp = project_path / "src" / "main.cpp"
    if main_cpp.exists():
        content = main_cpp.read_text()

        # Extract description from first comment block
        desc_match = re.search(r"/\*\*?\s*\n?\s*\*?\s*([^\n]+)", content)
        if desc_match:
            info["description"] = desc_match.group(1).strip(" */")

        # Check for web UI
        if "AsyncWebServer" in content or "WebServer" in content or "http" in content.lower():
            info["has_webui"] = True
            info["features"].append("Web Dashboard")

        # Check for MQTT
        if "MQTT" in content or "PubSubClient" in content:
            info["has_mqtt"] = True
            info["features"].append("MQTT Support")

        # Check for BLE
        if "BLE" in content or "NimBLE" in content:
            info["has_ble"] = True
            info["features"].append("BLE Support")

        # Check for WiFi
        if "WiFi" in content:
            info["has_wifi"] = True

        # Check for specific features
        if "WebSocket" in content:
            info["features"].append("Real-time WebSocket")
        if "esp_camera" in content:
            info["features"].append("ESP32-CAM Camera")
        if "OTA" in content or "ArduinoOTA" in content:
            info["features"].append("OTA Updates")
        if "SPIFFS" in content or "LittleFS" in content:
            info["features"].append("File System Storage")
        if "SD" in content and "SD.begin" in content:
            info["features"].append("SD Card Logging")
        if "DeepSleep" in content or "esp_deep_sleep" in content:
            info["features"].append("Deep Sleep Mode")
        if "ArduinoJson" in content:
            info["features"].append("JSON API")
        if "Chart" in content or "chart" in content:
            info["features"].append("Data Visualization")
        if "Telegram" in content:
            info["features"].append("Telegram Bot")
        if "sensor" in content.lower():
            info["features"].append("Sensor Integration")

        # Extract pin definitions
        for match in re.finditer(r"#define\s+(\w+_PIN|GPIO_\w+|\w+_GPIO)\s+(\d+)", content):
            info["pins"].append(f"{match.group(1)}: GPIO {match.group(2)}")

    return info


def generate_readme(info, project_path):  # noqa: C901
    """Generate a comprehensive README.md"""

    # Format project name
    name = info["name"].replace("-", " ").replace("_", " ").title()

    # Determine emoji based on category/name
    emoji_map = {
        "cam": "📷",
        "camera": "📷",
        "video": "📹",
        "stream": "📡",
        "led": "💡",
        "light": "💡",
        "rgb": "🌈",
        "motor": "⚙️",
        "servo": "🔧",
        "stepper": "🔩",
        "sensor": "📊",
        "temperature": "🌡️",
        "humidity": "💧",
        "wifi": "📶",
        "bluetooth": "📘",
        "ble": "📘",
        "security": "🔐",
        "auth": "🔑",
        "fingerprint": "👆",
        "display": "📺",
        "oled": "📺",
        "lcd": "📺",
        "epaper": "📄",
        "mqtt": "📨",
        "telegram": "📱",
        "email": "📧",
        "cloud": "☁️",
        "aws": "☁️",
        "azure": "☁️",
        "firebase": "🔥",
        "audio": "🔊",
        "mp3": "🎵",
        "speaker": "🔊",
        "gps": "🛰️",
        "location": "📍",
        "motion": "👀",
        "pir": "👀",
        "presence": "👤",
        "relay": "🔌",
        "power": "⚡",
        "energy": "⚡",
        "i2c": "🔗",
        "spi": "🔗",
        "uart": "🔗",
        "web": "🌐",
        "server": "🖥️",
        "dashboard": "📊",
    }

    emoji = "🔧"
    for key, value in emoji_map.items():
        if key in info["name"].lower():
            emoji = value
            break

    # Build README content
    readme = f"""# {emoji} {name}

{info["description"] if info["description"] else f"ESP32/ESP8266 {name} project with PlatformIO"}

## 📋 Overview

**Category**: {info["category"].replace("-", " ").title()}

### Features
"""

    if info["features"]:
        for feature in info["features"]:
            readme += f"- ✅ {feature}\n"
    else:
        readme += "- ✅ PlatformIO build system\n"
        if info["has_wifi"]:
            readme += "- ✅ WiFi connectivity\n"

    readme += """
## 🎯 Supported Boards

"""

    if info["boards"]:
        for board in info["boards"]:
            board_names = {
                "esp32": "ESP32 DevKit",
                "esp32dev": "ESP32 DevKit",
                "esp32s3": "ESP32-S3",
                "esp32c5": "ESP32-C5 (WiFi 6)",
                "esp32cam": "ESP32-CAM",
                "esp8266": "ESP8266 (NodeMCU)",
                "nodemcuv2": "NodeMCU v2",
            }
            board_name = board_names.get(board, board.upper())
            readme += f"- `{board}` - {board_name}\n"
    else:
        readme += "- `esp32` - ESP32 DevKit\n"

    readme += """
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

"""

    if info["libs"]:
        readme += "## 📚 Dependencies\n\n"
        readme += "Libraries (auto-installed by PlatformIO):\n\n"
        for lib in info["libs"][:10]:  # Limit to first 10
            readme += f"- `{lib}`\n"
        readme += "\n"

    if info["pins"]:
        readme += "## 🔌 Pin Configuration\n\n"
        readme += "| Pin Name | GPIO |\n"
        readme += "|----------|------|\n"
        for pin in info["pins"][:15]:  # Limit to first 15
            parts = pin.split(": ")
            if len(parts) == 2:
                readme += f"| {parts[0]} | {parts[1]} |\n"
        readme += "\n"

    if info["has_webui"]:
        readme += """## 🌐 Web Interface

After uploading, open Serial Monitor to see the device IP address, then:
1. Connect to the same WiFi network
2. Open browser to `http://[device-ip]`
3. Use the web dashboard to control the device

"""

    readme += """## 📁 Project Structure

```
"""
    readme += f"{info['name']}/\n"
    readme += """├── platformio.ini    # Build configuration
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

MIT License - See [LICENSE](../../LICENSE) for details.
"""

    return readme


def main():
    """Main function to scan and generate READMEs"""
    projects_processed = 0
    projects_skipped = 0

    print("🔍 Scanning ESP IoT Projects...")
    print("=" * 50)

    # Find all project directories
    for pio_file in BASE_DIR.rglob("platformio.ini"):
        project_path = pio_file.parent
        readme_path = project_path / "README.md"

        # Skip if README already exists
        if readme_path.exists():
            projects_skipped += 1
            continue

        # Skip the root directory
        if project_path == BASE_DIR:
            continue

        # Skip tools directory
        if "tools" in str(project_path):
            continue

        print(f"📝 Generating README for: {project_path.name}")

        # Extract project info
        info = extract_project_info(project_path)

        # Generate README
        readme_content = generate_readme(info, project_path)

        # Write README
        readme_path.write_text(readme_content)
        projects_processed += 1

    print("=" * 50)
    print(f"✅ Generated: {projects_processed} README files")
    print(f"⏭️ Skipped (already exist): {projects_skipped}")


if __name__ == "__main__":
    main()
