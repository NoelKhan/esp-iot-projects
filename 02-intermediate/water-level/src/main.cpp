/**
 * Water Level Sensor
 * Multiple sensor support (ultrasonic, float, capacitive)
 * Tank monitoring with alerts
 */

#include <Arduino.h>
#include <atomic>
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

// Sensor type (uncomment one)
#define USE_ULTRASONIC
// #define USE_FLOAT_SWITCH
// #define USE_CAPACITIVE

// Ultrasonic sensor pins
#ifdef USE_ULTRASONIC
  #define TRIG_PIN 5
  #define ECHO_PIN 18
#endif

// Float switch pins (multiple levels)
#ifdef USE_FLOAT_SWITCH
  #define FLOAT_LOW_PIN 14
  #define FLOAT_MID_PIN 27
  #define FLOAT_HIGH_PIN 26
#endif

// Capacitive sensor
#ifdef USE_CAPACITIVE
  #define CAPACITIVE_PIN 34
  #define CAP_EMPTY 1000
  #define CAP_FULL 3500
#endif

// Tank dimensions (cm)
#define TANK_HEIGHT 100       // Empty to full distance
#define SENSOR_OFFSET 5       // Sensor above max water level

// Alerts
#define LOW_LEVEL_PERCENT 20
#define HIGH_LEVEL_PERCENT 90
#define BUZZER_PIN 25
#define PUMP_PIN 4            // Optional pump control
#define MAX_MISSED_READINGS 6 // Pump stops after this many in a row (2 per second)
#define MIN_GOOD_READINGS 3   // Needed in a row before the level is trusted

// ============ GLOBALS ============
AsyncWebServer server(80);

float waterLevel = 0;         // cm
float waterPercent = 0;       // %
float waterVolume = 0;        // liters (if tank size known)

bool lowAlert = false;
bool highAlert = false;
bool pumpRunning = false;
bool levelKnown = false;      // false at power-on and after the sensor was lost
int missedReadings = 0;
int goodReadings = 0;

// Web requests run on another task, so they only leave a request here and loop() carries it out.
// Otherwise a start and a stop could overlap and leave the relay on.
std::atomic<bool> pumpOnRequested{false};
std::atomic<bool> pumpOffRequested{false};

// History for graphing
#define HISTORY_SIZE 60
float levelHistory[HISTORY_SIZE] = {0};
int historyIndex = 0;

// Prototypes (Arduino generates these for .ino sketches)
float readWaterLevel();
void updateMeasurements();
void checkAlerts();
bool highLevelReached();
const char* pumpBlockReason();
bool setPump(bool state);
void addToHistory(float level);

// ============ SENSOR READING ============
#ifdef USE_ULTRASONIC
float readUltrasonic() {
  // Send trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  // Measure echo
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  
  if (duration == 0) return -1;  // Timeout
  
  // Calculate distance
  float distance = duration * 0.0343 / 2;
  
  // Clearly further away than the tank bottom: the sensor is not looking at this tank.
  // The margin allows for cold air, where sound is slower and distances read up to 4 % long.
  if (distance > (TANK_HEIGHT + SENSOR_OFFSET) * 1.05 + 2) return -1;
  
  // Convert to water level (sensor measures from top)
  float level = TANK_HEIGHT + SENSOR_OFFSET - distance;
  
  return constrain(level, 0, TANK_HEIGHT);
}
#endif

#ifdef USE_FLOAT_SWITCH
float readFloatSwitches() {
  bool low = digitalRead(FLOAT_LOW_PIN) == LOW;
  bool mid = digitalRead(FLOAT_MID_PIN) == LOW;
  bool high = digitalRead(FLOAT_HIGH_PIN) == LOW;
  
  if (high) return TANK_HEIGHT * 0.9;
  if (mid) return TANK_HEIGHT * 0.5;
  if (low) return TANK_HEIGHT * 0.2;
  return 0;
}
#endif

#ifdef USE_CAPACITIVE
float readCapacitive() {
  int raw = analogRead(CAPACITIVE_PIN);
  float level = map(raw, CAP_EMPTY, CAP_FULL, 0, TANK_HEIGHT);
  return constrain(level, 0, TANK_HEIGHT);
}
#endif

float readWaterLevel() {
  #ifdef USE_ULTRASONIC
    return readUltrasonic();
  #elif defined(USE_FLOAT_SWITCH)
    return readFloatSwitches();
  #elif defined(USE_CAPACITIVE)
    return readCapacitive();
  #else
    return 0;
  #endif
}

