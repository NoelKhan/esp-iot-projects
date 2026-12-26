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

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

#define SD_CS 5
#define DHT_PIN 4
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);
AsyncWebServer server(80);

String currentFile = "/datalog.csv";
unsigned long logInterval = 10000;  // 10 seconds
unsigned long lastLog = 0;
int recordCount = 0;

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
  
  // Create file with header if doesn't exist
  if (!SD.exists(currentFile)) {
    File file = SD.open(currentFile, FILE_WRITE);
    if (file) {
      file.println("Timestamp,Temperature,Humidity,Analog");
      file.close();
      Serial.println("📝 Created " + currentFile);
    }
  }
}

void logData() {
  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();
  int analog = analogRead(34);
  
  if (isnan(temp) || isnan(humidity)) {
    Serial.println("❌ Sensor read failed");
    return;
  }
  
  File file = SD.open(currentFile, FILE_APPEND);
  if (file) {
    unsigned long timestamp = millis() / 1000;
    
    file.print(timestamp);
    file.print(",");
    file.print(temp, 2);
    file.print(",");
    file.print(humidity, 2);
    file.print(",");
    file.println(analog);
    
    file.close();
    recordCount++;
    
    Serial.printf("📊 %lu | %.1f°C | %.1f%% | %d | Records: %d\n",
      timestamp, temp, humidity, analog, recordCount);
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
<button class="delete" onclick="clearData()">🗑️ Clear Data</button>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('temp').textContent=d.temp.toFixed(1);
    document.getElementById('humidity').textContent=d.humidity.toFixed(1);
    document.getElementById('records').textContent=d.records;
    document.getElementById('sdSize').textContent=d.sdSize;
    document.getElementById('uptime').textContent=d.uptime;
  });
}
function logNow(){fetch('/log').then(()=>update());}
function download(){window.location='/download';}
function clearData(){
  if(confirm('Clear all logged data?')){
    fetch('/clear').then(()=>{alert('Data cleared!');update();});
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
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    float temp = dht.readTemperature();
    float humidity = dht.readHumidity();
    uint64_t cardSize = SD.cardSize() / (1024 * 1024);
    
    String json = "{\"temp\":" + String(temp, 1) + 
                  ",\"humidity\":" + String(humidity, 1) + 
                  ",\"records\":" + String(recordCount) + 
                  ",\"sdSize\":" + String((unsigned long)cardSize) + 
                  ",\"uptime\":" + String(millis() / 1000) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/log", HTTP_GET, [](AsyncWebServerRequest *r){
    logData();
    r->send(200, "text/plain", "Logged");
  });
  
  server.on("/download", HTTP_GET, [](AsyncWebServerRequest *r){
    r->send(SD, currentFile, "text/csv");
  });
  
  server.on("/clear", HTTP_GET, [](AsyncWebServerRequest *r){
    SD.remove(currentFile);
    recordCount = 0;
    File file = SD.open(currentFile, FILE_WRITE);
    if (file) {
      file.println("Timestamp,Temperature,Humidity,Analog");
      file.close();
    }
    r->send(200, "text/plain", "Cleared");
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
