/**
 * WebSocket Real-time Dashboard
 * Live sensor data streaming with bidirectional communication
 * Multiple clients, broadcast updates, control commands
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Sensor pins
#define TEMP_SENSOR_PIN 34
#define LIGHT_SENSOR_PIN 35
#define LED_PIN 2
#define RELAY_PIN 25

// Many relay modules switch on when the pin is LOW. Set this to true for such a module.
#define RELAY_ACTIVE_LOW false

// Update intervals
#define SENSOR_INTERVAL 1000
#define BROADCAST_INTERVAL 100

// ============ GLOBALS ============
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

unsigned long lastSensorRead = 0;
unsigned long lastBroadcast = 0;

// Sensor data
float temperature = 0.0;
int lightLevel = 0;
int humidity = 50;
bool ledState = false;
bool relayState = false;

// Client tracking
int clientCount = 0;

// ============ RELAY ============
int relayLevel(bool on) {
  return on != RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void setRelay(bool on) {
  relayState = on;
  digitalWrite(RELAY_PIN, relayLevel(on));
}

// ============ HTML/CSS/JS DASHBOARD ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32 Real-time Dashboard</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body { font-family: 'Segoe UI', Tahoma, sans-serif; background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%); min-height: 100vh; color: white; }
    .container { max-width: 1200px; margin: 0 auto; padding: 20px; }
    header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 30px; }
    h1 { font-size: 28px; }
    .status { display: flex; align-items: center; gap: 10px; }
    .status-dot { width: 12px; height: 12px; border-radius: 50%; background: #ff4757; }
    .status-dot.connected { background: #2ed573; animation: pulse 2s infinite; }
    @keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: 0.5; } }
    .clients { font-size: 14px; color: #a0a0a0; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 20px; margin-bottom: 30px; }
    .card { background: rgba(255,255,255,0.05); border-radius: 16px; padding: 24px; backdrop-filter: blur(10px); border: 1px solid rgba(255,255,255,0.1); }
    .card-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px; }
    .card-title { font-size: 14px; color: #a0a0a0; text-transform: uppercase; letter-spacing: 1px; }
    .card-icon { font-size: 24px; }
    .card-value { font-size: 48px; font-weight: bold; margin-bottom: 10px; }
    .card-value.temp { color: #ff6b6b; }
    .card-value.light { color: #ffd93d; }
    .card-value.humidity { color: #6bcb77; }
    .card-value.uptime { color: #4d96ff; }
    .card-unit { font-size: 24px; color: #a0a0a0; }
    .card-trend { font-size: 12px; color: #a0a0a0; }
    .chart-card { grid-column: 1 / -1; }
    .chart-container { height: 300px; }
    .controls { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 20px; }
    .control-card { background: rgba(255,255,255,0.05); border-radius: 16px; padding: 20px; display: flex; align-items: center; justify-content: space-between; }
    .control-label { font-size: 16px; }
    .switch { position: relative; width: 60px; height: 34px; }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #444; border-radius: 34px; transition: 0.4s; }
    .slider:before { position: absolute; content: ""; height: 26px; width: 26px; left: 4px; bottom: 4px; background-color: white; border-radius: 50%; transition: 0.4s; }
    input:checked + .slider { background-color: #2ed573; }
    input:checked + .slider:before { transform: translateX(26px); }
    .log-card { max-height: 200px; overflow-y: auto; }
    .log-entry { font-family: monospace; font-size: 12px; padding: 4px 8px; border-bottom: 1px solid rgba(255,255,255,0.1); }
    .log-entry.info { color: #4d96ff; }
    .log-entry.success { color: #2ed573; }
    .log-entry.warning { color: #ffd93d; }
    .log-entry.error { color: #ff4757; }
    .btn { padding: 12px 24px; border: none; border-radius: 8px; cursor: pointer; font-size: 14px; font-weight: bold; transition: all 0.3s; }
    .btn-primary { background: #4d96ff; color: white; }
    .btn-primary:hover { background: #3d86ef; transform: translateY(-2px); }
    .btn-danger { background: #ff4757; color: white; }
    .btn-danger:hover { background: #ff3747; }
    .actions { display: flex; gap: 10px; margin-top: 20px; }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <h1>📊 ESP32 Real-time Dashboard</h1>
      <div class="status">
        <div class="status-dot" id="status-dot"></div>
        <span id="connection-status">Disconnected</span>
        <span class="clients">(<span id="client-count">0</span> clients)</span>
      </div>
    </header>
    
    <div class="grid">
      <div class="card">
        <div class="card-header">
          <span class="card-title">Temperature</span>
          <span class="card-icon">🌡️</span>
        </div>
        <div class="card-value temp"><span id="temp-value">--</span><span class="card-unit">°C</span></div>
        <div class="card-trend" id="temp-trend">Waiting for data...</div>
      </div>
      
      <div class="card">
        <div class="card-header">
          <span class="card-title">Light Level</span>
          <span class="card-icon">💡</span>
        </div>
        <div class="card-value light"><span id="light-value">--</span><span class="card-unit">%</span></div>
        <div class="card-trend" id="light-trend">Waiting for data...</div>
      </div>
      
      <div class="card">
        <div class="card-header">
          <span class="card-title">Humidity</span>
          <span class="card-icon">💧</span>
        </div>
        <div class="card-value humidity"><span id="humidity-value">--</span><span class="card-unit">%</span></div>
        <div class="card-trend" id="humidity-trend">Waiting for data...</div>
      </div>
      
      <div class="card">
        <div class="card-header">
          <span class="card-title">Uptime</span>
          <span class="card-icon">⏱️</span>
        </div>
        <div class="card-value uptime" id="uptime-value">--</div>
        <div class="card-trend" id="heap-info">Free heap: -- bytes</div>
      </div>
      
      <div class="card chart-card">
        <div class="card-header">
          <span class="card-title">Real-time Chart</span>
          <span class="card-icon">📈</span>
        </div>
        <div class="chart-container">
          <canvas id="chart"></canvas>
        </div>
      </div>
    </div>
    
    <h2 style="margin-bottom: 20px;">🎛️ Controls</h2>
    <div class="controls">
      <div class="control-card">
        <span class="control-label">💡 LED</span>
        <label class="switch">
          <input type="checkbox" id="led-switch" onchange="toggleLED()">
          <span class="slider"></span>
        </label>
      </div>
      
      <div class="control-card">
        <span class="control-label">⚡ Relay</span>
        <label class="switch">
          <input type="checkbox" id="relay-switch" onchange="toggleRelay()">
          <span class="slider"></span>
        </label>
      </div>
    </div>
    
    <div class="actions">
      <button class="btn btn-primary" onclick="requestStatus()">🔄 Refresh</button>
      <button class="btn btn-danger" onclick="sendReset()">🔁 Reset ESP</button>
    </div>
    
    <h2 style="margin: 30px 0 20px;">📋 Event Log</h2>
    <div class="card log-card" id="log-container">
      <div class="log-entry info">[System] Dashboard loaded</div>
    </div>
  </div>
  
  <script>
    let ws;
    let chart;
    // What the board last said. The switches show this, never what was only asked for.
    const confirmed = { led: false, relay: false };
    let dataPoints = { temp: [], light: [], humidity: [], labels: [] };
    const maxDataPoints = 50;
    let prevTemp = null, prevLight = null, prevHumidity = null;
    
    function initChart() {
      const ctx = document.getElementById('chart').getContext('2d');
      chart = new Chart(ctx, {
        type: 'line',
        data: {
          labels: [],
          datasets: [
            { label: 'Temperature (°C)', data: [], borderColor: '#ff6b6b', backgroundColor: 'rgba(255,107,107,0.1)', tension: 0.4, fill: true },
            { label: 'Light (%)', data: [], borderColor: '#ffd93d', backgroundColor: 'rgba(255,217,61,0.1)', tension: 0.4, fill: true },
            { label: 'Humidity (%)', data: [], borderColor: '#6bcb77', backgroundColor: 'rgba(107,203,119,0.1)', tension: 0.4, fill: true }
          ]
        },
        options: {
          responsive: true,
          maintainAspectRatio: false,
          plugins: { legend: { labels: { color: 'white' } } },
          scales: {
            x: { ticks: { color: '#a0a0a0' }, grid: { color: 'rgba(255,255,255,0.1)' } },
            y: { ticks: { color: '#a0a0a0' }, grid: { color: 'rgba(255,255,255,0.1)' } }
          },
          animation: { duration: 300 }
        }
      });
    }
    
    function connect() {
      const protocol = location.protocol === 'https:' ? 'wss:' : 'ws:';
      ws = new WebSocket(`${protocol}//${location.host}/ws`);
      
      ws.onopen = () => {
        document.getElementById('status-dot').classList.add('connected');
        document.getElementById('connection-status').textContent = 'Connected';
        addLog('Connected to ESP32', 'success');
        requestStatus();
      };
      
      ws.onclose = () => {
        document.getElementById('status-dot').classList.remove('connected');
        document.getElementById('connection-status').textContent = 'Disconnected';
        enableSwitches(false);
        addLog('Connection lost. Reconnecting...', 'warning');
        setTimeout(connect, 2000);
      };
      
      ws.onerror = (error) => {
        addLog('WebSocket error', 'error');
        console.error('WebSocket error:', error);
      };
      
      ws.onmessage = (event) => {
        try {
          const data = JSON.parse(event.data);
          handleMessage(data);
        } catch (e) {
          console.error('Parse error:', e);
        }
      };
    }
    
    function handleMessage(data) {
      if (data.type === 'sensor') {
        updateSensorDisplay(data);
        updateChart(data);
      } else if (data.type === 'status') {
        confirmed.led = data.led;
        confirmed.relay = data.relay;
        document.getElementById('led-switch').checked = data.led;
        document.getElementById('relay-switch').checked = data.relay;
        enableSwitches(true);
        document.getElementById('client-count').textContent = data.clients;
        addLog(`Status update: LED=${data.led}, Relay=${data.relay}`, 'info');
      } else if (data.type === 'ack') {
        addLog(`Command acknowledged: ${data.command}`, 'success');
      } else if (data.type === 'error') {
        addLog(`Refused by the board: ${data.message}`, 'error');
      }
    }
    
    function updateSensorDisplay(data) {
      const tempTrend = prevTemp !== null ? (data.temp > prevTemp ? '↑' : data.temp < prevTemp ? '↓' : '→') : '';
      const lightTrend = prevLight !== null ? (data.light > prevLight ? '↑' : data.light < prevLight ? '↓' : '→') : '';
      const humidityTrend = prevHumidity !== null ? (data.humidity > prevHumidity ? '↑' : data.humidity < prevHumidity ? '↓' : '→') : '';
      
      document.getElementById('temp-value').textContent = data.temp.toFixed(1);
      document.getElementById('light-value').textContent = data.light;
      document.getElementById('humidity-value').textContent = data.humidity;
      document.getElementById('uptime-value').textContent = formatUptime(data.uptime);
      document.getElementById('heap-info').textContent = `Free heap: ${data.heap.toLocaleString()} bytes`;
      
      document.getElementById('temp-trend').textContent = `${tempTrend} ${data.temp > 30 ? 'High' : data.temp < 15 ? 'Low' : 'Normal'}`;
      document.getElementById('light-trend').textContent = `${lightTrend} ${data.light > 70 ? 'Bright' : data.light < 30 ? 'Dark' : 'Normal'}`;
      document.getElementById('humidity-trend').textContent = `${humidityTrend} ${data.humidity > 70 ? 'High' : data.humidity < 30 ? 'Low' : 'Normal'}`;
      
      prevTemp = data.temp;
      prevLight = data.light;
      prevHumidity = data.humidity;
    }
    
    function updateChart(data) {
      const now = new Date().toLocaleTimeString();
      
      dataPoints.labels.push(now);
      dataPoints.temp.push(data.temp);
      dataPoints.light.push(data.light);
      dataPoints.humidity.push(data.humidity);
      
      if (dataPoints.labels.length > maxDataPoints) {
        dataPoints.labels.shift();
        dataPoints.temp.shift();
        dataPoints.light.shift();
        dataPoints.humidity.shift();
      }
      
      chart.data.labels = dataPoints.labels;
      chart.data.datasets[0].data = dataPoints.temp;
      chart.data.datasets[1].data = dataPoints.light;
      chart.data.datasets[2].data = dataPoints.humidity;
      chart.update('none');
    }
    
    function formatUptime(seconds) {
      const h = Math.floor(seconds / 3600);
      const m = Math.floor((seconds % 3600) / 60);
      const s = seconds % 60;
      return `${h}h ${m}m ${s}s`;
    }
    
    function sendCommand(cmd, value) {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ command: cmd, value: value }));
        return true;
      }
      addLog(`Not connected: "${cmd}" was not sent`, 'error');
      return false;
    }
    
    function enableSwitches(on) {
      document.getElementById('led-switch').disabled = !on;
      document.getElementById('relay-switch').disabled = !on;
    }
    
    function requestSwitch(device, name) {
      const box = document.getElementById(`${device}-switch`);
      const wanted = box.checked;
      box.checked = confirmed[device];  // Moves when the board confirms
      if (sendCommand(device, wanted)) addLog(`Asked for ${name} ${wanted ? 'ON' : 'OFF'}`, 'info');
    }
    
    function toggleLED() {
      requestSwitch('led', 'LED');
    }
    
    function toggleRelay() {
      requestSwitch('relay', 'relay');
    }
    
    function requestStatus() {
      sendCommand('status', true);
    }
    
    function sendReset() {
      if (confirm('Are you sure you want to reset the ESP32?')) {
        if (sendCommand('reset', true)) addLog('Reset command sent', 'warning');
      }
    }
    
    function addLog(message, type = 'info') {
      const container = document.getElementById('log-container');
      const entry = document.createElement('div');
      entry.className = `log-entry ${type}`;
      entry.textContent = `[${new Date().toLocaleTimeString()}] ${message}`;
      container.insertBefore(entry, container.firstChild);
      
      while (container.children.length > 50) {
        container.removeChild(container.lastChild);
      }
    }
    
    enableSwitches(false);
    initChart();
    connect();
  </script>
</body>
</html>
)rawliteral";

// ============ WEBSOCKET HANDLERS ============
// Prototypes (Arduino generates these for .ino sketches)
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
void handleCommand(AsyncWebSocketClient *client, char* payload);
void sendAck(AsyncWebSocketClient *client, const char* command);
void sendError(AsyncWebSocketClient *client, const char* message);
void broadcastStatus();
void broadcastSensorData();
void readSensors();

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, 
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  
  switch (type) {
    case WS_EVT_CONNECT:
      clientCount++;
      Serial.printf("🔗 Client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
      broadcastStatus();
      break;
      
    case WS_EVT_DISCONNECT:
      clientCount--;
      Serial.printf("🔌 Client #%u disconnected\n", client->id());
      broadcastStatus();
      break;
      
    case WS_EVT_DATA: {
      AwsFrameInfo *info = (AwsFrameInfo*)arg;
      if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
        data[len] = 0;
        handleCommand(client, (char*)data);
      }
      break;
    }
    
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

void handleCommand(AsyncWebSocketClient *client, char* payload) {
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload);
  
  if (error) {
    Serial.println("⚠️ JSON parse error");
    return;
  }
  
  const char* command = doc["command"];
  if (command == nullptr) {
    sendError(client, "no command");
    return;
  }
  
  // Only a real true or false may switch an output. The text "off" would count as true.
  bool isSwitch = strcmp(command, "led") == 0 || strcmp(command, "relay") == 0;
  if (isSwitch && !doc["value"].is<bool>()) {
    sendError(client, "value must be true or false");
    return;
  }
  
  if (strcmp(command, "led") == 0) {
    ledState = doc["value"].as<bool>();
    digitalWrite(LED_PIN, ledState);
    Serial.printf("💡 LED: %s\n", ledState ? "ON" : "OFF");
    sendAck(client, "led");
    broadcastStatus();
    
  } else if (strcmp(command, "relay") == 0) {
    setRelay(doc["value"].as<bool>());
    Serial.printf("⚡ Relay: %s\n", relayState ? "ON" : "OFF");
    sendAck(client, "relay");
    broadcastStatus();
    
  } else if (strcmp(command, "status") == 0) {
    broadcastStatus();
    
  } else if (strcmp(command, "reset") == 0) {
    Serial.println("🔁 Reset requested!");
    delay(100);
    ESP.restart();
  }
}

void sendAck(AsyncWebSocketClient *client, const char* command) {
  StaticJsonDocument<128> doc;
  doc["type"] = "ack";
  doc["command"] = command;
  
  String json;
  serializeJson(doc, json);
  client->text(json);
}

void sendError(AsyncWebSocketClient *client, const char* message) {
  StaticJsonDocument<128> doc;
  doc["type"] = "error";
  doc["message"] = message;
  
  String json;
  serializeJson(doc, json);
  client->text(json);
}

void broadcastStatus() {
  StaticJsonDocument<256> doc;
  doc["type"] = "status";
  doc["led"] = ledState;
  doc["relay"] = relayState;
  doc["clients"] = clientCount;
  
  String json;
  serializeJson(doc, json);
  ws.textAll(json);
}

void broadcastSensorData() {
  StaticJsonDocument<256> doc;
  doc["type"] = "sensor";
  doc["temp"] = temperature;
  doc["light"] = lightLevel;
  doc["humidity"] = humidity;
  doc["uptime"] = millis() / 1000;
  doc["heap"] = ESP.getFreeHeap();
  
  String json;
  serializeJson(doc, json);
  ws.textAll(json);
}

// ============ SENSOR READING ============
void readSensors() {
  // Read analog sensors (simulated values for demo)
  int rawTemp = analogRead(TEMP_SENSOR_PIN);
  int rawLight = analogRead(LIGHT_SENSOR_PIN);
  
  // Convert to meaningful values
  // Temperature: LM35 or NTC thermistor simulation
  temperature = (rawTemp / 4095.0) * 50.0 + 15.0;  // 15-65°C range
  
  // Light: Photoresistor percentage
  lightLevel = map(rawLight, 0, 4095, 0, 100);
  
  // Humidity: Simulated with random variation
  humidity = constrain(humidity + random(-2, 3), 30, 80);
}

// ============ SETUP ============
void setup() {
  // Relay off first. The level is set before the pin becomes an output, so the relay does not click on.
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📊 WebSocket Real-time Dashboard");
  Serial.println("================================");
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(TEMP_SENSOR_PIN, INPUT);
  pinMode(LIGHT_SENSOR_PIN, INPUT);
  
  digitalWrite(LED_PIN, LOW);
  
  // Connect WiFi
  Serial.printf("📶 Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ Connected! IP: %s\n", WiFi.localIP().toString().c_str());
  
  // Setup WebSocket
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  // Serve main page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  // REST API endpoints
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request) {
    StaticJsonDocument<256> doc;
    doc["temp"] = temperature;
    doc["light"] = lightLevel;
    doc["humidity"] = humidity;
    doc["led"] = ledState;
    doc["relay"] = relayState;
    doc["uptime"] = millis() / 1000;
    doc["heap"] = ESP.getFreeHeap();
    doc["clients"] = clientCount;
    
    String json;
    serializeJson(doc, json);
    request->send(200, "application/json", json);
  });
  
  server.begin();
  
  Serial.println("\n🌐 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("📡 WebSocket: ws://" + WiFi.localIP().toString() + "/ws");
  Serial.println("🔌 REST API: http://" + WiFi.localIP().toString() + "/api/status");
}

// ============ MAIN LOOP ============
void loop() {
  unsigned long now = millis();
  
  // Read sensors periodically
  if (now - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = now;
    readSensors();
  }
  
  // Broadcast to all clients
  if (now - lastBroadcast >= BROADCAST_INTERVAL) {
    lastBroadcast = now;
    
    if (ws.count() > 0) {
      broadcastSensorData();
    }
  }
  
  // WebSocket cleanup
  ws.cleanupClients();
  
  delay(10);
}
