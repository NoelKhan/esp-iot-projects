/**
 * WebSocket Server with Real-time Dashboard
 * Bi-directional communication for IoT control
 * Includes live sensor updates and remote control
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

// Output pins (for remote control demo)
#define LED_PIN 2
#define RELAY_PIN 5

// Many relay modules switch on when the pin is LOW. Set this to true for such a module.
#define RELAY_ACTIVE_LOW false

// ============ GLOBALS ============
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// System state
struct SystemState {
  bool ledOn;
  bool relayOn;
  int brightness;
  float temperature;
  float humidity;
  int rssi;
  unsigned long uptime;
  int clientCount;
} state = {false, false, 128, 25.0, 50.0, 0, 0, 0};

// ============ RELAY ============
int relayLevel(bool on) {
  return on != RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void setRelay(bool on) {
  state.relayOn = on;
  digitalWrite(RELAY_PIN, relayLevel(on));
}

// ============ WEB PAGE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP WebSocket Dashboard</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0f0f1a; color: #eee; min-height: 100vh; }
    
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .header h1 { margin: 0; }
    .status { display: inline-block; width: 10px; height: 10px; border-radius: 50%; margin-left: 10px; }
    .status.connected { background: #00ff88; box-shadow: 0 0 10px #00ff88; }
    .status.disconnected { background: #ff4444; }
    
    .container { max-width: 800px; margin: 0 auto; padding: 20px; }
    
    .card { background: #1a1a2e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .card h2 { margin-bottom: 15px; color: #667eea; }
    
    .sensor-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 15px; }
    .sensor-box { background: #16213e; padding: 20px; border-radius: 10px; text-align: center; }
    .sensor-value { font-size: 2em; font-weight: bold; color: #00d9ff; }
    .sensor-label { color: #888; margin-top: 5px; }
    .sensor-unit { font-size: 0.5em; color: #888; }
    
    .control-group { display: flex; align-items: center; justify-content: space-between; 
                     padding: 15px; background: #16213e; border-radius: 10px; margin-bottom: 10px; }
    .control-label { font-size: 1.1em; }
    
    .toggle { width: 60px; height: 30px; background: #333; border-radius: 15px; 
              position: relative; cursor: pointer; transition: 0.3s; }
    .toggle.on { background: #667eea; }
    .toggle::after { content: ''; position: absolute; width: 26px; height: 26px; 
                     background: white; border-radius: 50%; top: 2px; left: 2px; transition: 0.3s; }
    .toggle.on::after { left: 32px; }
    
    .slider-container { flex: 1; margin: 0 20px; }
    .slider { width: 100%; height: 8px; border-radius: 4px; background: #333; 
              appearance: none; outline: none; cursor: pointer; }
    .slider::-webkit-slider-thumb { appearance: none; width: 20px; height: 20px; 
                                    background: #667eea; border-radius: 50%; cursor: pointer; }
    
    .btn { padding: 12px 25px; border: none; border-radius: 8px; font-size: 16px; 
           cursor: pointer; transition: 0.3s; margin-right: 10px; }
    .btn-primary { background: #667eea; color: white; }
    .btn-danger { background: #ff4444; color: white; }
    .btn:hover { transform: scale(1.05); }
    
    .log { background: #0a0a14; padding: 15px; border-radius: 10px; height: 200px; 
           overflow-y: auto; font-family: monospace; font-size: 13px; }
    .log-entry { margin: 3px 0; }
    .log-entry.in { color: #00ff88; }
    .log-entry.out { color: #00d9ff; }
    .log-entry.error { color: #ff4444; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🌐 WebSocket Dashboard <span id="status" class="status disconnected"></span></h1>
  </div>
  
  <div class="container">
    <div class="card">
      <h2>📊 Sensors</h2>
      <div class="sensor-grid">
        <div class="sensor-box">
          <div class="sensor-value"><span id="temp">--</span><span class="sensor-unit">°C</span></div>
          <div class="sensor-label">Temperature</div>
        </div>
        <div class="sensor-box">
          <div class="sensor-value"><span id="humidity">--</span><span class="sensor-unit">%</span></div>
          <div class="sensor-label">Humidity</div>
        </div>
        <div class="sensor-box">
          <div class="sensor-value"><span id="rssi">--</span><span class="sensor-unit">dBm</span></div>
          <div class="sensor-label">WiFi Signal</div>
        </div>
        <div class="sensor-box">
          <div class="sensor-value"><span id="uptime">--</span></div>
          <div class="sensor-label">Uptime</div>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h2>🎮 Controls</h2>
      <div class="control-group">
        <span class="control-label">💡 LED</span>
        <div id="ledToggle" class="toggle" onclick="toggle('led')"></div>
      </div>
      <div class="control-group">
        <span class="control-label">⚡ Relay</span>
        <div id="relayToggle" class="toggle" onclick="toggle('relay')"></div>
      </div>
      <div class="control-group">
        <span class="control-label">🔆 Brightness</span>
        <div class="slider-container">
          <input type="range" id="brightness" class="slider" min="0" max="255" value="128"
                 oninput="setBrightness(this.value)">
        </div>
        <span id="brightnessVal">128</span>
      </div>
    </div>
    
    <div class="card">
      <h2>📡 WebSocket Log</h2>
      <div id="log" class="log"></div>
      <br>
      <button class="btn btn-primary" onclick="sendPing()">📤 Send Ping</button>
      <button class="btn btn-danger" onclick="clearLog()">🗑️ Clear</button>
    </div>
  </div>
  
  <script>
    var ws;
    // What the board last said. A tap asks for the opposite of this, so tapping twice asks for the same thing twice.
    var confirmed = {};
    
    function connect() {
      ws = new WebSocket('ws://' + window.location.hostname + '/ws');
      
      ws.onopen = function() {
        document.getElementById('status').className = 'status connected';
        log('Connected to WebSocket', 'in');
      };
      
      ws.onclose = function() {
        document.getElementById('status').className = 'status disconnected';
        log('Disconnected', 'error');
        confirmed = {};
        setTimeout(connect, 3000);
      };
      
      ws.onmessage = function(event) {
        var data = JSON.parse(event.data);
        log('← ' + event.data, 'in');
        
        // Update UI
        if (data.temperature !== undefined) document.getElementById('temp').textContent = data.temperature.toFixed(1);
        if (data.humidity !== undefined) document.getElementById('humidity').textContent = data.humidity.toFixed(0);
        if (data.rssi !== undefined) document.getElementById('rssi').textContent = data.rssi;
        if (data.uptime !== undefined) document.getElementById('uptime').textContent = formatUptime(data.uptime);
        
        if (data.ledOn !== undefined) {
          confirmed.led = data.ledOn;
          document.getElementById('ledToggle').className = 'toggle' + (data.ledOn ? ' on' : '');
        }
        if (data.relayOn !== undefined) {
          confirmed.relay = data.relayOn;
          document.getElementById('relayToggle').className = 'toggle' + (data.relayOn ? ' on' : '');
        }
        if (data.brightness !== undefined) {
          document.getElementById('brightness').value = data.brightness;
          document.getElementById('brightnessVal').textContent = data.brightness;
        }
      };
    }
    
    function send(obj) {
      if (!ws || ws.readyState !== WebSocket.OPEN) {
        log('Not connected, nothing sent', 'error');
        return;
      }
      var msg = JSON.stringify(obj);
      ws.send(msg);
      log('→ ' + msg, 'out');
    }
    
    function toggle(device) {
      if (confirmed[device] === undefined) {
        log('Not connected, nothing sent', 'error');
        return;
      }
      send({ action: 'set', device: device, on: !confirmed[device] });
    }
    
    function setBrightness(val) {
      document.getElementById('brightnessVal').textContent = val;
      send({ action: 'brightness', value: parseInt(val) });
    }
    
    function sendPing() {
      send({ action: 'ping', timestamp: Date.now() });
    }
    
    function formatUptime(seconds) {
      var h = Math.floor(seconds / 3600);
      var m = Math.floor((seconds % 3600) / 60);
      var s = seconds % 60;
      return h + 'h ' + m + 'm ' + s + 's';
    }
    
    function log(msg, type) {
      var logDiv = document.getElementById('log');
      var entry = document.createElement('div');
      entry.className = 'log-entry ' + (type || '');
      entry.textContent = new Date().toLocaleTimeString() + ' ' + msg;
      logDiv.appendChild(entry);
      logDiv.scrollTop = logDiv.scrollHeight;
    }
    
    function clearLog() {
      document.getElementById('log').innerHTML = '';
    }
    
    connect();
  </script>
</body>
</html>
)rawliteral";

// ============ WEBSOCKET HANDLERS ============
// Prototypes (Arduino generates these for .ino sketches)
void handleWebSocketMessage(AsyncWebSocketClient *client, uint8_t *data, size_t len);
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
void broadcastState();
void updateSensors();

// On the ESP32 the LED pin is driven by LEDC, where digitalWrite() has no effect
void applyLed() {
  #ifdef ESP32
    ledcWrite(0, state.ledOn ? state.brightness : 0);
  #else
    digitalWrite(LED_PIN, state.ledOn);
  #endif
}

void handleWebSocketMessage(AsyncWebSocketClient *client, uint8_t *data, size_t len) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, data, len);
  
  if (error) {
    Serial.println("JSON parse error");
    return;
  }
  
  String action = doc["action"];
  
  if (action == "set") {
    // The message says which state is wanted, so a repeated or late "off" can never switch something on
    String device = doc["device"];
    if (!doc["on"].is<bool>()) {
      Serial.println("Ignored: \"on\" must be true or false");
      return;
    }
    bool on = doc["on"];
    
    if (device == "led") {
      state.ledOn = on;
      applyLed();
      Serial.printf("LED: %s\n", state.ledOn ? "ON" : "OFF");
    }
    else if (device == "relay") {
      setRelay(on);
      Serial.printf("Relay: %s\n", state.relayOn ? "ON" : "OFF");
    }
    
    // Broadcast state to all clients
    broadcastState();
  }
  else if (action == "brightness") {
    state.brightness = doc["value"];
    applyLed();
    Serial.printf("Brightness: %d\n", state.brightness);
    broadcastState();
  }
  else if (action == "ping") {
    JsonDocument response;
    response["action"] = "pong";
    response["timestamp"] = doc["timestamp"];
    response["serverTime"] = millis();
    
    String payload;
    serializeJson(response, payload);
    client->text(payload);
  }
}

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, 
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("WebSocket client #%u connected from %s\n", 
                    client->id(), client->remoteIP().toString().c_str());
      state.clientCount = ws.count();
      broadcastState();
      break;
      
    case WS_EVT_DISCONNECT:
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      state.clientCount = ws.count();
      break;
      
    case WS_EVT_DATA:
      {
        AwsFrameInfo *info = (AwsFrameInfo*)arg;
        if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
          handleWebSocketMessage(client, data, len);
        }
      }
      break;
      
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

void broadcastState() {
  JsonDocument doc;
  doc["ledOn"] = state.ledOn;
  doc["relayOn"] = state.relayOn;
  doc["brightness"] = state.brightness;
  doc["temperature"] = state.temperature;
  doc["humidity"] = state.humidity;
  doc["rssi"] = state.rssi;
  doc["uptime"] = state.uptime;
  doc["clients"] = state.clientCount;
  
  String payload;
  serializeJson(doc, payload);
  ws.textAll(payload);
}

// ============ SENSOR SIMULATION ============
void updateSensors() {
  // Replace with actual sensor readings
  state.temperature = 22.0 + random(-20, 20) / 10.0;
  state.humidity = 55.0 + random(-50, 50) / 10.0;
  state.rssi = WiFi.RSSI();
  state.uptime = millis() / 1000;
}

// ============ SETUP ============
void setup() {
  // Relay off first. The level is set before the pin becomes an output, so the relay does not click on.
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🌐 WebSocket Server");
  Serial.println("===================\n");
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  
  #ifdef ESP32
    // PWM for brightness control
    ledcSetup(0, 5000, 8);
    ledcAttachPin(LED_PIN, 0);
  #endif
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup WebSocket
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  // Serve web page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  // REST API endpoints
  server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["ledOn"] = state.ledOn;
    doc["relayOn"] = state.relayOn;
    doc["brightness"] = state.brightness;
    doc["temperature"] = state.temperature;
    doc["humidity"] = state.humidity;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();
  
  Serial.println("\n✅ Server started!");
  Serial.println("   Open http://" + WiFi.localIP().toString() + " in browser\n");
}

// ============ LOOP ============
void loop() {
  // Update sensors and broadcast
  static unsigned long lastBroadcast = 0;
  if (millis() - lastBroadcast > 1000) {
    lastBroadcast = millis();
    
    updateSensors();
    ws.cleanupClients();
    
    if (ws.count() > 0) {
      broadcastState();
    }
  }
}
