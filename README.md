# ESP32 / ESP8266 projects

A personal collection of 188 PlatformIO sketches for ESP32, ESP32-S3, ESP32-C5 and
ESP8266 boards, from blinking an LED to LoRa meshes, ESP32-CAM streaming, TinyML and
FreeRTOS. Each project is a folder with a `platformio.ini` and `src/main.cpp`, and most
have a README with wiring notes.

**Status:** these are learning sketches of varying depth, not finished firmware. Many are
short examples, and CI does not compile them (it only checks the Python and shell tools in
`tools/` and `python-simulation/`). Build one before relying on it, and put your own Wi-Fi
and cloud credentials in its `src/main.cpp` without committing them (`secrets.h` and
`wifi_config.h` are git-ignored).

The `04-security-projects/` sketches (scanner, packet sniffer, deauther, captive portal)
are for studying Wi-Fi security on networks and devices you own or are authorised to test.

## Build and flash

```bash
pip install platformio            # the PlatformIO CLI
cd 01-beginner/blink-led
pio run                           # build
pio run -t upload                 # flash the board on the default port
pio device monitor                # serial monitor
```

Most `platformio.ini` files define several boards; pick one with `pio run -e esp32s3`.
`blink-led` also has a `diagram.json` for the [Wokwi](https://wokwi.com/) simulator
(see [tools/WOKWI_SIMULATOR.md](tools/WOKWI_SIMULATOR.md)). `requirements.txt` holds the
packages the Python tools and simulations use.

## Projects

### Beginner (`01-beginner/`)

| Project | What it does |
| --- | --- |
| [blink-led](01-beginner/blink-led/) | Classic blink with Wokwi simulator |
| [ifttt-webhooks](01-beginner/ifttt-webhooks/) | IFTTT Webhooks Integration |
| [sd-card-logger](01-beginner/sd-card-logger/) | SD Card Data Logger |

### Intermediate (`02-intermediate/`)

| Project | What it does |
| --- | --- |
| [alexa-integration](02-intermediate/alexa-integration/) | Amazon Alexa Integration |
| [barcode-scanner](02-intermediate/barcode-scanner/) | Barcode Scanner (GM67 / Serial Scanner) |
| [current-sensor](02-intermediate/current-sensor/) | ACS712 power monitor |
| [dc-motor](02-intermediate/dc-motor/) | H-bridge motor control |
| [email-alerts](02-intermediate/email-alerts/) | Email Alerts (SMTP) |
| [energy-monitor](02-intermediate/energy-monitor/) | Energy Monitor (ACS712 Current Sensor) |
| [file-manager-ui](02-intermediate/file-manager-ui/) | File Manager UI - Web-based SD Card File Browser |
| [i2c-scanner](02-intermediate/i2c-scanner/) | I2C Scanner & Analyzer |
| [ir-remote](02-intermediate/ir-remote/) | TV remote receiver/learning |
| [lcd-display](02-intermediate/lcd-display/) | 16x2/20x4 I2C LCD |
| [load-cell](02-intermediate/load-cell/) | HX711 digital scale |
| [mdns-discovery](02-intermediate/mdns-discovery/) | mDNS Device Discovery |
| [mp3-player](02-intermediate/mp3-player/) | DFPlayer audio system |
| [neopixel-controller](02-intermediate/neopixel-controller/) | WS2812B LED animations |
| [ntp-time-sync](02-intermediate/ntp-time-sync/) | NTP Time Synchronization |
| [oled-animation](02-intermediate/oled-animation/) | OLED Animation Display |
| [oled-display](02-intermediate/oled-display/) | SSD1306 OLED graphics |
| [pir-motion](02-intermediate/pir-motion/) | Motion detection with alerts |
| [relay-controller](02-intermediate/relay-controller/) | 4-channel relay with timers |
| [rgb-led-strip](02-intermediate/rgb-led-strip/) | RGB LED Strip Controller (WS2812B/NeoPixel) |
| [rotary-encoder](02-intermediate/rotary-encoder/) | Menu navigation & volume control |
| [sd-card-logger](02-intermediate/sd-card-logger/) | CSV data logging to SD |
| [servo-controller](02-intermediate/servo-controller/) | Multi-servo web control |
| [smoke-detector](02-intermediate/smoke-detector/) | MQ-2 gas/smoke alarm |
| [soil-moisture](02-intermediate/soil-moisture/) | Auto plant watering |
| [spi-sd-logger](02-intermediate/spi-sd-logger/) | SPI SD Card Data Logger |
| [stepper-motor](02-intermediate/stepper-motor/) | G-code stepper control |
| [telegram-bot](02-intermediate/telegram-bot/) | Telegram messaging & control |
| [thermocouple](02-intermediate/thermocouple/) | MAX6675 high-temp sensor |
| [touch-sensor](02-intermediate/touch-sensor/) | Capacitive touch controller |
| [ultrasonic-sensor](02-intermediate/ultrasonic-sensor/) | HC-SR04 distance measurement |
| [voice-recorder](02-intermediate/voice-recorder/) | Voice Recorder (I2S INMP441 Microphone) |
| [water-level](02-intermediate/water-level/) | Tank monitoring system |
| [web-server](02-intermediate/web-server/) | Interactive web dashboard |
| [wifi-manager](02-intermediate/wifi-manager/) | Captive portal WiFi config |
| [wifi-mqtt-sensor](02-intermediate/wifi-mqtt-sensor/) | Reads a DHT sensor and publishes it over MQTT |

### Advanced (`03-advanced/`)

| Project | What it does |
| --- | --- |
| [air-quality-monitor](03-advanced/air-quality-monitor/) | Monitor PM2.5, VOCs, CO2, temperature, and humidity |
| [audio-streaming](03-advanced/audio-streaming/) | Stream MP3, AAC, FLAC from web, Spotify, local files |
| [battery-monitor](03-advanced/battery-monitor/) | Battery Monitor for Portable IoT Devices |
| [ble-server](03-advanced/ble-server/) | BLE GATT server |
| [cellular-iot](03-advanced/cellular-iot/) | SIM800L/SIM7000 backup connectivity |
| [config-manager](03-advanced/config-manager/) | Web-based Configuration Manager |
| [data-logger-advanced](03-advanced/data-logger-advanced/) | Advanced Data Logger (Multi-sensor + SD + RTC) |
| [deep-sleep-sensor](03-advanced/deep-sleep-sensor/) | Ultra-low power sensor |
| [energy-monitor](03-advanced/energy-monitor/) | CT clamp power monitor |
| [epaper-display](03-advanced/epaper-display/) | Low-power e-ink display |
| [esp-now-mesh](03-advanced/esp-now-mesh/) | Peer-to-peer mesh network |
| [esp32-cam-server](03-advanced/esp32-cam-server/) | ESP32-CAM Web Server |
| [esp32-cam-stream](03-advanced/esp32-cam-stream/) | Video streaming server |
| [fft-audio-analyzer](03-advanced/fft-audio-analyzer/) | Real-time spectrum analyzer |
| [file-manager-ui](03-advanced/file-manager-ui/) | File Manager Web UI |
| [fingerprint-auth](03-advanced/fingerprint-auth/) | R307 biometric access control |
| [freertos-multitask](03-advanced/freertos-multitask/) | FreeRTOS task management |
| [gps-tracker](03-advanced/gps-tracker/) | NEO-6M location tracking with maps |
| [heart-rate-monitor](03-advanced/heart-rate-monitor/) | Heart Rate Monitor (MAX30102) |
| [home-assistant-mqtt](03-advanced/home-assistant-mqtt/) | Home Assistant integration |
| [ir-remote-control](03-advanced/ir-remote-control/) | IR Remote Control |
| [led-matrix](03-advanced/led-matrix/) | MAX7219 scrolling text display |
| [lidar-distance](03-advanced/lidar-distance/) | VL53L0X/TF-Luna distance sensor |
| [line-follower-robot](03-advanced/line-follower-robot/) | Line Follower Robot |
| [lora-gateway](03-advanced/lora-gateway/) | LoRa Gateway (SX1278/RFM95) |
| [lvgl-gui](03-advanced/lvgl-gui/) | Professional touchscreen UI |
| [matter-device](03-advanced/matter-device/) | Smart home Matter protocol |
| [ml-inference](03-advanced/ml-inference/) | TensorFlow Lite Micro |
| [modbus-master](03-advanced/modbus-master/) | Industrial protocol for PLCs, sensors, and automation |
| [modbus-rtu](03-advanced/modbus-rtu/) | RS485 industrial protocol |
| [mp3-player](03-advanced/mp3-player/) | MP3 Player (DFPlayer Mini) |
| [multi-sensor-hub](03-advanced/multi-sensor-hub/) | Multi-Sensor Hub |
| [ntp-rtc-server](03-advanced/ntp-rtc-server/) | Network time with RTC backup |
| [ota-updates](03-advanced/ota-updates/) | Over-The-Air (OTA) Updates |
| [pid-controller](03-advanced/pid-controller/) | Temperature PID control |
| [pid-temperature](03-advanced/pid-temperature/) | PID Temperature Controller |
| [power-meter](03-advanced/power-meter/) | Power Meter (PZEM-004T v3.0) |
| [pwm-motor-control](03-advanced/pwm-motor-control/) | PWM Motor Controller |
| [realtime-charts](03-advanced/realtime-charts/) | Real-time Charts Dashboard |
| [rest-api-server](03-advanced/rest-api-server/) | REST API Server |
| [rf433-remote](03-advanced/rf433-remote/) | RF 433MHz Remote Control |
| [rfid-access-control](03-advanced/rfid-access-control/) | RC522 door access |
| [servo-controller](03-advanced/servo-controller/) | Multi-Servo Controller |
| [smart-irrigation](03-advanced/smart-irrigation/) | Smart Irrigation System |
| [stepper-motor-control](03-advanced/stepper-motor-control/) | A4988/DRV8825 CNC controller |
| [tft-display](03-advanced/tft-display/) | Master color displays for IoT dashboards and interfaces |
| [tft-touchscreen](03-advanced/tft-touchscreen/) | ILI9341 interactive display |
| [ultrasonic-radar](03-advanced/ultrasonic-radar/) | Ultrasonic Radar Display |
| [voice-recognition](03-advanced/voice-recognition/) | Offline voice commands |
| [watchdog-recovery](03-advanced/watchdog-recovery/) | Watchdog Timer & Auto-Recovery |
| [websocket-chat](03-advanced/websocket-chat/) | WebSocket Chat Room |
| [websocket-realtime](03-advanced/websocket-realtime/) | WebSocket Real-time Dashboard |
| [websocket-server](03-advanced/websocket-server/) | Real-time WebSocket dashboard |
| [wifi-manager](03-advanced/wifi-manager/) | WiFi Manager with Captive Portal |

### Expert (`04-expert/`)

| Project | What it does |
| --- | --- |
| [can-bus-vehicle-reader](04-expert/can-bus-vehicle-reader/) | OBD2 vehicle diagnostics (MCP2515) |
| [edge-impulse-vibration](04-expert/edge-impulse-vibration/) | TinyML Vibration Analysis |
| [ethernet-w5500-gateway](04-expert/ethernet-w5500-gateway/) | Hardwired W5500/LAN8720 Gateway |
| [rs485-modbus-master](04-expert/rs485-modbus-master/) | Industrial PLC Controller |
| [usb-hid-keyboard](04-expert/usb-hid-keyboard/) | USB Keyboard/BadUSB (S2/S3) |

### Security projects (`04-security-projects/`)

| Project | What it does |
| --- | --- |
| [captive-portal](04-security-projects/captive-portal/) | WiFi captive portal |
| [packet-sniffer](04-security-projects/packet-sniffer/) | 802.11 packet capture |
| [secure-ota](04-security-projects/secure-ota/) | Encrypted OTA updates |
| [wifi-deauther](04-security-projects/wifi-deauther/) | Deauth frame research |
| [wifi-scanner](04-security-projects/wifi-scanner/) | Network discovery tool |

### Cloud integration (`05-cloud-integration/`)

| Project | What it does |
| --- | --- |
| [aws-iot-core](05-cloud-integration/aws-iot-core/) | Amazon IoT Core MQTT |
| [azure-iot-hub](05-cloud-integration/azure-iot-hub/) | Microsoft Azure IoT |
| [blynk-app-control](05-cloud-integration/blynk-app-control/) | Blynk IoT App Control |
| [firebase-realtime](05-cloud-integration/firebase-realtime/) | Google Firebase RTDB |
| [google-cloud-iot](05-cloud-integration/google-cloud-iot/) | Google Cloud Pub/Sub (JWT) |
| [influxdb-cloud](05-cloud-integration/influxdb-cloud/) | InfluxDB Cloud 2.0 |
| [influxdb-grafana](05-cloud-integration/influxdb-grafana/) | Logs sensor data to InfluxDB for Grafana dashboards |
| [node-red](05-cloud-integration/node-red/) | Node-RED flow integration |
| [thingspeak-logger](05-cloud-integration/thingspeak-logger/) | Data visualization |

### Esp32 cam projects (`05-esp32-cam-projects/`)

| Project | What it does |
| --- | --- |
| [camera-webserver](05-esp32-cam-projects/camera-webserver/) | ESP32-CAM Web Server |
| [doorbell-cam](05-esp32-cam-projects/doorbell-cam/) | Video doorbell with PIR detection, push notifications, and two-way audio. |
| [face-detection](05-esp32-cam-projects/face-detection/) | Complete project for streaming video with real-time face detection. |
| [motion-capture](05-esp32-cam-projects/motion-capture/) | ESP32-CAM Motion Capture |
| [pan-tilt-cam](05-esp32-cam-projects/pan-tilt-cam/) | ESP32-CAM Pan-Tilt Controller |
| [qr-scanner](05-esp32-cam-projects/qr-scanner/) | ESP32-CAM QR Code Scanner |
| [sd-capture](05-esp32-cam-projects/sd-capture/) | ESP32-CAM SD Capture with Web Gallery |
| [streaming-rtsp](05-esp32-cam-projects/streaming-rtsp/) | Stream video via RTSP protocol for viewing in VLC, OBS, or NVR systems. |
| [telegram-camera](05-esp32-cam-projects/telegram-camera/) | Send photos to Telegram on demand or when motion is detected. |
| [timelapse](05-esp32-cam-projects/timelapse/) | Capture images at intervals and save to SD card for creating timelapse videos. |

### Testing (`05-testing/`)

| Project | What it does |
| --- | --- |
| [unit-tests](05-testing/unit-tests/) | ESP32/ESP8266 Unit Tests project with PlatformIO |

### Motor control (`06-motor-control/`)

| Project | What it does |
| --- | --- |
| [bldc-esc-control](06-motor-control/bldc-esc-control/) | Brushless Drone Motor ESC |
| [dc-motor-encoder](06-motor-control/dc-motor-encoder/) | PID Position Control |
| [haptic-feedback-drv2605](06-motor-control/haptic-feedback-drv2605/) | Haptic feedback driver |
| [servo-pca9685](06-motor-control/servo-pca9685/) | 16-Channel Servo Driver |
| [stepper-accelstepper](06-motor-control/stepper-accelstepper/) | Smooth accleration stepping |

### Display projects (`07-display-projects/`)

| Project | What it does |
| --- | --- |
| [epaper-7color](07-display-projects/epaper-7color/) | 7-Color eInk Display |
| [hub75-matrix-panel](07-display-projects/hub75-matrix-panel/) | RGB LED Matrix (DMA) |
| [nextion-hmi](07-display-projects/nextion-hmi/) | Touch HMI Screen |
| [vga-output](07-display-projects/vga-output/) | VGA Monitor Output |

### Audio synthesis (`08-audio-synthesis/`)

| Project | What it does |
| --- | --- |
| [i2s-synthesizer](08-audio-synthesis/i2s-synthesizer/) | DSP Sine wave generation (I2S) |
| [midi-controller](08-audio-synthesis/midi-controller/) | BLE MIDI Controller |
| [voice-changer](08-audio-synthesis/voice-changer/) | Real-time pitch shift (DSP) |

### Protocols advanced (`09-protocols-advanced/`)

| Project | What it does |
| --- | --- |
| [bacnet-mstp](09-protocols-advanced/bacnet-mstp/) | Building Automation RS485 |
| [canopen-node](09-protocols-advanced/canopen-node/) | CANopen industrial slave |
| [lora-mesh-network](09-protocols-advanced/lora-mesh-network/) | RadioHead Mesh Network |
| [zigbee-gateway](09-protocols-advanced/zigbee-gateway/) | Zigbee Coordination (ESP32-C6) |

### Retro gaming (`10-retro-gaming/`)

| Project | What it does |
| --- | --- |
| [ble-gamepad](10-retro-gaming/ble-gamepad/) | Bluetooth HID Gamepad |
| [nes-emulator](10-retro-gaming/nes-emulator/) | NES Emulator (Nofrendo wrapper) |
| [tetris-clone](10-retro-gaming/tetris-clone/) | OLED Tetris Logic |

### Wearables (`11-wearables/`)

| Project | What it does |
| --- | --- |
| [fall-detection](11-wearables/fall-detection/) | MPU6050 Fall Alert |
| [smart-watch-core](11-wearables/smart-watch-core/) | Time & Notification Center |
| [step-counter](11-wearables/step-counter/) | Pedometer Algorithm |

### Platform integration (`12-platform-integration/`)

| Project | What it does |
| --- | --- |
| [esp32-arduino-i2c](12-platform-integration/esp32-arduino-i2c/) | I2C Master to Arduino Slave |
| [esp32-rpi-mqtt](12-platform-integration/esp32-rpi-mqtt/) | WiFi Telemetry to RPi Broker |
| [esp32-rpi-serial](12-platform-integration/esp32-rpi-serial/) | High-speed JSON Serial to Pi |
| [esp32-stm32-uart](12-platform-integration/esp32-stm32-uart/) | UART Comms with STM32 |

### Component drivers (`13-component-drivers/`)

| Project | What it does |
| --- | --- |
| [adafruit-bno055](13-component-drivers/adafruit-bno055/) | 9-DOF Absolute Orientation |
| [adafruit-motor-shield](13-component-drivers/adafruit-motor-shield/) | DC Motor Control (V2 Shield) |
| [adafruit-neopixel-matrix](13-component-drivers/adafruit-neopixel-matrix/) | 8x8 Matrix Animations |
| [adafruit-seesaw](13-component-drivers/adafruit-seesaw/) | Capacitive Soil Sensor (I2C) |

### Hardware level (`14-hardware-level/`)

| Project | What it does |
| --- | --- |
| [ic-74hc595-shift-register](14-hardware-level/ic-74hc595-shift-register/) | GPIO Expansion (Bit Bang) |
| [ic-at24c256-eeprom](14-hardware-level/ic-at24c256-eeprom/) | External Non-Volatile Memory |
| [ic-l293d-motor-driver](14-hardware-level/ic-l293d-motor-driver/) | Direct H-Bridge GPIO logic |
| [ic-max7219-led-driver](14-hardware-level/ic-max7219-led-driver/) | 7-Segment Display Control |
| [ic-mcp3008-adc](14-hardware-level/ic-mcp3008-adc/) | 8-Channel 10-bit SPI ADC |
| [ic-pcf8574-io-expander](14-hardware-level/ic-pcf8574-io-expander/) | 8-bit I/O Expansion (I2C) |

### Tinyml ai (`15-tinyml-ai/`)

| Project | What it does |
| --- | --- |
| [motion-gesture-recognition](15-tinyml-ai/motion-gesture-recognition/) | Accelerometer ML Inference |
| [person-detection-cam](15-tinyml-ai/person-detection-cam/) | ESP32-CAM Vision Logic |
| [voice-keyword-spotting](15-tinyml-ai/voice-keyword-spotting/) | TensorFlow Lite Micro Audio |

### Freertos os (`16-freertos-os/`)

| Project | What it does |
| --- | --- |
| [dual-core-processing](16-freertos-os/dual-core-processing/) | Pinned Tasks (Core 0 vs Core 1) |
| [secure-queue-messaging](16-freertos-os/secure-queue-messaging/) | Inter-task Communication |
| [semaphore-synchronization](16-freertos-os/semaphore-synchronization/) | Binary Semaphores (Sync) |
| [software-watchdog](16-freertos-os/software-watchdog/) | Task Health Monitoring |

### Power mastery (`17-power-mastery/`)

| Project | What it does |
| --- | --- |
| [dynamic-frequency-scaling](17-power-mastery/dynamic-frequency-scaling/) | Runtime CPU Clock Scaling |
| [hibernation-mode](17-power-mastery/hibernation-mode/) | Ultra-Low Power State |
| [touch-wake-stub](17-power-mastery/touch-wake-stub/) | Wake from Deep Sleep via Touch |

### Gnss positioning (`18-gnss-positioning/`)

| Project | What it does |
| --- | --- |
| [geofence-calculator](18-gnss-positioning/geofence-calculator/) | Haversine Distance Logic |
| [gps-data-logger](18-gnss-positioning/gps-data-logger/) | NMEA Parsing (TinyGPS++) |

### Epaper displays (`19-epaper-displays/`)

| Project | What it does |
| --- | --- |
| [epaper-badge](19-epaper-displays/epaper-badge/) | Wearable Name Tag |
| [epaper-partial-refresh](19-epaper-displays/epaper-partial-refresh/) | High-Speed Partial Updates |
| [epaper-weather-station](19-epaper-displays/epaper-weather-station/) | GxEPD2 2.9" Weather Display |

### Database storage (`20-database-storage/`)

| Project | What it does |
| --- | --- |
| [littlefs-file-manager](20-database-storage/littlefs-file-manager/) | Internal Flash File Server |
| [nvs-preferences](20-database-storage/nvs-preferences/) | Key-Value Persistent Storage |
| [sqlite-embedded](20-database-storage/sqlite-embedded/) | SQL Database on SD Card |

### Motor control advanced (`21-motor-control-advanced/`)

| Project | What it does |
| --- | --- |
| [accel-stepper-control](21-motor-control-advanced/accel-stepper-control/) | Smooth Acceleration Profiles |
| [bldc-esc-control](21-motor-control-advanced/bldc-esc-control/) | Drone Motor (ESC) Physics |
| [servo-easing](21-motor-control-advanced/servo-easing/) | Non-Blocking Organic Motion |

### Wired ethernet (`22-wired-ethernet/`)

| Project | What it does |
| --- | --- |
| [eth-mqtt-client](22-wired-ethernet/eth-mqtt-client/) | Reliable MQTT over RJ45 |
| [eth-static-ip](22-wired-ethernet/eth-static-ip/) | Enterprise Network Config |
| [lan8720-eth-server](22-wired-ethernet/lan8720-eth-server/) | LAN8720 RMII Web Server |

### Modern smart home (`23-modern-smart-home/`)

| Project | What it does |
| --- | --- |
| [alexa-voice-control](23-modern-smart-home/alexa-voice-control/) | Emulated Belkin WeMo (FauxMO) |
| [apple-homekit-homespan](23-modern-smart-home/apple-homekit-homespan/) | Native HomeKit (No Bridge) |
| [home-assistant-webhook](23-modern-smart-home/home-assistant-webhook/) | Direct API Push to HA |
| [matter-light-bulb](23-modern-smart-home/matter-light-bulb/) | Matter Protocol (C6/S3) |

### Tools (`tools/`)

| Project | What it does |
| --- | --- |
| [i2c-scanner](tools/i2c-scanner/) | Find I2C device addresses |

### Design write-ups

Longer plans for multi-board builds, without code yet:
[Wi-Fi weather station](01-wifi-weather-station/), [BLE sensor network](02-ble-sensor-network/),
[home automation hub](03-home-automation-hub/) and [LoRa long-range network](04-lora-long-range-network/).

## Tools and references

| Path | What it is |
| --- | --- |
| [tools/setup-environment.sh](tools/setup-environment.sh) | Installs the PlatformIO CLI |
| [tools/setup-mqtt-broker.sh](tools/setup-mqtt-broker.sh) | Runs a Mosquitto broker in Docker |
| [tools/setup-monitoring-stack.sh](tools/setup-monitoring-stack.sh) | Runs InfluxDB and Grafana in Docker |
| [tools/health_check.py](tools/health_check.py) | Checks each project for a `platformio.ini`, `src/main.cpp` and README |
| [tools/add-esp32c5.py](tools/add-esp32c5.py) | Adds an ESP32-C5 environment to the `platformio.ini` files |
| [python-simulation/](python-simulation/) | Power-budget and MQTT analytics simulations in Python |
| [CHEAT_SHEET.md](CHEAT_SHEET.md), [PROJECT_IDEAS.md](PROJECT_IDEAS.md) | Quick reference and project ideas |
| [docs/](docs/) | Hardware reference, sensor wiring, library reference, ESP32-C5 notes |

## Setting up ESP-IDF (optional)

PlatformIO covers every project here. For native ESP-IDF work:

```bash
mkdir -p ~/esp && cd ~/esp
git clone -b v5.2 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf && ./install.sh esp32,esp32s3 && . ./export.sh
```

| Board | CPU | Flash | RAM | Bluetooth | USB |
| --- | --- | --- | --- | --- | --- |
| ESP32-S3 | Xtensa LX7 dual-core, 240 MHz | 8-16 MB | 512 KB SRAM + PSRAM | BLE 5.0 | Native |
| ESP32 | Xtensa LX6 dual-core, 240 MHz | 4 MB | 520 KB SRAM | BLE 4.2 | CP2102/CH340 |
| ESP32-C5 | RISC-V single-core, 240 MHz | 4-8 MB | 384 KB SRAM | BLE 5 | Native |
| ESP8266 | Xtensa L106, 80 MHz | 4 MB | ~50 KB usable | none | CH340/CP2102 |
