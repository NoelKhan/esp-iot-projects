/**
 * Advanced Data Logger (Multi-sensor + SD + RTC)
 * DS3231 RTC, BME280, SD card CSV logging
 * Timestamp accuracy, scheduled logging
 */

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_BME280.h>
#include <RTClib.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

#define SD_CS 5

Adafruit_BME280 bme;
RTC_DS3231 rtc;
AsyncWebServer server(80);

unsigned long logInterval = 60000;  // 1 minute
unsigned long lastLog = 0;
String currentFilename = "";

bool initSD() {
  if (!SD.begin(SD_CS)) {
    Serial.println("❌ SD card failed!");
    return false;
  }
  Serial.println("✅ SD card ready");
  return true;
}

void createLogFile() {
  DateTime now = rtc.now();
  char filename[32];
  sprintf(filename, "/log_%04d%02d%02d.csv", now.year(), now.month(), now.day());
  currentFilename = String(filename);
  
  // Create file with header if doesn't exist
  if (!SD.exists(filename)) {
    File file = SD.open(filename, FILE_WRITE);
    if (file) {
      file.println("Timestamp,Temperature,Humidity,Pressure,Altitude");
      file.close();
      Serial.println("📝 Created: " + String(filename));
    }
  }
}

void logData() {
  DateTime now = rtc.now();
  
  float temp = bme.readTemperature();
  float humidity = bme.readHumidity();
  float pressure = bme.readPressure() / 100.0F;
  float altitude = bme.readAltitude(1013.25);
  
  // Open file and append data
  File file = SD.open(currentFilename, FILE_APPEND);
  if (file) {
    char timestamp[32];
    sprintf(timestamp, "%04d-%02d-%02d %02d:%02d:%02d",
      now.year(), now.month(), now.day(),
      now.hour(), now.minute(), now.second());
    
    file.print(timestamp);
    file.print(",");
    file.print(temp, 2);
    file.print(",");
    file.print(humidity, 2);
    file.print(",");
    file.print(pressure, 2);
    file.print(",");
    file.println(altitude, 2);
    
    file.close();
    
    Serial.printf("📊 Logged: %s | %.1f°C | %.1f%% | %.1fhPa\n",
      timestamp, temp, humidity, pressure);
  } else {
    Serial.println("❌ Failed to open log file");
  }
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Data Logger</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#10b981,#3b82f6);padding:20px;border-radius:15px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:15px;margin:20px 0}
.card{background:#1a1a1a;padding:20px;border-radius:10px}
.value{font-size:32px;color:#10b981;font-weight:bold}
.stats{background:#1a1a1a;padding:20px;border-radius:10px;margin:20px 0;text-align:left}
button{background:#10b981;color:#fff;border:none;padding:15px 30px;margin:5px;font-size:16px;border-radius:8px;cursor:pointer}
.download{background:#3b82f6}
</style></head><body>
<div class="header"><h1>📊 Advanced Data Logger</h1></div>
<div class="stats">
  <strong>Current File:</strong> <span id="file">--</span><br>
  <strong>Time:</strong> <span id="time">--</span><br>
  <strong>Total Records:</strong> <span id="records">--</span><br>
  <strong>Log Interval:</strong> <span id="interval">60</span> seconds
</div>
<div class="grid">
  <div class="card"><div class="value" id="temp">--</div><div>Temperature °C</div></div>
  <div class="card"><div class="value" id="humidity">--</div><div>Humidity %</div></div>
  <div class="card"><div class="value" id="pressure">--</div><div>Pressure hPa</div></div>
  <div class="card"><div class="value" id="altitude">--</div><div>Altitude m</div></div>
</div>
<button onclick="logNow()">📝 Log Now</button>
<button class="download" onclick="download()">⬇️ Download CSV</button>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('file').textContent=d.file;
    document.getElementById('time').textContent=d.time;
    document.getElementById('records').textContent=d.records;
    document.getElementById('temp').textContent=d.temp.toFixed(1);
    document.getElementById('humidity').textContent=d.humidity.toFixed(1);
    document.getElementById('pressure').textContent=d.pressure.toFixed(1);
    document.getElementById('altitude').textContent=d.altitude.toFixed(1);
  });
}
function logNow(){fetch('/log');}
function download(){window.location='/download';}
setInterval(update,2000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n📊 Advanced Data Logger\n");
  
  Wire.begin();
  
  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("❌ RTC not found!");
    while (1);
  }
  
  if (rtc.lostPower()) {
    Serial.println("⚠️ RTC lost power, setting time...");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  
  Serial.println("✅ RTC ready");
  
  // Initialize BME280
  if (!bme.begin(0x76)) {
    Serial.println("❌ BME280 not found!");
    while (1);
  }
  Serial.println("✅ BME280 ready");
  
  // Initialize SD card
  if (!initSD()) {
    while (1);
  }
  
  createLogFile();
  
  WiFi.begin(ssid, password);  // Only for the web page. It connects in the background, logging does not wait for it
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    DateTime now = rtc.now();
    char timeStr[32];
    sprintf(timeStr, "%04d-%02d-%02d %02d:%02d:%02d",
      now.year(), now.month(), now.day(),
      now.hour(), now.minute(), now.second());
    
    File file = SD.open(currentFilename);
    int records = 0;
    if (file) {
      while (file.available()) {
        if (file.read() == '\n') records++;
      }
      file.close();
      records--; // Subtract header
    }
    
    String json = "{\"file\":\"" + currentFilename + 
                  "\",\"time\":\"" + String(timeStr) + 
                  "\",\"records\":" + String(records) + 
                  ",\"temp\":" + String(bme.readTemperature(), 1) + 
                  ",\"humidity\":" + String(bme.readHumidity(), 1) + 
                  ",\"pressure\":" + String(bme.readPressure() / 100.0F, 1) + 
                  ",\"altitude\":" + String(bme.readAltitude(1013.25), 1) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/log", HTTP_GET, [](AsyncWebServerRequest *r){
    logData();
    r->send(200, "text/plain", "Logged");
  });
  
  server.on("/download", HTTP_GET, [](AsyncWebServerRequest *r){
    r->send(SD, currentFilename, "text/csv");
  });
  
  server.begin();
  Serial.println("✅ Logging started\n");
}

void loop() {
  // Say where the web page is each time Wi-Fi connects
  static bool wasConnected = false;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  wasConnected = connected;
  
  // Create new file at midnight
  static int lastDay = 0;
  DateTime now = rtc.now();
  if (now.day() != lastDay) {
    lastDay = now.day();
    createLogFile();
  }
  
  // Log data at interval
  if (millis() - lastLog >= logInterval) {
    lastLog = millis();
    logData();
  }
  
  delay(100);
}

/*
 * COMPONENTS:
 * - DS3231 RTC (real-time clock)
 * - BME280 (temp/humidity/pressure)
 * - SD card module (SPI)
 * 
 * WIRING:
 * DS3231 (I2C):
 * VCC → 3.3V
 * GND → GND
 * SDA → GPIO21
 * SCL → GPIO22
 * 
 * SD Card (SPI):
 * VCC → 3.3V
 * GND → GND
 * MISO → GPIO19
 * MOSI → GPIO23
 * SCK → GPIO18
 * CS → GPIO5
 * 
 * RTC FEATURES:
 * - Battery backup (CR2032)
 * - Accurate timekeeping
 * - Temperature compensated
 * - Alarm functions
 * 
 * DATA FORMAT (CSV):
 * Timestamp,Temperature,Humidity,Pressure,Altitude
 * 2026-01-30 14:30:00,24.5,65.2,1013.25,125.3
 * 
 * APPLICATIONS:
 * - Weather stations
 * - Scientific experiments
 * - Industrial monitoring
 * - Agriculture data
 * - Building management
 * - Quality control
 * 
 * IMPROVEMENTS:
 * - Multiple sensors
 * - GPS coordinates
 * - Battery voltage
 * - Cloud sync
 * - Data compression
 * - Error detection
 */
