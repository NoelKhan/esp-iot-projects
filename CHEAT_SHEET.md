# ESP32/ESP8266 Quick Reference Cheat Sheet

## 📌 Pin Reference

### ESP32 DevKit

```
┌─────────────────────────────────────┐
│           ESP32 DevKit              │
├─────────────────────────────────────┤
│  GPIO  │ Function        │ Notes   │
├────────┼─────────────────┼─────────┤
│ 0      │ BOOT button     │ Strapping│
│ 1      │ TX0             │ Serial   │
│ 2      │ Built-in LED    │ Output OK│
│ 3      │ RX0             │ Serial   │
│ 4      │ GPIO            │ ADC2     │
│ 5      │ GPIO            │ Strapping│
│ 12     │ GPIO            │ Strapping│
│ 13-15  │ GPIO            │ Safe     │
│ 16-17  │ GPIO            │ PSRAM    │
│ 18-19  │ SPI             │ VSPI     │
│ 21     │ I2C SDA         │ Default  │
│ 22     │ I2C SCL         │ Default  │
│ 23     │ SPI MOSI        │ VSPI     │
│ 25-27  │ DAC/GPIO        │ Analog   │
│ 32-39  │ GPIO            │ Input OK │
│ 34-39  │ INPUT ONLY      │ No pullup│
└────────┴─────────────────┴─────────┘

⚠️  GPIOs 6-11: Connected to flash - DON'T USE
⚠️  GPIOs 34-39: Input only, no internal pull-up
```

### ESP8266 NodeMCU

```
┌─────────────────────────────────────┐
│         ESP8266 NodeMCU             │
├─────────────────────────────────────┤
│  GPIO  │ Label │ Function          │
├────────┼───────┼───────────────────┤
│ 0      │ D3    │ BOOT, FLASH       │
│ 1      │ TX    │ Serial TX         │
│ 2      │ D4    │ Built-in LED      │
│ 3      │ RX    │ Serial RX         │
│ 4      │ D2    │ I2C SDA           │
│ 5      │ D1    │ I2C SCL           │
│ 12     │ D6    │ SPI MISO          │
│ 13     │ D7    │ SPI MOSI          │
│ 14     │ D5    │ SPI CLK           │
│ 15     │ D8    │ SPI CS (boot)     │
│ 16     │ D0    │ Wake from sleep   │
│ A0     │ A0    │ Analog (0-1V)     │
└────────┴───────┴───────────────────┘
```

---

## 🔧 PlatformIO Commands

```bash
# Project Management
pio project init --board esp32dev     # New ESP32 project
pio project init --board nodemcuv2    # New ESP8266 project
pio project init --board esp32-s3-devkitc-1  # ESP32-S3

# Build & Upload
pio run                    # Build only
pio run -e esp32           # Build specific environment
pio run -t upload          # Build and upload
pio run -t upload -e esp32 # Upload to specific env
pio run -t clean           # Clean build files

# Monitor & Debug
pio device monitor         # Open serial monitor
pio device monitor -b 115200  # Specific baud rate
pio device list            # List connected devices

# Libraries
pio lib search "mqtt"      # Search libraries
pio lib install "PubSubClient"  # Install library
pio lib list               # List installed libs
pio lib update             # Update all libraries

# Advanced
pio run -t erase           # Erase flash
pio run -t uploadfs        # Upload filesystem (SPIFFS/LittleFS)
```

---

## 📡 WiFi Quick Reference

```cpp
// Connect to WiFi
WiFi.begin("SSID", "PASSWORD");
while (WiFi.status() != WL_CONNECTED) delay(500);

// Get info
WiFi.localIP()        // IP address
WiFi.RSSI()           // Signal strength
WiFi.macAddress()     // MAC address
WiFi.SSID()           // Connected network

// Access Point mode
WiFi.softAP("ESP-AP", "password");
WiFi.softAPIP()       // AP IP (192.168.4.1)

// Disconnect
WiFi.disconnect()     // Disconnect from AP
WiFi.mode(WIFI_OFF)   // Turn off WiFi
```

---

## 🔌 GPIO Quick Reference

