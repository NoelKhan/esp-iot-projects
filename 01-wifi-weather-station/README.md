# WiFi Weather Station

**Build a complete IoT weather station with ESP32**

Monitor temperature, humidity, and pressure. Display on OLED screen and send data to the cloud. Access from anywhere via web dashboard.

---

## 🎯 What You'll Learn

- ESP32 WiFi connectivity
- I2C sensor communication (BME280)
- SPI display control (OLED)
- Web server creation
- JSON data formatting
- Cloud integration (optional)

**Difficulty**: ⭐⭐ Beginner  
**Time**: 4-6 hours  
**Cost**: ~$25

---

## 📦 Required Parts

| Part | Quantity | Price | Link |
|------|----------|-------|------|
| ESP32 DevKit | 1 | $8 | Amazon/AliExpress |
| BME280 Sensor | 1 | $5 | I2C version |
| 0.96" OLED Display | 1 | $5 | 128x64, I2C |
| Breadboard | 1 | $3 | Half size |
| Jumper Wires | 10 | $2 | M-M wires |
| USB Cable | 1 | $2 | USB-C or Micro |

**Total**: ~$25

---

## 🔌 Wiring Diagram

```
ESP32          BME280 Sensor
-----          -------------
3.3V    -----> VCC
GND     -----> GND
GPIO21  -----> SDA
GPIO22  -----> SCL

ESP32          OLED Display
-----          -------------
3.3V    -----> VCC
GND     -----> GND
GPIO21  -----> SDA  (shared with BME280)
GPIO22  -----> SCL  (shared with BME280)
```

**Note**: Both devices use I2C on same bus. ESP32 GPIO21 = SDA, GPIO22 = SCL.

---

## 💻 Code

### Step 1: Install Libraries

Open Arduino IDE or PlatformIO:

```cpp
// Install these libraries:
// 1. Adafruit BME280 Library
// 2. Adafruit SSD1306
// 3. Adafruit GFX Library
```

**Arduino IDE**: Tools → Manage Libraries → Search and install  
**PlatformIO**: Add to `platformio.ini`:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps = 
    adafruit/Adafruit BME280 Library@^2.2.2
    adafruit/Adafruit SSD1306@^2.5.7
    adafruit/Adafruit GFX Library@^1.11.3
```

---

### Step 2: Complete Code

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// WiFi credentials - CHANGE THESE!
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// I2C pins
#define I2C_SDA 21
#define I2C_SCL 22

// OLED display
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// BME280 sensor
Adafruit_BME280 bme;

// Web server on port 80
WebServer server(80);

// Sensor readings
float temperature = 0;
float humidity = 0;
float pressure = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("Weather Station Starting...");

  // Initialize I2C
  Wire.begin(I2C_SDA, I2C_SCL);

  // Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed");
    while(1);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Weather Station");
  display.println("Initializing...");
  display.display();

  // Initialize BME280
  if (!bme.begin(0x76)) {  // Try 0x77 if 0x76 doesn't work
    Serial.println("Could not find BME280 sensor!");
    display.println("BME280 ERROR!");
    display.display();
    while (1);
  }

  // Connect to WiFi
  display.println("Connecting WiFi...");
  display.display();
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  display.clearDisplay();
  display.setCursor(0,0);
  display.println("WiFi Connected!");
  display.print("IP: ");
  display.println(WiFi.localIP());
  display.display();
  delay(2000);

  // Setup web server routes
  server.on("/", handleRoot);
  server.on("/api/data", handleAPIData);
  server.begin();
  
  Serial.println("HTTP server started");
}

void loop() {
  // Handle web server requests
  server.handleClient();

  // Read sensors every 2 seconds
  static unsigned long lastRead = 0;
  if (millis() - lastRead > 2000) {
    lastRead = millis();
    
    temperature = bme.readTemperature();
    humidity = bme.readHumidity();
    pressure = bme.readPressure() / 100.0F; // Convert to hPa

    // Print to serial
    Serial.printf("Temp: %.1f°C | Humidity: %.1f%% | Pressure: %.1f hPa\n",
                  temperature, humidity, pressure);

    // Update OLED display
    updateDisplay();
  }
}

void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);
  
  display.println("Weather Station");
  display.println("----------------");
  
  display.setTextSize(2);
  display.printf("%.1fC\n", temperature);
  
  display.setTextSize(1);
  display.printf("Humidity: %.1f%%\n", humidity);
  display.printf("Press: %.0f hPa\n", pressure);
  
  display.display();
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>Weather Station</title>";
  html += "<style>";
  html += "body { font-family: Arial; margin: 40px; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; }";
  html += ".container { max-width: 600px; margin: 0 auto; background: rgba(255,255,255,0.1); padding: 30px; border-radius: 20px; backdrop-filter: blur(10px); }";
  html += "h1 { text-align: center; font-size: 2.5em; margin-bottom: 30px; }";
  html += ".reading { background: rgba(255,255,255,0.2); padding: 20px; margin: 15px 0; border-radius: 15px; text-align: center; }";
  html += ".value { font-size: 3em; font-weight: bold; margin: 10px 0; }";
  html += ".label { font-size: 1.2em; opacity: 0.9; }";
  html += ".refresh { background: #4CAF50; color: white; border: none; padding: 15px 30px; font-size: 1.1em; border-radius: 10px; cursor: pointer; margin-top: 20px; }";
  html += ".refresh:hover { background: #45a049; }";
  html += "</style>";
  html += "</head><body>";
  html += "<div class='container'>";
  html += "<h1>🌤️ Weather Station</h1>";
  
  html += "<div class='reading'>";
  html += "<div class='label'>Temperature</div>";
  html += "<div class='value'>" + String(temperature, 1) + "°C</div>";
  html += "</div>";
  
  html += "<div class='reading'>";
  html += "<div class='label'>Humidity</div>";
  html += "<div class='value'>" + String(humidity, 1) + "%</div>";
  html += "</div>";
  
  html += "<div class='reading'>";
  html += "<div class='label'>Pressure</div>";
  html += "<div class='value'>" + String(pressure, 1) + " hPa</div>";
  html += "</div>";
  
  html += "<center><button class='refresh' onclick='location.reload()'>🔄 Refresh</button></center>";
  html += "</div>";
  
  html += "<script>";
  html += "setInterval(() => location.reload(), 10000);"; // Auto-refresh every 10 seconds
  html += "</script>";
  html += "</body></html>";
  
  server.send(200, "text/html", html);
}

void handleAPIData() {
  String json = "{";
  json += "\"temperature\":" + String(temperature, 2) + ",";
  json += "\"humidity\":" + String(humidity, 2) + ",";
  json += "\"pressure\":" + String(pressure, 2);
  json += "}";
  
  server.send(200, "application/json", json);
}
```

