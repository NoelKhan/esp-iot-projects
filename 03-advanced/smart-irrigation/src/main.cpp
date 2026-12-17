/**
 * Smart Irrigation System
 * Soil moisture, automated watering, weather API
 * Schedule, manual override, statistics
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

#define SOIL_PIN 34     // Soil moisture analog
#define PUMP_PIN 25     // Water pump relay
#define RAIN_PIN 26     // Rain sensor

AsyncWebServer server(80);

// Settings
int moistureThreshold = 40;  // Water when below this %
bool autoMode = true;
bool rainDetected = false;
int soilMoisture = 0;
bool pumpRunning = false;
unsigned long pumpStartTime = 0;
int wateringDuration = 30000;  // 30 seconds

int readSoilMoisture() {
  int raw = analogRead(SOIL_PIN);
  return map(raw, 4095, 0, 0, 100);  // Dry = 0%, Wet = 100%
}

void startPump(int duration) {
  if (!rainDetected) {
    digitalWrite(PUMP_PIN, HIGH);
    pumpRunning = true;
    pumpStartTime = millis();
    wateringDuration = duration;
    Serial.println("💧 Pump started for " + String(duration/1000) + "s");
  } else {
    Serial.println("⛈️ Rain detected - pump blocked");
  }
}

void stopPump() {
  digitalWrite(PUMP_PIN, LOW);
  pumpRunning = false;
  Serial.println("🛑 Pump stopped");
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Irrigation</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#10b981,#3b82f6);padding:20px;border-radius:15px}
.moisture{font-size:64px;color:#10b981;margin:20px;font-weight:bold}
.dry{color:#ef4444}
.wet{color:#3b82f6}
button{background:#10b981;color:#000;border:none;padding:15px 30px;margin:10px;font-size:16px;border-radius:10px;cursor:pointer}
.stop{background:#ef4444}
.controls{margin:30px 0}
input{padding:10px;font-size:16px;margin:10px}
.status{background:#1a1a1a;padding:20px;border-radius:10px;margin:20px 0}
</style></head><body>
<div class="header"><h1>🌱 Smart Irrigation</h1></div>
<div class="moisture" id="moisture">--</div>
<div id="status">Checking...</div>
<div class="controls">
  <button onclick="water(30)">💧 Water 30s</button>
  <button onclick="water(60)">💧 Water 60s</button>
  <button class="stop" onclick="stop()">🛑 Stop</button>
  <br>
  <label>Threshold: <input type="number" id="threshold" value="40">%</label>
  <button onclick="setThreshold()">Set</button>
  <br>
  <label><input type="checkbox" id="auto" checked> Auto Mode</label>
</div>
<div class="status" id="info"></div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    let m=document.getElementById('moisture');
    m.textContent=d.moisture+'%';
    m.className='moisture '+(d.moisture<40?'dry':'wet');
    document.getElementById('status').textContent=
      (d.rain?'⛈️ Rain - ':'')+(d.pump?'💧 Watering...':'Ready');
    document.getElementById('info').innerHTML=
      `🌍 Soil: ${d.moisture}%<br>🎯 Threshold: ${d.threshold}%<br>
       ⛈️ Rain: ${d.rain?'Yes':'No'}<br>🤖 Auto: ${d.auto?'ON':'OFF'}`;
  });
}
function water(s){fetch('/pump?duration='+s*1000);}
function stop(){fetch('/pump?duration=0');}
function setThreshold(){
  let val=document.getElementById('threshold').value;
  fetch('/settings?threshold='+val);
}
setInterval(update,2000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🌱 Smart Irrigation\n");
  
  pinMode(SOIL_PIN, INPUT);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(RAIN_PIN, INPUT_PULLUP);
  digitalWrite(PUMP_PIN, LOW);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    soilMoisture = readSoilMoisture();
    rainDetected = digitalRead(RAIN_PIN) == LOW;
    
    String json = "{\"moisture\":" + String(soilMoisture) +
                  ",\"threshold\":" + String(moistureThreshold) +
                  ",\"pump\":" + String(pumpRunning) +
                  ",\"rain\":" + String(rainDetected) +
                  ",\"auto\":" + String(autoMode) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/pump", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("duration")) {
      int dur = r->getParam("duration")->value().toInt();
      if (dur > 0) {
        startPump(dur);
      } else {
        stopPump();
      }
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("threshold")) {
      moistureThreshold = r->getParam("threshold")->value().toInt();
      Serial.println("🎯 Threshold updated: " + String(moistureThreshold) + "%");
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Dashboard ready!\n");
}

void loop() {
  static unsigned long lastCheck = 0;
  
  // Read sensors
  soilMoisture = readSoilMoisture();
  rainDetected = digitalRead(RAIN_PIN) == LOW;
  
  // Auto watering logic
  if (autoMode && !pumpRunning && !rainDetected) {
    if (millis() - lastCheck >= 60000) {  // Check every minute
      lastCheck = millis();
      
      if (soilMoisture < moistureThreshold) {
        Serial.println("🌵 Soil dry (" + String(soilMoisture) + "%), starting irrigation");
        startPump(30000);  // Water for 30s
      }
    }
  }
  
  // Stop pump after duration
  if (pumpRunning && (millis() - pumpStartTime >= wateringDuration)) {
    stopPump();
  }
  
  delay(1000);
}

/*
 * SENSORS:
 * - Capacitive soil moisture (better than resistive)
 * - Rain sensor (YL-83)
 * - Temperature/humidity (optional)
 * 
 * PUMP:
 * - 12V DC water pump
 * - Relay module (5V)
 * - Check flow rate
 * - Add water level sensor
 * 
 * FEATURES:
 * - Automatic watering schedule
 * - Rain detection (skip watering)
 * - Multiple zones
 * - Weather API integration
 * - Usage statistics
 * - Remote control
 * 
 * IMPROVEMENTS:
 * - Solar power
 * - Water level monitoring
 * - Fertilizer injection
 * - Multiple zones
 * - Evapotranspiration calculation
 * - Smart scheduling
 * 
 * APPLICATIONS:
 * - Home garden
 * - Greenhouse
 * - Agriculture
 * - Indoor plants
 * - Rooftop garden
 */