// ============ CALCULATIONS ============
void updateMeasurements() {
  float level = readWaterLevel();
  
  if (level >= 0) {
    missedReadings = 0;
    if (levelKnown) {
      // Smooth the reading
      waterLevel = (waterLevel * 0.8) + (level * 0.2);
    } else {
      // Start from the highest of the first few readings, so one stray value cannot hide a full tank
      waterLevel = goodReadings == 0 ? level : max(waterLevel, level);
      goodReadings++;
      levelKnown = goodReadings >= MIN_GOOD_READINGS;
    }
    
    // Calculate percentage
    waterPercent = (waterLevel / TANK_HEIGHT) * 100;
    
    // Estimate volume (assuming rectangular tank 50x50cm)
    // Adjust for your tank shape
    waterVolume = (waterLevel * 50 * 50) / 1000;  // liters
  } else {
    goodReadings = 0;
    if (levelKnown && ++missedReadings >= MAX_MISSED_READINGS) {
      levelKnown = false;
      Serial.println("⚠️ Level sensor not answering!");
    }
  }
}

// ============ ALERTS ============
// The high float is a direct "tank is full" signal, so it skips the smoothing.
bool highLevelReached() {
  #ifdef USE_FLOAT_SWITCH
    if (digitalRead(FLOAT_HIGH_PIN) == LOW) return true;
  #endif
  return waterPercent > HIGH_LEVEL_PERCENT;
}

void checkAlerts() {
  // Low level alert
  if (waterPercent < LOW_LEVEL_PERCENT && !lowAlert) {
    lowAlert = true;
    Serial.println("⚠️ LOW WATER LEVEL!");
    tone(BUZZER_PIN, 1000, 500);
  } else if (waterPercent >= LOW_LEVEL_PERCENT + 5) {
    lowAlert = false;
  }
  
  // High level alert
  if (highLevelReached()) {
    if (!highAlert) {
      highAlert = true;
      Serial.println("⚠️ HIGH WATER LEVEL!");
      tone(BUZZER_PIN, 2000, 500);
    }
  } else if (waterPercent <= HIGH_LEVEL_PERCENT - 5) {
    highAlert = false;
  }
  
  // Checked on every reading, not only when an alert starts
  const char* reason = pumpBlockReason();
  if (reason) {
    if (pumpRunning) {
      Serial.printf("⚠️ Pump stopped: %s\n", reason);
      setPump(false);
    }
    digitalWrite(PUMP_PIN, LOW);
  }
}

// ============ PUMP CONTROL ============
// Why the pump must not run right now, or nullptr if it may.
const char* pumpBlockReason() {
  if (!levelKnown) return "no steady reading from the level sensor";
  if (highAlert || highLevelReached()) return "high water level";
  return nullptr;
}

// Returns false if the pump was not started. Stopping it always works.
bool setPump(bool state) {
  const char* reason = pumpBlockReason();
  if (state && reason) {
    Serial.printf("⚠️ Pump not started: %s\n", reason);
    return false;
  }
  
  pumpRunning = state;
  digitalWrite(PUMP_PIN, state ? HIGH : LOW);
  Serial.printf("💧 Pump: %s\n", state ? "ON" : "OFF");
  return true;
}