---

## 🚀 Upload and Test

### Step 1: Configure WiFi

In the code, change:

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

### Step 2: Upload

1. Connect ESP32 via USB
2. Select board: ESP32 Dev Module
3. Select port
4. Click Upload
5. Open Serial Monitor (115200 baud)

### Step 3: Find IP Address

Watch Serial Monitor for:

```
WiFi connected!
IP address: 192.168.1.XXX
```

### Step 4: Access Web Interface

Open browser and go to: `http://192.168.1.XXX`

You should see beautiful weather dashboard! 🎉

---

## 📊 Features

### Local Display

- Temperature in Celsius (large)
- Humidity percentage
- Atmospheric pressure in hPa
- Updates every 2 seconds

### Web Dashboard

- Beautiful gradient design
- Real-time readings
- Auto-refresh every 10 seconds
- Mobile responsive
- Access from any device on same network

### JSON API

- Endpoint: `/api/data`
- Returns JSON with all readings
- Perfect for integrating with other apps

Example response:

```json
{
  "temperature": 23.45,
  "humidity": 58.23,
  "pressure": 1013.25
}
```

---

## 🔧 Troubleshooting

### BME280 Not Found

**Problem**: "Could not find BME280 sensor!"

**Solutions**:

1. Check wiring (SDA to GPIO21, SCL to GPIO22)
2. Try different I2C address:

   ```cpp
   bme.begin(0x77)  // Instead of 0x76
   ```

3. Run I2C scanner to find address
4. Check 3.3V power connection

### OLED Not Working

**Problem**: Display stays blank

**Solutions**:

1. Check I2C address (usually 0x3C)
2. Verify wiring
3. Try different OLED address:

   ```cpp
   display.begin(SSD1306_SWITCHCAPVCC, 0x3D)
   ```

### WiFi Won't Connect

**Problem**: Stuck at "Connecting..."

**Solutions**:

1. Verify SSID and password are correct
2. Check 2.4GHz WiFi (ESP32 doesn't support 5GHz)
3. Move closer to router
4. Check router allows new devices

### Readings Look Wrong

**Problem**: Temperature shows 0 or crazy values

**Solutions**:

1. Check sensor isn't touching metal (false readings)
2. Wait 1-2 minutes for sensor to stabilize
3. Verify 3.3V power (not 5V!)
4. Check I2C pullup resistors (usually built-in)

---

## 🎨 Enhancements

### Add More Sensors

```cpp
// UV Index Sensor (VEML6070)
// Air Quality (MQ135)
// Light Level (BH1750)
// Rain Detector
```

### Cloud Integration

**ThingSpeak** (free):

```cpp
#include <HTTPClient.h>

void sendToThingSpeak() {
  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=YOUR_KEY";
  url += "&field1=" + String(temperature);
  url += "&field2=" + String(humidity);
  url += "&field3=" + String(pressure);
  
  http.begin(url);
  int httpCode = http.GET();
  http.end();
}
```

### Historical Data

Add SD card to log data:

```cpp
#include <SD.h>
#include <SPI.h>

void logToSD() {
  File dataFile = SD.open("weather.csv", FILE_APPEND);
  if (dataFile) {
    dataFile.printf("%lu,%.2f,%.2f,%.2f\n", 
                    millis(), temperature, humidity, pressure);
    dataFile.close();
  }
}
```

### MQTT for Home Assistant

```cpp
#include <PubSubClient.h>

WiFiClient espClient;
PubSubClient mqtt(espClient);

void publishMQTT() {
  mqtt.publish("home/weather/temperature", String(temperature).c_str());
  mqtt.publish("home/weather/humidity", String(humidity).c_str());
  mqtt.publish("home/weather/pressure", String(pressure).c_str());
}
```

---

## 📱 Mobile App Ideas

Use the JSON API to create:

- React Native app
- Flutter app
- iOS/Android native app
- Alexa skill ("Alexa, what's the temperature?")

---

## 🎓 What You Learned

✅ ESP32 WiFi configuration and connection  
✅ I2C protocol for multiple devices on same bus  
✅ Web server creation and HTML serving  
✅ JSON API for data exchange  
✅ OLED display graphics  
✅ Real-time sensor reading  
✅ Asynchronous programming (non-blocking code)

---

## 🚀 Next Steps

1. **Build It!** - Order parts and assemble
2. **Customize** - Change colors, add features
3. **Add Forecasting** - Integrate weather API
4. **Go Solar** - Add battery and solar panel
5. **Outdoor Housing** - 3D print waterproof case

---

*Ready for the next project? Check out the Bluetooth sensor network!*
