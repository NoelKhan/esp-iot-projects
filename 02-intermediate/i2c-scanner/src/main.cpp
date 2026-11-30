/**
 * I2C Scanner & Analyzer
 * Debugging tool for I2C devices
 * Finds addresses, tests communication, web interface
 */

#include <Arduino.h>
#include <Wire.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>

// I2C Pins (adjust for your board)
#define SDA_PIN 21
#define SCL_PIN 22

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

AsyncWebServer server(80);
String scanResults = "";

// Known I2C devices
struct I2CDevice {
  uint8_t address;
  const char* name;
};

I2CDevice knownDevices[] = {
  {0x20, "MCP23017 I/O Expander"},
  {0x27, "LCD 1602/2004"},
  {0x3C, "OLED SSD1306 128x64"},
  {0x3D, "OLED SSD1306 128x64 (Alt)"},
  {0x40, "Si7021 Temp/Humidity"},
  {0x48, "ADS1115 ADC"},
  {0x50, "AT24C32 EEPROM"},
  {0x57, "AT24C32 EEPROM (Alt)"},
  {0x68, "DS3231 RTC / MPU6050"},
  {0x76, "BMP280/BME280"},
  {0x77, "BMP280/BME280 (Alt)"}
};

const char* getDeviceName(uint8_t addr) {
  for (auto &dev : knownDevices) {
    if (dev.address == addr) return dev.name;
  }
  return "Unknown Device";
}

void scanI2C() {
  Serial.println("\n🔍 Scanning I2C bus...");
  scanResults = "";
  int count = 0;
  
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte error = Wire.endTransmission();
    
    if (error == 0) {
      count++;
      String hex = String(addr, HEX);
      if (hex.length() == 1) hex = "0" + hex;
      
      Serial.printf("✅ Found device at 0x%s - %s\n", hex.c_str(), getDeviceName(addr));
      scanResults += "0x" + hex + " - " + getDeviceName(addr) + "\n";
    }
  }
  
  if (count == 0) {
    Serial.println("❌ No I2C devices found!");
    scanResults = "No devices found. Check wiring!";
  } else {
    Serial.printf("\n✅ Found %d device(s)\n", count);
  }
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>I2C Scanner</title>
  <style>
    body { font-family: monospace; background: #1a1a1a; color: #0f0; padding: 20px; }
    button { background: #0f0; color: black; padding: 15px 30px; border: none; cursor: pointer; font-size: 18px; }
    pre { background: #0a0a0a; padding: 20px; border: 2px solid #0f0; }
  </style>
</head>
<body>
  <h1>🔍 I2C Scanner</h1>
  <button onclick="scan()">Scan Now</button>
  <h2>Results:</h2>
  <pre id="results">Click "Scan Now" to start...</pre>
  <script>
    function scan() {
      document.getElementById('results').textContent = 'Scanning...';
      fetch('/scan').then(r => r.text()).then(data => {
        document.getElementById('results').textContent = data;
      });
    }
    scan();
  </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔍 I2C Scanner");
  Serial.println("===============\n");
  
  Wire.begin(SDA_PIN, SCL_PIN);
  scanI2C();
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req){ req->send(200, "text/html", html); });
  server.on("/scan", HTTP_GET, [](AsyncWebServerRequest *req){
    scanI2C();
    req->send(200, "text/plain", scanResults);
  });
  
  server.begin();
  Serial.println("📱 http://" + WiFi.localIP().toString());
}

void loop() {
  delay(1000);
}
