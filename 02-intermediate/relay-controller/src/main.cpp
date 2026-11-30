/**
 * Multi-Channel Relay Controller
 * Web interface for controlling multiple relays
 * Scheduling and timer support
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>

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

// Relay pins (active LOW for most relay modules)
#define RELAY1_PIN 16
#define RELAY2_PIN 17
#define RELAY3_PIN 18
#define RELAY4_PIN 19

#define NUM_RELAYS 4
#define RELAY_ACTIVE_LOW true

// ============ GLOBALS ============
AsyncWebServer server(80);
Preferences prefs;

int relayPins[NUM_RELAYS] = {RELAY1_PIN, RELAY2_PIN, RELAY3_PIN, RELAY4_PIN};
const char* relayNames[NUM_RELAYS] = {"Light", "Fan", "Heater", "Pump"};
bool relayStates[NUM_RELAYS] = {false, false, false, false};

// Timer structure
struct RelayTimer {
  bool enabled;
  unsigned long duration;  // ms
  unsigned long startTime;
} timers[NUM_RELAYS];

// ============ RELAY CONTROL ============
void setRelay(int index, bool state) {
  if (index < 0 || index >= NUM_RELAYS) return;
  
  relayStates[index] = state;
  
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(relayPins[index], state ? LOW : HIGH);
  } else {
    digitalWrite(relayPins[index], state ? HIGH : LOW);
  }
  
  Serial.printf("⚡ %s: %s\n", relayNames[index], state ? "ON" : "OFF");
  
  // Save state
  prefs.begin("relays", false);
  prefs.putBool(String(index).c_str(), state);
  prefs.end();
}

void toggleRelay(int index) {
  setRelay(index, !relayStates[index]);
}

void setAllRelays(bool state) {
  for (int i = 0; i < NUM_RELAYS; i++) {
    setRelay(i, state);
  }
}

// ============ TIMER FUNCTIONS ============
void startTimer(int index, unsigned long durationMs) {
  if (index < 0 || index >= NUM_RELAYS) return;
  
  timers[index].enabled = true;
  timers[index].duration = durationMs;
  timers[index].startTime = millis();
  
  setRelay(index, true);
  
  Serial.printf("⏱️ Timer started: %s for %lu seconds\n", 
                relayNames[index], durationMs / 1000);
}

void cancelTimer(int index) {
  if (index < 0 || index >= NUM_RELAYS) return;
  timers[index].enabled = false;
}

void checkTimers() {
  for (int i = 0; i < NUM_RELAYS; i++) {
    if (timers[i].enabled) {
      if (millis() - timers[i].startTime >= timers[i].duration) {
        Serial.printf("⏱️ Timer expired: %s\n", relayNames[i]);
        setRelay(i, false);
        timers[i].enabled = false;
      }
    }
  }
}

unsigned long getTimerRemaining(int index) {
  if (!timers[index].enabled) return 0;
  unsigned long elapsed = millis() - timers[index].startTime;
  if (elapsed >= timers[index].duration) return 0;
  return timers[index].duration - elapsed;
}

// ============ LOAD SAVED STATES ============
void loadSavedStates() {
  prefs.begin("relays", true);
  for (int i = 0; i < NUM_RELAYS; i++) {
    relayStates[i] = prefs.getBool(String(i).c_str(), false);
    setRelay(i, relayStates[i]);
  }
  prefs.end();
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Relay Controller</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%); padding: 20px; text-align: center; }
    .container { max-width: 500px; margin: 0 auto; padding: 20px; }
    .relay-card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 15px; }
    .relay-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 15px; }
    .relay-name { font-size: 1.2em; font-weight: bold; }
    .relay-status { padding: 5px 15px; border-radius: 20px; font-size: 0.9em; }
    .status-on { background: #27ae60; }
    .status-off { background: #7f8c8d; }
    .toggle-btn { width: 100%; padding: 15px; border: none; border-radius: 10px; font-size: 1.1em; cursor: pointer; margin-bottom: 10px; }
    .btn-on { background: #27ae60; color: white; }
    .btn-off { background: #e74c3c; color: white; }
    .timer-section { display: flex; gap: 10px; }
    .timer-section input { flex: 1; padding: 10px; border: 1px solid #333; border-radius: 8px; background: #0f0f1a; color: white; }
    .timer-section button { padding: 10px 20px; background: #3498db; color: white; border: none; border-radius: 8px; cursor: pointer; }
    .timer-active { color: #f39c12; font-size: 0.9em; margin-top: 10px; }
    .master-controls { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-bottom: 20px; }
    .master-controls button { padding: 15px; border: none; border-radius: 10px; font-size: 1em; cursor: pointer; }
    .all-on { background: #27ae60; color: white; }
    .all-off { background: #e74c3c; color: white; }
  </style>
</head>
<body>
  <div class="header">
    <h1>⚡ Relay Controller</h1>
  </div>
  <div class="container">
    <div class="master-controls">
      <button class="all-on" onclick="setAll(true)">All ON</button>
      <button class="all-off" onclick="setAll(false)">All OFF</button>
    </div>
    <div id="relays"></div>
  </div>
  
  <script>
    const relayNames = ['Light', 'Fan', 'Heater', 'Pump'];
    const NUM_RELAYS = 4;
    
    function init() {
      const container = document.getElementById('relays');
      for (let i = 0; i < NUM_RELAYS; i++) {
        container.innerHTML += `
          <div class="relay-card" id="relay${i}">
            <div class="relay-header">
              <span class="relay-name">🔌 ${relayNames[i]}</span>
              <span class="relay-status status-off" id="status${i}">OFF</span>
            </div>
            <button class="toggle-btn btn-off" id="btn${i}" onclick="toggle(${i})">Turn ON</button>
            <div class="timer-section">
              <input type="number" id="timer${i}" placeholder="Seconds" min="1">
              <button onclick="startTimer(${i})">⏱️ Timer</button>
            </div>
            <div class="timer-active" id="timerInfo${i}"></div>
          </div>
        `;
      }
    }
    
    function toggle(index) {
      fetch('/api/toggle?index=' + index);
    }
    
    function setAll(state) {
      fetch('/api/all?state=' + (state ? '1' : '0'));
    }
    
    function startTimer(index) {
      const seconds = document.getElementById('timer' + index).value;
      if (seconds > 0) {
        fetch('/api/timer?index=' + index + '&seconds=' + seconds);
      }
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          for (let i = 0; i < NUM_RELAYS; i++) {
            const isOn = d.states[i];
            document.getElementById('status' + i).textContent = isOn ? 'ON' : 'OFF';
            document.getElementById('status' + i).className = 'relay-status ' + (isOn ? 'status-on' : 'status-off');
            document.getElementById('btn' + i).textContent = isOn ? 'Turn OFF' : 'Turn ON';
            document.getElementById('btn' + i).className = 'toggle-btn ' + (isOn ? 'btn-on' : 'btn-off');
            
            const remaining = d.timers[i];
            if (remaining > 0) {
              document.getElementById('timerInfo' + i).textContent = '⏱️ ' + Math.ceil(remaining / 1000) + 's remaining';
            } else {
              document.getElementById('timerInfo' + i).textContent = '';
            }
          }
        });
    }
    
    init();
    update();
    setInterval(update, 1000);
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚡ Multi-Channel Relay Controller");
  Serial.println("==================================\n");
  
  // Initialize relay pins
  for (int i = 0; i < NUM_RELAYS; i++) {
    pinMode(relayPins[i], OUTPUT);
    // Start with relays off
    digitalWrite(relayPins[i], RELAY_ACTIVE_LOW ? HIGH : LOW);
    timers[i].enabled = false;
    Serial.printf("✅ %s on GPIO %d\n", relayNames[i], relayPins[i]);
  }
  
  // Load saved states
  loadSavedStates();
  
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
  
  server.on("/api/toggle", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("index")) {
      int index = request->getParam("index")->value().toInt();
      toggleRelay(index);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/set", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("index") && request->hasParam("state")) {
      int index = request->getParam("index")->value().toInt();
      bool state = request->getParam("state")->value() == "1";
      setRelay(index, state);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/all", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("state")) {
      bool state = request->getParam("state")->value() == "1";
      setAllRelays(state);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/timer", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("index") && request->hasParam("seconds")) {
      int index = request->getParam("index")->value().toInt();
      unsigned long seconds = request->getParam("seconds")->value().toInt();
      startTimer(index, seconds * 1000);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    JsonArray states = doc["states"].to<JsonArray>();
    JsonArray timerArr = doc["timers"].to<JsonArray>();
    
    for (int i = 0; i < NUM_RELAYS; i++) {
      states.add(relayStates[i]);
      timerArr.add(getTimerRemaining(i));
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   1 on/off  - Control relay 1");
  Serial.println("   all on    - All relays on");
  Serial.println("   all off   - All relays off\n");
}

// ============ LOOP ============
void loop() {
  // Check timers
  checkTimers();
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "all on") {
      setAllRelays(true);
    }
    else if (cmd == "all off") {
      setAllRelays(false);
    }
    else if (cmd.length() >= 3) {
      int relay = cmd.charAt(0) - '1';
      if (relay >= 0 && relay < NUM_RELAYS) {
        if (cmd.indexOf("on") > 0) setRelay(relay, true);
        else if (cmd.indexOf("off") > 0) setRelay(relay, false);
        else if (cmd.indexOf("toggle") > 0) toggleRelay(relay);
      }
    }
  }
  
  delay(100);
}
