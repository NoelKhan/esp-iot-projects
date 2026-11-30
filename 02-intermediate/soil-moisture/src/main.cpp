/**
 * Soil Moisture Sensor with Automatic Watering
 * Capacitive soil sensor + pump control
 * Web dashboard with plant profiles
 */

#include <Arduino.h>
#include <ArduinoJson.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Sensor pin (capacitive sensor preferred over resistive)
#define SOIL_SENSOR_PIN 34    // ADC pin

// Pump/valve control
#define PUMP_PIN 25
#define PUMP_ACTIVE_HIGH true

// Calibration (measure with sensor in air and water)
#define SENSOR_AIR_VALUE 3500     // Value when dry
#define SENSOR_WATER_VALUE 1500   // Value when in water

// Watering settings
#define DRY_THRESHOLD 30          // % moisture to trigger watering
#define WET_THRESHOLD 70          // % moisture to stop watering
#define WATERING_DURATION 5000    // ms per watering cycle
#define MIN_WATERING_INTERVAL 3600000  // 1 hour minimum between waterings

// ============ GLOBALS ============
AsyncWebServer server(80);

// Current readings
int rawReading = 0;
int moisturePercent = 0;

// Watering state
bool pumpRunning = false;
bool autoWateringEnabled = true;
unsigned long lastWateringTime = 0;
unsigned long wateringCount = 0;
unsigned long totalWateringTime = 0;

// Plant profiles
struct PlantProfile {
  const char* name;
  int dryThreshold;
  int wetThreshold;
} profiles[] = {
  {"Succulent", 20, 40},
  {"Cactus", 15, 30},
  {"Tropical", 50, 80},
  {"Herbs", 40, 60},
  {"Vegetables", 45, 70},
  {"Custom", DRY_THRESHOLD, WET_THRESHOLD}
};
int currentProfile = 5;  // Custom

// ============ SENSOR READING ============
int readMoisture() {
  // Take multiple readings for stability
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(SOIL_SENSOR_PIN);
    delay(10);
  }
  rawReading = sum / 10;
  
  // Convert to percentage
  moisturePercent = map(rawReading, SENSOR_AIR_VALUE, SENSOR_WATER_VALUE, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);
  
  return moisturePercent;
}

// ============ PUMP CONTROL ============
void setPump(bool state) {
  pumpRunning = state;
  
  if (PUMP_ACTIVE_HIGH) {
    digitalWrite(PUMP_PIN, state ? HIGH : LOW);
  } else {
    digitalWrite(PUMP_PIN, state ? LOW : HIGH);
  }
  
  Serial.printf("💧 Pump: %s\n", state ? "ON" : "OFF");
}

void waterPlant(unsigned long duration) {
  if (pumpRunning) return;
  
  Serial.printf("🌱 Watering for %lu seconds...\n", duration / 1000);
  
  setPump(true);
  delay(duration);
  setPump(false);
  
  lastWateringTime = millis();
  wateringCount++;
  totalWateringTime += duration;
}

