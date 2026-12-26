/**
 * SPI SD Card Data Logger
 * High-speed SPI logging, timestamps
 * CSV format, sensor data storage
 */

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <DHT.h>
#include <atomic>
#include <time.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Login for the web page. The page refuses everything until you set your own password (8 characters or more)
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";

// Your time zone, for the dates in the log. Sydney: "AEST-10AEDT,M10.1.0,M4.1.0/3"
const char* TIME_ZONE = "UTC0";

#define SD_CS 5
#define DHT_PIN 4
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);
AsyncWebServer server(80);

String currentFile = "/datalog.csv";
unsigned long logInterval = 10000;  // 10 seconds
unsigned long lastLog = 0;
int recordCount = 0;
float lastTemp = NAN, lastHumidity = NAN;  // NAN: no reading

// The web page asks, loop() does it, so that only one of them uses the sensor and the card
std::atomic<bool> logRequested(false);
std::atomic<bool> clearRequested(false);

// ============ LOGIN ============
// Returns 0 if the request may go on, otherwise the HTTP code to refuse it with.
// A request that changes something also needs the X-Web-UI header. Another website cannot add it, so it cannot use a
// login that the browser remembers.
int whyRefused(AsyncWebServerRequest *request) {
  if (strcmp(WEB_PASSWORD, "changeme") == 0 || strlen(WEB_PASSWORD) < 8) return 403;
  if (!request->authenticate(WEB_USER, WEB_PASSWORD)) return 401;
  if (request->method() != HTTP_GET && !request->hasHeader("X-Web-UI")) return 403;
  return 0;
}

// Runs before every page.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}

// Creates the file with its header if it does not exist
void createLogFile() {
  if (SD.exists(currentFile)) return;
  File file = SD.open(currentFile, FILE_WRITE);
  if (file) {
    file.println("Timestamp,Temperature,Humidity,Analog");
    file.close();
    Serial.println("📝 Created " + currentFile);
  }
}

// Starts a new log file. The old one stays on the card as datalog_1.csv, datalog_2.csv and so on
void startNewFile() {
  int number = 1;
  while (number < 1000 && SD.exists("/datalog_" + String(number) + ".csv")) number++;
  String oldLog = "/datalog_" + String(number) + ".csv";
  if (number == 1000 || !SD.rename(currentFile, oldLog)) {
    Serial.println("❌ Could not put the old log away, so it stays in use");
    return;
  }
  Serial.println("📦 The old log is now " + oldLog);
  recordCount = 0;
  createLogFile();
}

void initSDCard() {
  if (!SD.begin(SD_CS)) {
    Serial.println("❌ SD Card initialization failed!");
    while (1);
  }
  
  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("✅ SD Card: %llu MB\n", cardSize);
  Serial.printf("   Type: ");
  
  uint8_t cardType = SD.cardType();
  if (cardType == CARD_MMC) Serial.println("MMC");
  else if (cardType == CARD_SD) Serial.println("SD");
  else if (cardType == CARD_SDHC) Serial.println("SDHC");
  else Serial.println("UNKNOWN");
  
  createLogFile();
}

// Date and time once the clock has been set over Wi-Fi. Before that, the seconds since the start
String timestamp() {
  time_t now = time(nullptr);
  if (now < 1600000000) return "start+" + String(millis() / 1000) + "s";
  struct tm parts;
  localtime_r(&now, &parts);
  char text[20];
  strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &parts);
  return String(text);
}

void readSensor() {
  lastTemp = dht.readTemperature();
  lastHumidity = dht.readHumidity();
}

