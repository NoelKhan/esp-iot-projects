# Library Dependencies Quick Reference

## Common Libraries by Function

### WiFi & Networking

```ini
# ESP32 WiFi (built-in)
# No extra library needed

# ESP8266 WiFi (built-in)  
# No extra library needed

# WiFiManager (captive portal config)
lib_deps = tzapu/WiFiManager@^0.16.0

# Async Web Server
lib_deps = 
  me-no-dev/ESPAsyncWebServer@^1.2.4
  me-no-dev/AsyncTCP@^1.1.1      ; ESP32
  me-no-dev/ESPAsyncTCP@^1.2.2   ; ESP8266
```

### MQTT

```ini
# PubSubClient (simple)
lib_deps = knolleary/PubSubClient@^2.8

# AsyncMqttClient (non-blocking)
lib_deps = marvinroger/AsyncMqttClient@^0.9.0
```

### JSON

```ini
lib_deps = bblanchon/ArduinoJson@^7.0.4
```

### Display

```ini
# OLED SSD1306
lib_deps = 
  adafruit/Adafruit SSD1306@^2.5.10
  adafruit/Adafruit GFX Library@^1.11.9

# TFT (ILI9341, ST7789, etc.)
lib_deps = bodmer/TFT_eSPI@^2.5.43

# E-Paper
lib_deps = zinggjm/GxEPD2@^1.5.8

# LVGL (GUI Framework)
lib_deps = lvgl/lvgl@^8.3.11
```

### Sensors

```ini
# DHT22/DHT11
lib_deps = adafruit/DHT sensor library@^1.4.6

# BME280 (Temp/Humidity/Pressure)
lib_deps = adafruit/Adafruit BME280 Library@^2.2.4

# DS18B20 (Temperature)
lib_deps = 
  paulstoffregen/OneWire@^2.3.8
  milesburton/DallasTemperature@^3.11.0

# BMP280 (Pressure)
lib_deps = adafruit/Adafruit BMP280 Library@^2.6.8

# MPU6050 (Accelerometer/Gyro)
lib_deps = adafruit/Adafruit MPU6050@^2.2.6
```

### LED Control

```ini
# NeoPixel (WS2812B)
lib_deps = adafruit/Adafruit NeoPixel@^1.12.0

# FastLED (advanced)
lib_deps = fastled/FastLED@^3.6.0
```

### Motor Control

```ini
# AccelStepper
lib_deps = waspinator/AccelStepper@^1.64

# Servo
lib_deps = madhephaestus/ESP32Servo@^1.2.0
```

### Communication

```ini
# I2C Scanner (no library needed)
# SPI (built-in)
# UART (built-in)

# SoftwareSerial (ESP8266)
lib_deps = plerup/EspSoftwareSerial@^8.1.0

# CAN Bus
lib_deps = sandeepmistry/CAN@^0.3.1

# RS485/Modbus
lib_deps = emelianov/modbus-esp8266@^4.1.0
```

### RFID & NFC

```ini
# MFRC522 (RC522 module)
lib_deps = miguelbalboa/MFRC522@^1.4.10

# PN532 NFC
lib_deps = adafruit/Adafruit PN532@^1.3.2
```

### GPS

```ini
lib_deps = mikalhart/TinyGPSPlus@^1.0.3
```

### Audio

```ini
# DFPlayer
lib_deps = dfrobot/DFRobotDFPlayerMini@^1.0.6

# I2S Audio
# Built-in ESP32 driver
```

### Time & RTC

```ini
# DS3231 RTC
lib_deps = adafruit/RTClib@^2.1.3

# NTP (built-in with configTime())
```

### Storage

```ini
# SD Card
lib_deps = arduino-libraries/SD@^1.2.4

# SPIFFS/LittleFS (built-in ESP32)

# Preferences (built-in ESP32)
```

### Security & Crypto

```ini
# AES Encryption
lib_deps = spaniakos/AES@^0.0.1

# TLS (built-in with WiFiClientSecure)
```

### OTA Updates

```ini
# ArduinoOTA (built-in)

# ElegantOTA (web interface)
lib_deps = ayushsharma82/ElegantOTA@^3.1.1
```

### Cloud Services

```ini
# AWS IoT
lib_deps = 
  256dpi/MQTT@^2.5.2
  aws/aws-iot-device-sdk@^0.3.0

# Firebase
lib_deps = mobizt/Firebase-ESP-Client@^4.4.11

# Blynk
lib_deps = blynkkk/Blynk@^1.3.2
```

### Machine Learning

```ini
# TensorFlow Lite Micro
lib_deps = tanakamasayuki/TensorFlowLite_ESP32@^2.0.0

# Edge Impulse (deploy from studio)
```

---

## Platform-Specific Notes

### ESP32

```ini
[env:esp32]
platform = espressif32
board = esp32dev
framework = arduino
```

### ESP32-S3 (with USB)

```ini
[env:esp32s3]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
build_flags = -DARDUINO_USB_CDC_ON_BOOT=1
```

### ESP32-S3 (with PSRAM)

```ini
[env:esp32s3]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
build_flags = 
  -DARDUINO_USB_CDC_ON_BOOT=1
  -DBOARD_HAS_PSRAM
board_build.arduino.memory_type = qio_opi
```

### ESP8266

```ini
[env:esp8266]
platform = espressif8266
board = nodemcuv2
framework = arduino
```

---

## Partition Schemes

### For large applications

```ini
board_build.partitions = huge_app.csv
```

### For OTA support

```ini
board_build.partitions = min_spiffs.csv
```

### Custom partitions

```ini
board_build.partitions = partitions.csv
```

---

## Useful Build Flags

```ini
build_flags = 
  -D DEBUG_ESP_PORT=Serial    ; Enable debug
  -D CORE_DEBUG_LEVEL=5       ; Verbose debug
  -D CONFIG_ASYNC_TCP_RUNNING_CORE=1
  -D CONFIG_ASYNC_TCP_USE_WDT=0
  -Wall                       ; Enable warnings
  -Wextra
```
