/**
 * Multi-Channel Relay Controller
 * Web interface for controlling multiple relays
 * On/off control and timers
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <atomic>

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
#define MAX_TIMER_SECONDS 86400  // 24 hours

// ============ GLOBALS ============
AsyncWebServer server(80);

int relayPins[NUM_RELAYS] = {RELAY1_PIN, RELAY2_PIN, RELAY3_PIN, RELAY4_PIN};
const char* relayNames[NUM_RELAYS] = {"Light", "Fan", "Heater", "Pump"};
// Longest time each relay may stay on, in seconds. 0 = no limit. Without it a heater or pump would
// stay on for good when nobody, or no Wi-Fi, is there to switch it off.
const int maxOnSeconds[NUM_RELAYS] = {0, 0, 2 * 3600, 1800};
bool relayStates[NUM_RELAYS] = {false, false, false, false};

// Timer structure
struct RelayTimer {
  bool enabled;
  unsigned long duration;  // ms
  unsigned long startTime;
} timers[NUM_RELAYS];

// Only loop() switches relays. The web task leaves the latest request for each relay here.
const int NO_REQUEST = -1, REQUEST_OFF = 0, REQUEST_ON = MAX_TIMER_SECONDS + 1;  // 1 to MAX_TIMER_SECONDS: on with a timer
std::atomic<int> requests[NUM_RELAYS];
std::atomic<uint32_t> offs[NUM_RELAYS];  // an ON sent before the last OFF is out of date. Random at boot

// ============ RELAY CONTROL ============
int relayLevel(bool on) {
  return on != RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void relayOff(int index) {
  timers[index].enabled = false;
  relayStates[index] = false;
  digitalWrite(relayPins[index], relayLevel(false));
  Serial.printf("⚡ %s: OFF\n", relayNames[index]);
}

// seconds = 0 means no timer. The relay's own limit applies in any case.
void relayOn(int index, int seconds) {
  int limit = maxOnSeconds[index];
  if (limit > 0 && (seconds == 0 || seconds > limit)) seconds = limit;
  
  timers[index].duration = seconds * 1000UL;
  timers[index].startTime = millis();
  timers[index].enabled = seconds > 0;
  relayStates[index] = true;
  digitalWrite(relayPins[index], relayLevel(true));
  if (seconds > 0) Serial.printf("⚡ %s: ON for %d seconds\n", relayNames[index], seconds);
  else Serial.printf("⚡ %s: ON\n", relayNames[index]);
}

// For the serial monitor
void setRelay(int index, bool state) {
  if (state) {
    relayOn(index, 0);
  } else {
    offs[index]++;
    requests[index] = NO_REQUEST;  // a web ON that came just before this must not be carried out after it
    relayOff(index);
  }
}

void setAllRelays(bool state) {
  for (int i = 0; i < NUM_RELAYS; i++) {
    setRelay(i, state);
  }
}

// ============ TIMER FUNCTIONS ============
void checkTimers() {
  for (int i = 0; i < NUM_RELAYS; i++) {
    if (timers[i].enabled && millis() - timers[i].startTime >= timers[i].duration) {
      Serial.printf("⏱️ Timer expired: %s\n", relayNames[i]);
      offs[i]++;
      relayOff(i);
    }
  }
}

unsigned long getTimerRemaining(int index) {
  if (!timers[index].enabled) return 0;
  unsigned long elapsed = millis() - timers[index].startTime;
  if (elapsed >= timers[index].duration) return 0;
  return timers[index].duration - elapsed;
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
    #note { color: #f39c12; font-weight: bold; text-align: center; margin-bottom: 15px; }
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
    <div id="note"></div>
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
    
    // What the page shows now. A tap asks for the opposite, never for "toggle": if a timer has just
    // switched the relay off, a late tap on "Turn OFF" must not switch it on again.
    let states = [], offs = [], poll = null;
    
    // Gives up after 3 s, so a board that says nothing counts as an error
    function ask(url, controller = new AbortController()) {
      const timer = setTimeout(() => controller.abort(), 3000);
      return fetch(url, { signal: controller.signal })
        .then(r => r.text().then(text => ({ ok: r.ok, text })))
        .finally(() => clearTimeout(timer));
    }
    
    // One status request at a time. Its answer is dropped when a button was pressed meanwhile.
    function cancelPoll() {
      if (poll) poll.abort();
      poll = null;
    }
    
    function request(url, off) {
      cancelPoll();
      return ask(url)
        .then(r => { if (!r.ok) alert(r.text); cancelPoll(); update(); })
        .catch(() => alert(off ? 'NO ANSWER TO OFF. The relay may still be on.' : 'No answer from the board. The relay may still switch on.'));
    }
    
    function setRelay(index, on) {
      return request('/api/set?index=' + index + '&state=' + (on ? '1&offs=' + offs[index] : '0'), !on);
    }
    
    function toggle(index) {
      setRelay(index, !states[index]);
    }
    
    function setAll(state) {
      if (!state) return request('/api/all?state=0', true);
      for (let i = 0; i < NUM_RELAYS; i++) setRelay(i, true);
    }
    
    function startTimer(index) {
      const seconds = document.getElementById('timer' + index).value;
      if (seconds > 0) request('/api/timer?index=' + index + '&seconds=' + seconds + '&offs=' + offs[index]);
    }
    
    function update() {
      if (poll) return;
      const mine = poll = new AbortController();
      ask('/api/status', mine)
        .then(r => {
          if (poll !== mine) return;
          const d = JSON.parse(r.text);
          document.getElementById('note').textContent = '';
          states = d.states;
          offs = d.offs;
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
        })
        .catch(() => { if (poll === mine) showUnknown(); })
        .finally(() => { if (poll === mine) poll = null; });
    }
    
    // The buttons keep asking for what they say, so Turn OFF and All OFF can still be tried
    function showUnknown() {
      document.getElementById('note').textContent = 'No answer from the board. The buttons show old values.';
      for (let i = 0; i < NUM_RELAYS; i++) {
        document.getElementById('status' + i).textContent = '?';
        document.getElementById('status' + i).className = 'relay-status status-off';
        document.getElementById('timerInfo' + i).textContent = '';
      }
    }
    
    init();
    update();
    setInterval(update, 1000);
  </script>
</body>
</html>
)rawliteral";

// ============ WEB REQUESTS ============
// The whole text must be a number from 0 to max. Returns -1 if it is missing or anything else.
int numberParam(AsyncWebServerRequest *request, const char* name, int max) {
  if (!request->hasParam(name)) return -1;
  const String& text = request->getParam(name)->value();
  if (text.length() == 0) return -1;
  int value = 0;
  for (size_t i = 0; i < text.length(); i++) {
    if (text[i] < '0' || text[i] > '9') return -1;
    value = value * 10 + (text[i] - '0');
    if (value > max) return -1;
  }
  return value;
}

// Leaves the wanted state for loop()
void askRelay(AsyncWebServerRequest *request, int index, int wanted) {
  if (wanted == REQUEST_OFF) {
    offs[index]++;
  } else if (!request->hasParam("offs")) {
    request->send(400, "text/plain", "Add &offs= with this relay's number from offs in /api/status");
    return;
  } else if (request->getParam("offs")->value() != String(offs[index].load())) {
    // The page sends the OFF count it last saw, so an ON delayed on the network cannot undo an OFF
    request->send(409, "text/plain", "The relay was switched off, or the board restarted, after this request was sent. Try again.");
    return;
  }
  requests[index] = wanted;
  request->send(200, "text/plain", "OK");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚡ Multi-Channel Relay Controller");
  Serial.println("==================================\n");
  
  // Initialize relay pins
  for (int i = 0; i < NUM_RELAYS; i++) {
    // Start with relays off. The level is set first, or an active-low relay would click on here
    digitalWrite(relayPins[i], relayLevel(false));
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], relayLevel(false));
    relayStates[i] = false;
    timers[i].enabled = false;
    requests[i] = NO_REQUEST;
    Serial.printf("✅ %s on GPIO %d\n", relayNames[i], relayPins[i]);
  }
  
  // Connect in the background: timers and serial commands work without Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  // Not 0, so that an ON sent before a restart is out of date too
  for (int i = 0; i < NUM_RELAYS; i++) offs[i] = random(1, 1000000000);
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/set", HTTP_GET, [](AsyncWebServerRequest *request){
    int index = numberParam(request, "index", NUM_RELAYS - 1);
    int state = numberParam(request, "state", 1);
    if (index < 0 || state < 0) request->send(400, "text/plain", "Needs index 0 to 3 and state 0 or 1");
    else askRelay(request, index, state ? REQUEST_ON : REQUEST_OFF);
  });
  
  server.on("/api/all", HTTP_GET, [](AsyncWebServerRequest *request){
    if (numberParam(request, "state", 0) != 0) {
      request->send(400, "text/plain", "Only state=0. Switch relays on one by one with /api/set");
      return;
    }
    for (int i = 0; i < NUM_RELAYS; i++) {
      offs[i]++;
      requests[i] = REQUEST_OFF;
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/timer", HTTP_GET, [](AsyncWebServerRequest *request){
    int index = numberParam(request, "index", NUM_RELAYS - 1);
    int seconds = numberParam(request, "seconds", MAX_TIMER_SECONDS);
    if (index < 0 || seconds < 1) request->send(400, "text/plain", "Needs index 0 to 3 and seconds 1 to 86400");
    else if (maxOnSeconds[index] > 0 && seconds > maxOnSeconds[index]) request->send(400, "text/plain", "This relay may stay on for at most " + String(maxOnSeconds[index]) + " seconds");
    else askRelay(request, index, seconds);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    JsonArray states = doc["states"].to<JsonArray>();
    JsonArray timerArr = doc["timers"].to<JsonArray>();
    JsonArray offArr = doc["offs"].to<JsonArray>();
    
    for (int i = 0; i < NUM_RELAYS; i++) {
      states.add(relayStates[i]);
      timerArr.add(getTimerRemaining(i));
      offArr.add(offs[i].load());
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();
  
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   1 on/off  - Control relay 1");
  Serial.println("   all on    - All relays on");
  Serial.println("   all off   - All relays off\n");
}

// ============ SERIAL ============
void runCommand(String cmd) {
  cmd.trim();
  cmd.toLowerCase();
  if (cmd.length() == 0) return;
  
  int relay = cmd.charAt(0) - '1';
  if (cmd == "all on") setAllRelays(true);
  else if (cmd == "all off") setAllRelays(false);
  else if (relay >= 0 && relay < NUM_RELAYS && cmd.substring(1) == " on") setRelay(relay, true);
  else if (relay >= 0 && relay < NUM_RELAYS && cmd.substring(1) == " off") setRelay(relay, false);
  else Serial.println("❓ Unknown command, nothing changed");
}

// Collects a line until Enter, however slowly it is typed
void readSerial() {
  static String line;
  static bool tooLong = false;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (tooLong) Serial.println("❓ Line too long, nothing changed");
      else runCommand(line);
      line = "";
      tooLong = false;
    } else if (line.length() < 32) {
      line += c;
    } else {
      tooLong = true;
    }
  }
}

// ============ LOOP ============
void loop() {
  static bool online = false;
  if (online != (WiFi.status() == WL_CONNECTED)) {
    online = !online;
    if (online) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
    else Serial.println("❌ WiFi lost, timers and serial commands keep working");
  }
  
  checkTimers();
  readSerial();
  
  // Last, so that a web request always has the final word
  for (int i = 0; i < NUM_RELAYS; i++) {
    int wanted = requests[i].exchange(NO_REQUEST);
    if (wanted == REQUEST_OFF) relayOff(i);
    else if (wanted == REQUEST_ON) relayOn(i, 0);
    else if (wanted > 0) relayOn(i, wanted);
  }
  
  delay(20);
}