// ============ AUTO WATERING ============
void checkAutoWatering() {
  if (!autoWateringEnabled) return;
  if (pumpRunning) return;
  
  // Check minimum interval
  if (millis() - lastWateringTime < MIN_WATERING_INTERVAL && lastWateringTime > 0) {
    return;
  }
  
  PlantProfile& profile = profiles[currentProfile];
  
  if (moisturePercent < profile.dryThreshold) {
    Serial.println("🚨 Soil too dry! Starting watering...");
    waterPlant(WATERING_DURATION);
  }
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Plant Watering System</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #27ae60 0%, #2ecc71 100%); padding: 20px; text-align: center; }
    .container { max-width: 500px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .moisture-display { text-align: center; }
    .moisture-value { font-size: 4em; font-weight: bold; }
    .moisture-bar { height: 30px; background: #0f0f1a; border-radius: 15px; overflow: hidden; margin: 15px 0; }
    .moisture-fill { height: 100%; transition: width 0.5s, background 0.5s; }
    .status { display: flex; justify-content: center; gap: 10px; margin: 15px 0; }
    .status span { padding: 5px 15px; border-radius: 20px; font-size: 0.9em; }
    .dry { background: #e74c3c; }
    .ok { background: #27ae60; }
    .wet { background: #3498db; }
    .controls { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
    button { padding: 15px; border: none; border-radius: 10px; font-size: 1em; cursor: pointer; }
    .water-btn { background: #3498db; color: white; }
    .auto-btn { background: #27ae60; color: white; }
    .auto-btn.off { background: #7f8c8d; }
    select { width: 100%; padding: 12px; border-radius: 8px; background: #0f0f1a; color: white; border: 1px solid #333; margin-top: 10px; }
    .stats { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.5em; font-weight: bold; color: #3498db; }
    .stat-label { color: #666; font-size: 0.8em; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🌱 Plant Watering System</h1>
  </div>
  <div class="container">
    <div class="card moisture-display">
      <div class="moisture-value"><span id="moisture">--</span>%</div>
      <div>Soil Moisture</div>
      <div class="moisture-bar">
        <div class="moisture-fill" id="bar" style="width: 0%"></div>
      </div>
      <div class="status">
        <span id="status" class="ok">OK</span>
        <span id="pump" style="background:#333">Pump OFF</span>
      </div>
    </div>
    
    <div class="card">
      <h3>🎮 Controls</h3>
      <div class="controls" style="margin-top:15px">
        <button class="water-btn" onclick="water()">💧 Water Now</button>
        <button class="auto-btn" id="autoBtn" onclick="toggleAuto()">🤖 Auto: ON</button>
      </div>
      <select id="profile" onchange="setProfile(this.value)">
        <option value="0">🌵 Succulent (20-40%)</option>
        <option value="1">🌸 Cactus (15-30%)</option>
        <option value="2">🌴 Tropical (50-80%)</option>
        <option value="3">🌿 Herbs (40-60%)</option>
        <option value="4">🥬 Vegetables (45-70%)</option>
        <option value="5" selected>⚙️ Custom</option>
      </select>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📊 Statistics</h3>
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value"><span id="count">0</span></div>
          <div class="stat-label">Waterings</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="total">0</span>s</div>
          <div class="stat-label">Total Time</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="raw">0</span></div>
          <div class="stat-label">Raw ADC</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="lastWater">--</span></div>
          <div class="stat-label">Last Watered</div>
        </div>
      </div>
    </div>
  </div>
  
  <script>
    let autoEnabled = true;
    
    function water() { fetch('/api/water'); }
    
    function toggleAuto() {
      autoEnabled = !autoEnabled;
      fetch('/api/auto?enabled=' + (autoEnabled ? '1' : '0'));
      updateAutoBtn();
    }
    
    function updateAutoBtn() {
      const btn = document.getElementById('autoBtn');
      btn.textContent = '🤖 Auto: ' + (autoEnabled ? 'ON' : 'OFF');
      btn.className = 'auto-btn' + (autoEnabled ? '' : ' off');
    }
    
    function setProfile(index) {
      fetch('/api/profile?index=' + index);
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('moisture').textContent = d.moisture;
          document.getElementById('raw').textContent = d.raw;
          document.getElementById('count').textContent = d.wateringCount;
          document.getElementById('total').textContent = Math.round(d.totalTime / 1000);
          
          const bar = document.getElementById('bar');
          bar.style.width = d.moisture + '%';
          
          if (d.moisture < 30) {
            bar.style.background = '#e74c3c';
            document.getElementById('status').className = 'dry';
            document.getElementById('status').textContent = 'DRY';
          } else if (d.moisture > 70) {
            bar.style.background = '#3498db';
            document.getElementById('status').className = 'wet';
            document.getElementById('status').textContent = 'WET';
          } else {
            bar.style.background = '#27ae60';
            document.getElementById('status').className = 'ok';
            document.getElementById('status').textContent = 'OK';
          }
          
          document.getElementById('pump').style.background = d.pumpOn ? '#3498db' : '#333';
          document.getElementById('pump').textContent = 'Pump ' + (d.pumpOn ? 'ON' : 'OFF');
          
          autoEnabled = d.autoEnabled;
          updateAutoBtn();
          
          if (d.lastWatering > 0) {
            const mins = Math.round(d.lastWatering / 60000);
            document.getElementById('lastWater').textContent = mins + 'm ago';
          }
        });
    }
    
    setInterval(update, 2000);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🌱 Soil Moisture & Auto Watering");
  Serial.println("=================================\n");
  
  // Initialize pins
  pinMode(SOIL_SENSOR_PIN, INPUT);
  pinMode(PUMP_PIN, OUTPUT);
  setPump(false);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["moisture"] = moisturePercent;
    doc["raw"] = rawReading;
    doc["pumpOn"] = pumpRunning;
    doc["autoEnabled"] = autoWateringEnabled;
    doc["wateringCount"] = wateringCount;
    doc["totalTime"] = totalWateringTime;
    doc["lastWatering"] = lastWateringTime > 0 ? millis() - lastWateringTime : 0;
    doc["profile"] = currentProfile;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/water", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "OK");
    waterPlant(WATERING_DURATION);
  });
  
  server.on("/api/auto", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("enabled")) {
      autoWateringEnabled = request->getParam("enabled")->value() == "1";
      Serial.printf("🤖 Auto watering: %s\n", autoWateringEnabled ? "ON" : "OFF");
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/profile", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("index")) {
      currentProfile = request->getParam("index")->value().toInt();
      Serial.printf("🌱 Profile: %s\n", profiles[currentProfile].name);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   water    - Water plant now");
  Serial.println("   auto on  - Enable auto watering");
  Serial.println("   auto off - Disable auto watering");
  Serial.println("   status   - Show current status\n");
}

// ============ LOOP ============
void loop() {
  static unsigned long lastRead = 0;
  
  // Read sensor every 2 seconds
  if (millis() - lastRead >= 2000) {
    lastRead = millis();
    
    readMoisture();
    
    Serial.printf("🌱 Moisture: %d%% (raw: %d)\n", moisturePercent, rawReading);
    
    // Check auto watering
    checkAutoWatering();
  }
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "water") {
      waterPlant(WATERING_DURATION);
    }
    else if (cmd == "auto on") {
      autoWateringEnabled = true;
      Serial.println("🤖 Auto watering: ON");
    }
    else if (cmd == "auto off") {
      autoWateringEnabled = false;
      Serial.println("🤖 Auto watering: OFF");
    }
    else if (cmd == "status") {
      Serial.printf("\n📊 Status:\n");
      Serial.printf("   Moisture: %d%%\n", moisturePercent);
      Serial.printf("   Profile: %s\n", profiles[currentProfile].name);
      Serial.printf("   Auto: %s\n", autoWateringEnabled ? "ON" : "OFF");
      Serial.printf("   Waterings: %lu\n\n", wateringCount);
    }
  }
}