// ============ HISTORY ============
void addToHistory(float level) {
  levelHistory[historyIndex] = level;
  historyIndex = (historyIndex + 1) % HISTORY_SIZE;
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Water Level Monitor</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #3498db 0%, #2980b9 100%); padding: 20px; text-align: center; }
    .container { max-width: 500px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .tank-container { display: flex; justify-content: center; align-items: flex-end; height: 250px; }
    .tank { width: 120px; height: 200px; border: 4px solid #3498db; border-radius: 0 0 15px 15px; position: relative; overflow: hidden; }
    .water { position: absolute; bottom: 0; width: 100%; background: linear-gradient(180deg, #3498db 0%, #2980b9 100%); transition: height 0.5s; }
    .water-waves { position: absolute; top: -10px; left: -10px; right: -10px; height: 20px; background: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1200 120' preserveAspectRatio='none'%3E%3Cpath d='M0,0V46.29c47.79,22.2,103.59,32.17,158,28,70.36-5.37,136.33-33.31,206.8-37.5C438.64,32.43,512.34,53.67,583,72.05c69.27,18,138.3,24.88,209.4,13.08,36.15-6,69.85-17.84,104.45-29.34C989.49,25,1113-14.29,1200,52.47V0Z' fill='%232980b9' opacity='.5'/%3E%3Cpath d='M0,0V15.81C13,36.92,27.64,56.86,47.69,72.05,99.41,111.27,165,111,224.58,91.58c31.15-10.15,60.09-26.07,89.67-39.8,40.92-19,84.73-46,130.83-49.67,36.26-2.85,70.9,9.42,98.6,31.56,31.77,25.39,62.32,62,103.63,73,40.44,10.79,81.35-6.69,119.13-24.28s75.16-39,116.92-43.05c59.73-5.85,113.28,22.88,168.9,38.84,30.2,8.66,59,6.17,87.09-7.5,22.43-10.89,48-26.93,60.65-49.24V0Z' fill='%233498db' opacity='.5'/%3E%3C/svg%3E") repeat-x; animation: wave 3s linear infinite; }
    @keyframes wave { 0% { transform: translateX(0); } 100% { transform: translateX(-50%); } }
    .level-text { position: absolute; width: 100%; text-align: center; top: 50%; transform: translateY(-50%); font-size: 2em; font-weight: bold; text-shadow: 2px 2px 4px rgba(0,0,0,0.5); }
    .stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; margin-top: 20px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.5em; font-weight: bold; color: #3498db; }
    .stat-label { color: #666; font-size: 0.8em; }
    .alert { padding: 15px; border-radius: 10px; margin-bottom: 15px; display: none; }
    .alert.low { background: #e74c3c; display: block; }
    .alert.high { background: #f39c12; display: block; }
    button { width: 100%; padding: 15px; border: none; border-radius: 10px; font-size: 1em; cursor: pointer; background: #3498db; color: white; }
    button.off { background: #7f8c8d; }
    canvas { width: 100%; height: 100px; margin-top: 15px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>💧 Water Level Monitor</h1>
  </div>
  <div class="container">
    <div class="alert" id="lowAlert">⚠️ LOW WATER LEVEL!</div>
    <div class="alert" id="highAlert">⚠️ HIGH WATER LEVEL!</div>
    
    <div class="card">
      <div class="tank-container">
        <div class="tank">
          <div class="water" id="water" style="height: 0%">
            <div class="water-waves"></div>
          </div>
          <div class="level-text"><span id="percent">0</span>%</div>
        </div>
      </div>
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value"><span id="level">0</span></div>
          <div class="stat-label">Level (cm)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="volume">0</span></div>
          <div class="stat-label">Volume (L)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" id="status">OK</div>
          <div class="stat-label">Status</div>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📈 Level History</h3>
      <canvas id="chart"></canvas>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">🎮 Pump Control</h3>
      <button id="pumpBtn" onclick="togglePump()">💧 Start Pump</button>
    </div>
  </div>
  
  <script>
    let pumpOn = false;
    let history = [];
    
    function togglePump() {
      fetch('/api/pump?state=' + (pumpOn ? '0' : '1'))
        .then(r => { if (!r.ok) r.text().then(t => alert(t)); });
    }
    
    function drawChart() {
      const canvas = document.getElementById('chart');
      const ctx = canvas.getContext('2d');
      canvas.width = canvas.offsetWidth;
      canvas.height = 100;
      
      ctx.fillStyle = '#0f0f1a';
      ctx.fillRect(0, 0, canvas.width, canvas.height);
      
      if (history.length < 2) return;
      
      ctx.strokeStyle = '#3498db';
      ctx.lineWidth = 2;
      ctx.beginPath();
      
      history.forEach((v, i) => {
        const x = (i / (history.length - 1)) * canvas.width;
        const y = canvas.height - (v / 100) * canvas.height;
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      });
      ctx.stroke();
      
      // Fill under line
      ctx.lineTo(canvas.width, canvas.height);
      ctx.lineTo(0, canvas.height);
      ctx.closePath();
      ctx.fillStyle = 'rgba(52, 152, 219, 0.2)';
      ctx.fill();
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('percent').textContent = Math.round(d.percent);
          document.getElementById('level').textContent = d.level.toFixed(1);
          document.getElementById('volume').textContent = d.volume.toFixed(1);
          document.getElementById('water').style.height = d.percent + '%';
          
          pumpOn = d.pumpOn;
          document.getElementById('pumpBtn').textContent = pumpOn ? '⏹️ Stop Pump' : '💧 Start Pump';
          document.getElementById('pumpBtn').className = pumpOn ? '' : 'off';
          
          document.getElementById('lowAlert').className = 'alert' + (d.lowAlert ? ' low' : '');
          document.getElementById('highAlert').className = 'alert' + (d.highAlert ? ' high' : '');
          
          const status = document.getElementById('status');
          if (!d.levelKnown) { status.textContent = 'NO SENSOR'; status.style.color = '#e74c3c'; }
          else if (d.lowAlert) { status.textContent = 'LOW'; status.style.color = '#e74c3c'; }
          else if (d.highAlert) { status.textContent = 'HIGH'; status.style.color = '#f39c12'; }
          else { status.textContent = 'OK'; status.style.color = '#27ae60'; }
          
          history = d.history;
          drawChart();
        });
    }
    
    setInterval(update, 1000);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n💧 Water Level Monitor");
  Serial.println("======================\n");
  
  // Initialize sensor pins
  #ifdef USE_ULTRASONIC
    pinMode(TRIG_PIN, OUTPUT);
    #ifdef ESP32
      pinMode(ECHO_PIN, INPUT_PULLDOWN);  // a broken wire then reads as no echo
    #else
      pinMode(ECHO_PIN, INPUT);
    #endif
    Serial.println("📡 Using: Ultrasonic sensor");
  #endif
  
  #ifdef USE_FLOAT_SWITCH
    pinMode(FLOAT_LOW_PIN, INPUT_PULLUP);
    pinMode(FLOAT_MID_PIN, INPUT_PULLUP);
    pinMode(FLOAT_HIGH_PIN, INPUT_PULLUP);
    Serial.println("📡 Using: Float switches");
  #endif
  
  #ifdef USE_CAPACITIVE
    pinMode(CAPACITIVE_PIN, INPUT);
    Serial.println("📡 Using: Capacitive sensor");
  #endif
  
  // Output pins
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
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
    doc["level"] = waterLevel;
    doc["percent"] = waterPercent;
    doc["volume"] = waterVolume;
    doc["lowAlert"] = lowAlert;
    doc["highAlert"] = highAlert;
    doc["pumpOn"] = pumpRunning;
    doc["levelKnown"] = levelKnown;
    
    JsonArray hist = doc["history"].to<JsonArray>();
    for (int i = 0; i < HISTORY_SIZE; i++) {
      int idx = (historyIndex + i) % HISTORY_SIZE;
      hist.add(levelHistory[idx] / TANK_HEIGHT * 100);
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/pump", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("state")) {
      bool state = request->getParam("state")->value() == "1";
      const char* reason = pumpBlockReason();
      if (state && reason) {
        request->send(409, "text/plain", String("Pump not started: ") + reason);
        return;
      }
      pumpOnRequested = state;  // a stop also cancels a waiting start
      if (!state) {
        pumpOffRequested = true;
        digitalWrite(PUMP_PIN, LOW);  // at once, without waiting for loop()
      }
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n💧 Monitoring water level...\n");
}

// ============ LOOP ============
void loop() {
  static unsigned long lastRead = 0;
  static unsigned long lastHistory = 0;
  
  // Pump requests from the web page
  if (pumpOffRequested) {
    pumpOffRequested = false;
    setPump(false);
  }
  if (pumpOnRequested) {
    pumpOnRequested = false;
    setPump(true);
  }
  
  // Read sensor every 500ms
  if (millis() - lastRead >= 500) {
    lastRead = millis();
    
    updateMeasurements();
    checkAlerts();
    
    Serial.printf("💧 Level: %.1f cm (%.0f%%) | Volume: %.1f L\n",
                  waterLevel, waterPercent, waterVolume);
  }
  
  // Add to history every minute
  if (millis() - lastHistory >= 60000) {
    lastHistory = millis();
    addToHistory(waterLevel);
  }
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "pump on") {
      setPump(true);
    }
    else if (cmd == "pump off") {
      setPump(false);
    }
    else if (cmd == "status") {
      Serial.printf("\n📊 Status:\n");
      Serial.printf("   Level: %.1f cm (%.0f%%)\n", waterLevel, waterPercent);
      Serial.printf("   Volume: %.1f L\n", waterVolume);
      Serial.printf("   Pump: %s\n\n", pumpRunning ? "ON" : "OFF");
    }
  }
}