void logData() {
  float temp = lastTemp;
  float humidity = lastHumidity;
  int analog = analogRead(34);
  
  if (isnan(temp) || isnan(humidity)) {
    Serial.println("❌ Sensor read failed");
    return;
  }
  
  File file = SD.open(currentFile, FILE_APPEND);
  if (file) {
    String when = timestamp();
    
    file.print(when);
    file.print(",");
    file.print(temp, 2);
    file.print(",");
    file.print(humidity, 2);
    file.print(",");
    file.println(analog);
    
    file.close();
    recordCount++;
    
    Serial.printf("📊 %s | %.1f°C | %.1f%% | %d | Records: %d\n",
      when.c_str(), temp, humidity, analog, recordCount);
  } else {
    Serial.println("❌ Failed to open file");
  }
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SD Logger</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#3b82f6,#8b5cf6);padding:20px;border-radius:15px}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:15px;margin:20px 0}
.card{background:#1a1a1a;padding:20px;border-radius:10px}
.value{font-size:32px;color:#3b82f6;font-weight:bold}
.info{background:#1a1a1a;padding:15px;border-radius:10px;margin:20px 0;text-align:left}
button{background:#10b981;color:#fff;border:none;padding:15px 30px;margin:5px;font-size:16px;border-radius:8px;cursor:pointer}
.delete{background:#ef4444}
.download{background:#3b82f6}
</style></head><body>
<div class="header"><h1>💾 SD Card Logger</h1></div>
<div class="stats">
  <div class="card"><div class="value" id="temp">--</div><div>Temperature °C</div></div>
  <div class="card"><div class="value" id="humidity">--</div><div>Humidity %</div></div>
  <div class="card"><div class="value" id="records">0</div><div>Total Records</div></div>
</div>
<div class="info">
  <strong>SD Card:</strong> <span id="sdSize">--</span> MB<br>
  <strong>File:</strong> <span id="filename">datalog.csv</span><br>
  <strong>Interval:</strong> <span id="interval">10</span> seconds<br>
  <strong>Uptime:</strong> <span id="uptime">0</span> seconds
</div>
<button onclick="logNow()">📝 Log Now</button>
<button class="download" onclick="download()">⬇️ Download CSV</button>
<button class="delete" onclick="clearData()">🗂️ Start New File</button>
<script>
const CHANGE={method:'POST',headers:{'X-Web-UI':'1'}};  // For requests that change something
const show=(value,digits)=>value===null?'--':value.toFixed(digits);  // null: no reading
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('temp').textContent=show(d.temp,1);
    document.getElementById('humidity').textContent=show(d.humidity,1);
    document.getElementById('records').textContent=d.records;
    document.getElementById('sdSize').textContent=d.sdSize;
    document.getElementById('uptime').textContent=d.uptime;
  });
}
function logNow(){fetch('/log',CHANGE).then(()=>update());}
function download(){window.location='/download';}
function clearData(){
  if(confirm('Start a new log file? The old one stays on the card.')){
    fetch('/clear',CHANGE).then(()=>update());
  }
}
setInterval(update,2000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n💾 SPI SD Card Logger\n");
  
  dht.begin();
  initSDCard();
  
  WiFi.begin(ssid, password);  // Only for the web page. It connects in the background, logging does not wait for it
  
  #ifdef ESP32
    configTzTime(TIME_ZONE, "pool.ntp.org");
  #else
    configTime(TIME_ZONE, "pool.ntp.org");
  #endif
  
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    float temp = lastTemp;
    float humidity = lastHumidity;
    uint64_t cardSize = SD.cardSize() / (1024 * 1024);
    
    String json = "{\"temp\":" + (isnan(temp) ? String("null") : String(temp, 1)) + 
                  ",\"humidity\":" + (isnan(humidity) ? String("null") : String(humidity, 1)) + 
                  ",\"records\":" + String(recordCount) + 
                  ",\"sdSize\":" + String((unsigned long)cardSize) + 
                  ",\"uptime\":" + String(millis() / 1000) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/log", HTTP_POST, [](AsyncWebServerRequest *r){
    logRequested = true;
    r->send(202, "text/plain", "Logging");
  });
  
  server.on("/download", HTTP_GET, [](AsyncWebServerRequest *r){
    r->send(SD, currentFile, "text/csv");
  });
  
  server.on("/clear", HTTP_POST, [](AsyncWebServerRequest *r){
    clearRequested = true;
    r->send(202, "text/plain", "Starting a new file");
  });
  
  server.begin();
  Serial.println("✅ Logging active\n");
}

void loop() {
  // Say where the web page is each time Wi-Fi connects
  static bool wasConnected = false;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  wasConnected = connected;
  
  if (clearRequested) {
    clearRequested = false;
    startNewFile();
  }
  
  static unsigned long lastRead = 0;
  if (millis() - lastRead >= 2000) {
    lastRead = millis();
    readSensor();
  }
  
  if (logRequested) {
    logRequested = false;
    logData();
  }
  if (millis() - lastLog >= logInterval) {
    lastLog = millis();
    logData();
  }
  
  delay(100);
}

/*
 * SD CARD MODULE (SPI):
 * - MicroSD or full-size SD
 * - 3.3V logic level
 * - SPI interface
 * - Up to 32GB (FAT32)
 * 
 * WIRING:
 * VCC  → 3.3V (NOT 5V!)
 * GND  → GND
 * MISO → GPIO19
 * MOSI → GPIO23
 * SCK  → GPIO18
 * CS   → GPIO5
 * 
 * CARD TYPES:
 * - SD: Up to 2GB
 * - SDHC: 2GB to 32GB
 * - SDXC: 32GB+ (may need exFAT)
 * 
 * FILE SYSTEM:
 * - FAT16: < 2GB
 * - FAT32: 2GB to 32GB (most compatible)
 * - exFAT: > 32GB (limited support)
 * 
 * PERFORMANCE:
 * - Read: Up to 25 MB/s
 * - Write: Up to 15 MB/s
 * - SPI mode slower than SDIO
 * - Class 10 cards recommended
 * 
 * DATA FORMAT:
 * - CSV: Easy to parse
 * - JSON: Structured data
 * - Binary: Compact storage
 * - Plain text: Human readable
 * 
 * BEST PRACTICES:
 * - Always close files after write
 * - Check if file opened successfully
 * - Flush() for critical data
 * - Use unique filenames
 * - Monitor free space
 * - Periodic backups
 * 
 * APPLICATIONS:
 * - Sensor data logging
 * - Audio recording
 * - Image storage
 * - GPS tracks
 * - Scientific experiments
 * - Black box recorders
 * - Environmental monitoring
 */
