/**
 * Soil Moisture Sensor with Automatic Watering
 * Capacitive soil sensor + pump control
 * Web dashboard with plant profiles
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <atomic>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
  #include <Preferences.h>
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
#define SENSOR_MARGIN 300         // Readings further outside than this mean a broken sensor or wire

// Watering settings
#define DRY_THRESHOLD 30          // % moisture to trigger watering
#define WET_THRESHOLD 70          // % moisture shown as WET on the page. It does not control the pump
#define WATERING_DURATION 5000    // ms per watering cycle
#define MIN_WATERING_INTERVAL 3600000  // 1 hour minimum between waterings

// Auto watering switches itself off after this many waterings that did not make the soil wetter
#define MAX_WATERINGS_WITHOUT_RISE 3
#define MIN_RISE 5                // % moisture that counts as wetter
#define RISE_READINGS 30          // The rise must last for this many readings in a row (1 minute)
#define MAX_WATERINGS_PER_DAY 6   // Automatic waterings in any 24 hours

// ============ GLOBALS ============
AsyncWebServer server(80);

// Current readings
int rawReading = 0;
int moisturePercent = 0;

// Watering state
// The web server runs in its own task. It only sets the atomic values, and loop() does the work.
std::atomic<bool> pumpRunning{false};
std::atomic<bool> autoWateringEnabled{true};
std::atomic<bool> waterRequested{false};
unsigned long pumpStartTime = 0;
unsigned long lastWateringTime = 0;  // 0 is the start of the board, so the one-hour pause also applies after a restart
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
const int NUM_PROFILES = sizeof(profiles) / sizeof(profiles[0]);
std::atomic<int> currentProfile{5};  // Custom

// Why auto watering is not watering, for the page
enum Problem { PROBLEM_NONE, PROBLEM_SENSOR, PROBLEM_NOT_WETTER, PROBLEM_DAILY_LIMIT };
std::atomic<int> problem{PROBLEM_NONE};
const char* problemText() {
  if (problem == PROBLEM_SENSOR) return "Sensor reading is impossible: check the sensor and its wire. Auto watering waits.";
  if (problem == PROBLEM_NOT_WETTER) return "Auto was switched off: watering did not make the soil wetter. Check the water, pump and sensor.";
  if (problem == PROBLEM_DAILY_LIMIT) return "Still dry after the most automatic waterings allowed in a day. Auto watering waits.";
  return "";
}

// ============ SAVED SETTINGS ============
// Auto on/off and the plant profile survive a restart on the ESP32. The ESP8266 has no Preferences library.
#ifdef ESP32
Preferences prefs;
bool savedAuto = true;
int savedProfile = 5;

void loadSettings() {
  prefs.begin("watering", false);
  savedAuto = prefs.getBool("auto", true);
  savedProfile = prefs.getInt("profile", 5);
  if (savedProfile < 0 || savedProfile >= NUM_PROFILES) savedProfile = 5;
  autoWateringEnabled = savedAuto;
  currentProfile = savedProfile;
}

void saveSettings() {
  bool enabled = autoWateringEnabled;
  int profile = currentProfile;
  if (enabled != savedAuto) {
    prefs.putBool("auto", enabled);
    savedAuto = enabled;
  }
  if (profile != savedProfile) {
    prefs.putInt("profile", profile);
    savedProfile = profile;
  }
}
#else
void loadSettings() {}
void saveSettings() {}
#endif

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

void startWatering() {
  if (pumpRunning) return;
  
  Serial.printf("🌱 Watering for %d seconds...\n", WATERING_DURATION / 1000);
  pumpStartTime = millis();
  setPump(true);
}

void stopWatering() {
  if (!pumpRunning) return;
  
  setPump(false);
  lastWateringTime = millis();
  wateringCount++;
  totalWateringTime += millis() - pumpStartTime;
}

// Called on every pass of loop(), so the pump stops on time whatever else is going on
void updatePump() {
  if (pumpRunning && millis() - pumpStartTime >= WATERING_DURATION) stopWatering();
}

// ============ AUTO WATERING ============
bool waitingForRise = false;     // An automatic watering ran and its effect has not been judged yet
float averageMoisture = -1;      // Slow average over about a minute, so one odd reading does not count
float moistureBefore = 0;        // The average when it started
int wetterReadings = 0;          // Readings in a row that were clearly wetter than before
bool gotWetter = false;
int wateringsWithoutRise = 0;
unsigned long wateringTimes[MAX_WATERINGS_PER_DAY];  // Automatic waterings in the last 24 hours, oldest first
int recentWaterings = 0;

void forgetWaterings() {
  waitingForRise = false;
  wateringsWithoutRise = 0;
}

bool sensorOk() {
  int low = min(SENSOR_AIR_VALUE, SENSOR_WATER_VALUE) - SENSOR_MARGIN;
  int high = max(SENSOR_AIR_VALUE, SENSOR_WATER_VALUE) + SENSOR_MARGIN;
  return rawReading >= low && rawReading <= high;
}

void forgetOldWaterings() {
  while (recentWaterings > 0 && millis() - wateringTimes[0] >= 24UL * 3600000UL) {
    recentWaterings--;
    for (int i = 0; i < recentWaterings; i++) wateringTimes[i] = wateringTimes[i + 1];
  }
}

void checkAutoWatering() {
  forgetOldWaterings();
  static bool wasEnabled = true;
  bool enabled = autoWateringEnabled;
  if (enabled && !wasEnabled) {
    forgetWaterings();
    problem = PROBLEM_NONE;
  }
  wasEnabled = enabled;
  
  if (!sensorOk()) {
    problem = PROBLEM_SENSOR;
    return;
  }
  if (problem == PROBLEM_SENSOR) problem = PROBLEM_NONE;
  
  if (averageMoisture < 0) averageMoisture = moisturePercent;
  averageMoisture += (moisturePercent - averageMoisture) / RISE_READINGS;
  if (waitingForRise) {
    wetterReadings = moisturePercent >= moistureBefore + MIN_RISE ? wetterReadings + 1 : 0;
    if (wetterReadings >= RISE_READINGS) gotWetter = true;
  }
  
  PlantProfile& profile = profiles[currentProfile];
  bool dry = moisturePercent < profile.dryThreshold;
  bool limitReached = recentWaterings >= MAX_WATERINGS_PER_DAY;
  if (enabled && dry && limitReached) problem = PROBLEM_DAILY_LIMIT;
  else if (problem == PROBLEM_DAILY_LIMIT) problem = PROBLEM_NONE;
  
  if (!enabled) return;
  if (pumpRunning) return;
  
  // Check minimum interval
  if (millis() - lastWateringTime < MIN_WATERING_INTERVAL) {
    return;
  }
  
  // Did the last automatic watering help? A dry reading may also be a sensor that fell out or an empty tank
  if (waitingForRise) {
    waitingForRise = false;
    wateringsWithoutRise = gotWetter ? 0 : wateringsWithoutRise + 1;
    if (wateringsWithoutRise >= MAX_WATERINGS_WITHOUT_RISE) {
      Serial.println("⚠️ Watering does not make the soil wetter. Auto watering is now off");
      autoWateringEnabled = false;
      wasEnabled = false;
      problem = PROBLEM_NOT_WETTER;
      return;
    }
  }
  
  if (dry && !limitReached) {
    Serial.println("🚨 Soil too dry! Starting watering...");
    wateringTimes[recentWaterings++] = millis();
    waitingForRise = true;
    moistureBefore = averageMoisture;
    wetterReadings = 0;
    gotWetter = false;
    startWatering();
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
      <div id="problem" style="color:#e74c3c"></div>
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
          
          if (d.moisture < d.dry) {
            bar.style.background = '#e74c3c';
            document.getElementById('status').className = 'dry';
            document.getElementById('status').textContent = 'DRY';
          } else if (d.moisture > d.wet) {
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
          
          document.getElementById('problem').textContent = d.problem;
          document.getElementById('profile').value = d.profile;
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
  // Pump off first. The level is set before the pin becomes an output, so the pump does not start for a moment.
  digitalWrite(PUMP_PIN, PUMP_ACTIVE_HIGH ? LOW : HIGH);
  pinMode(PUMP_PIN, OUTPUT);
  
  Serial.begin(115200);
  setPump(false);
  delay(1000);
  
  Serial.println("\n🌱 Soil Moisture & Auto Watering");
  Serial.println("=================================\n");
  
  // Initialize pins
  pinMode(SOIL_SENSOR_PIN, INPUT);
  loadSettings();
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  // The plant needs water without Wi-Fi too, so go on after 30 seconds. loop() keeps trying.
  for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? "" : "\n⚠️ No Wi-Fi yet. Watering works without it");
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["moisture"] = moisturePercent;
    doc["raw"] = rawReading;
    doc["pumpOn"] = pumpRunning.load();
    doc["autoEnabled"] = autoWateringEnabled.load();
    doc["problem"] = problemText();
    doc["wateringCount"] = wateringCount;
    doc["totalTime"] = totalWateringTime;
    doc["lastWatering"] = wateringCount > 0 ? millis() - lastWateringTime : 0;
    int profile = currentProfile;
    doc["profile"] = profile;
    doc["dry"] = profiles[profile].dryThreshold;
    doc["wet"] = profiles[profile].wetThreshold;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/water", HTTP_GET, [](AsyncWebServerRequest *request){
    waterRequested = true;  // loop() runs the pump
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/auto", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("enabled")) {
      autoWateringEnabled = request->getParam("enabled")->value() == "1";
      Serial.printf("🤖 Auto watering: %s\n", autoWateringEnabled ? "ON" : "OFF");
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/profile", HTTP_GET, [](AsyncWebServerRequest *request){
    String index = request->hasParam("index") ? request->getParam("index")->value() : String("");
    if (index.length() != 1 || index.charAt(0) < '0' || index.charAt(0) >= '0' + NUM_PROFILES) {
      request->send(400, "text/plain", "index must be 0 to 5");
      return;
    }
    currentProfile = index.charAt(0) - '0';
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   water    - Water plant now");
  Serial.println("   auto on  - Enable auto watering");
  Serial.println("   auto off - Disable auto watering");
  Serial.println("   status   - Show current status\n");
}

// ============ SERIAL COMMANDS ============
void runCommand(const String& cmd) {
  if (cmd == "water") {
    waterRequested = true;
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
    Serial.printf("   Waterings: %lu\n", wateringCount);
    Serial.printf("   %s\n\n", problemText());
  }
  else {
    Serial.println("❌ Unknown command");
  }
}

// ============ WIFI ============
// Prints the address after each connection and tries again every minute without one
void updateWiFi() {
  static bool wasConnected = false;
  static unsigned long lastTry = 0;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  }
  if (connected) {
    lastTry = millis();
  } else if (millis() - lastTry >= 60000) {
    lastTry = millis();
    WiFi.reconnect();
  }
  wasConnected = connected;
}

// ============ LOOP ============
void loop() {
  static unsigned long lastRead = 0;
  static bool lastAuto = true;
  
  updatePump();
  
  if (waterRequested.exchange(false)) startWatering();
  
  // Switching auto off also ends a watering that is running
  bool nowAuto = autoWateringEnabled;
  if (lastAuto && !nowAuto) stopWatering();
  lastAuto = nowAuto;
  
  saveSettings();
  updateWiFi();
  
  // Read sensor every 2 seconds
  if (millis() - lastRead >= 2000) {
    lastRead = millis();
    
    readMoisture();
    
    Serial.printf("🌱 Moisture: %d%% (raw: %d)\n", moisturePercent, rawReading);
    
    // Check auto watering
    checkAutoWatering();
  }
  
  // Serial commands: collect a whole line, however long the typing takes
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.length() < 32) line += c;  // No command is this long, so a cut-off line is refused
      continue;
    }
    String cmd = line;
    line = "";
    cmd.trim();
    cmd.toLowerCase();
    if (cmd.length() > 0) runCommand(cmd);
  }
}