```cpp
// Digital
pinMode(pin, OUTPUT);      // Set as output
pinMode(pin, INPUT);       // Set as input
pinMode(pin, INPUT_PULLUP); // Input with pull-up
digitalWrite(pin, HIGH);   // Set HIGH
digitalWrite(pin, LOW);    // Set LOW
digitalRead(pin);          // Read state

// Analog (ADC)
analogRead(pin);           // Read 0-4095 (ESP32)
analogReadResolution(12);  // Set resolution (9-12 bits)
analogSetAttenuation(ADC_11db);  // 0-3.3V range

// PWM (ESP32)
ledcSetup(channel, freq, resolution);
ledcAttachPin(pin, channel);
ledcWrite(channel, duty);  // 0-255 (8-bit)

// PWM (ESP8266)
analogWrite(pin, value);   // 0-1023
analogWriteFreq(1000);     // Set frequency
```

---

## 📨 MQTT Quick Reference

```cpp
#include <PubSubClient.h>

WiFiClient wifi;
PubSubClient mqtt(wifi);

// Setup
mqtt.setServer("broker.com", 1883);
mqtt.setCallback(callback);

// Connect
mqtt.connect("client-id");
mqtt.connect("id", "user", "pass");

// Publish
mqtt.publish("topic", "message");
mqtt.publish("topic", "msg", true);  // Retained

// Subscribe
mqtt.subscribe("topic");
mqtt.subscribe("topic/#");  // Wildcard

// Loop (required!)
mqtt.loop();

// Callback
void callback(char* topic, byte* payload, unsigned int len) {
  // Handle message
}
```

---

## 😴 Deep Sleep Quick Reference

```cpp
// ESP32
#include <esp_sleep.h>

// Timer wakeup
esp_sleep_enable_timer_wakeup(10 * 1000000);  // 10 seconds
esp_deep_sleep_start();

// External wakeup
esp_sleep_enable_ext0_wakeup(GPIO_NUM_33, 1);  // Wake on HIGH

// RTC memory (survives sleep)
RTC_DATA_ATTR int counter = 0;

// ESP8266 (connect GPIO16 to RST)
ESP.deepSleep(10e6);  // 10 seconds
```

---

## 🔐 Common Libraries

```ini
# platformio.ini lib_deps examples

# JSON
bblanchon/ArduinoJson@^7.0.4

# MQTT
knolleary/PubSubClient@^2.8

# HTTP Client
arduino-libraries/ArduinoHttpClient@^0.6.0

# Async Web Server (ESP32)
me-no-dev/ESPAsyncWebServer@^1.2.4
me-no-dev/AsyncTCP@^1.1.1

# Async Web Server (ESP8266)
me-no-dev/ESPAsyncWebServer@^1.2.4
me-no-dev/ESPAsyncTCP@^1.2.2

# WiFiManager
https://github.com/tzapu/WiFiManager.git

# DHT Sensor
adafruit/DHT sensor library@^1.4.6

# OLED Display
adafruit/Adafruit SSD1306@^2.5.9

# NeoPixel
adafruit/Adafruit NeoPixel@^1.12.0

# Time/NTP
arduino-libraries/NTPClient@^3.2.1
```

---

## 🐛 Troubleshooting

| Problem | Solution |
|---------|----------|
| Upload fails | Hold BOOT button, try again |
| No serial output | Check baud rate (115200) |
| WiFi won't connect | Check 2.4GHz, verify credentials |
| Brownout reset | Use better power supply |
| Guru Meditation | Stack overflow, check memory |
| Task watchdog | Add `yield()` in long loops |
| Flash read error | Erase flash, re-upload |

---

## 📊 Memory Tips

```cpp
// Check memory
ESP.getFreeHeap()          // Free RAM
ESP.getHeapSize()          // Total RAM (ESP32)
ESP.getFlashChipSize()     // Flash size

// Save RAM
PROGMEM                    // Store in flash
F("string")                // Flash strings
constexpr                  // Compile-time constants

// Avoid
String += in loops         // Fragments heap
Large local arrays         // Use heap or PROGMEM
```
