/**
 * Async Web Server Project
 * Serves a web interface to control GPIO and monitor sensors
 * Works on ESP32, ESP32-S3, and ESP8266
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
#include <LittleFS.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define LED_PIN 2
#define RELAY_PIN 5

// Many relay modules switch on when the pin is LOW. Set this to true for such a module.
#define RELAY_ACTIVE_LOW false

// ============ WEB SERVER ============
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

bool ledState = false;
bool relayState = false;

int relayLevel(bool on) {
  return on != RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void setRelay(bool on) {
  relayState = on;
  digitalWrite(RELAY_PIN, relayLevel(on));
}

// ============ HTML PAGE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP Control Panel</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; padding: 20px; }
    .container { max-width: 600px; margin: 0 auto; }
    h1 { text-align: center; margin-bottom: 30px; color: #00d9ff; }
    .card { background: #16213e; border-radius: 10px; padding: 20px; margin-bottom: 20px; }
    .card h2 { margin-bottom: 15px; color: #00d9ff; }
    .btn { padding: 15px 30px; border: none; border-radius: 8px; cursor: pointer; font-size: 16px; margin: 5px; }
    .btn-on { background: #00ff88; color: #000; }
    .btn-off { background: #ff4444; color: #fff; }
    .status { padding: 10px; border-radius: 5px; margin-top: 10px; }
    .online { background: #00ff8833; border: 1px solid #00ff88; }
    .sensor-value { font-size: 2em; font-weight: bold; color: #00d9ff; }
    #wsStatus { position: fixed; top: 10px; right: 10px; padding: 5px 10px; border-radius: 5px; }
    .ws-connected { background: #00ff88; color: #000; }
    .ws-disconnected { background: #ff4444; color: #fff; }
  </style>
</head>
<body>
  <div id="wsStatus" class="ws-disconnected">Disconnected</div>
  <div class="container">
    <h1>🔌 ESP Control Panel</h1>
    <p id="message" style="text-align:center;color:#ff4444"></p>
    
    <div class="card">
      <h2>💡 LED Control</h2>
      <button class="btn btn-on" onclick="sendCommand('led', 'on')">ON</button>
      <button class="btn btn-off" onclick="sendCommand('led', 'off')">OFF</button>
      <div class="status online">Status: <span id="ledStatus">-</span></div>
    </div>
    
    <div class="card">
      <h2>⚡ Relay Control</h2>
      <button class="btn btn-on" onclick="sendCommand('relay', 'on')">ON</button>
      <button class="btn btn-off" onclick="sendCommand('relay', 'off')">OFF</button>
      <div class="status online">Status: <span id="relayStatus">-</span></div>
    </div>
    
    <div class="card">
      <h2>📊 System Info</h2>
      <p>Free Heap: <span id="freeHeap" class="sensor-value">-</span> bytes</p>
      <p>Uptime: <span id="uptime" class="sensor-value">-</span> seconds</p>
      <p>WiFi RSSI: <span id="rssi" class="sensor-value">-</span> dBm</p>
    </div>
  </div>
  
  <script>
    let ws;
    
    function connectWebSocket() {
      ws = new WebSocket(`ws://${window.location.hostname}/ws`);
      
      ws.onopen = () => {
        document.getElementById('wsStatus').className = 'ws-connected';
        document.getElementById('wsStatus').innerText = 'Connected';
        document.getElementById('message').innerText = '';
      };
      
      ws.onclose = () => {
        document.getElementById('wsStatus').className = 'ws-disconnected';
        document.getElementById('wsStatus').innerText = 'Disconnected';
        // The state is not known now
        document.getElementById('ledStatus').innerText = '-';
        document.getElementById('relayStatus').innerText = '-';
        setTimeout(connectWebSocket, 3000);
      };
      
      ws.onmessage = (event) => {
        const data = JSON.parse(event.data);
        if (data.led !== undefined) {
          document.getElementById('ledStatus').innerText = data.led ? 'ON' : 'OFF';
        }
        if (data.relay !== undefined) {
          document.getElementById('relayStatus').innerText = data.relay ? 'ON' : 'OFF';
        }
        if (data.freeHeap !== undefined) {
          document.getElementById('freeHeap').innerText = data.freeHeap;
        }
        if (data.uptime !== undefined) {
          document.getElementById('uptime').innerText = data.uptime;
        }
        if (data.rssi !== undefined) {
          document.getElementById('rssi').innerText = data.rssi;
        }
      };
    }
    
    function sendCommand(device, action) {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ device: device, action: action }));
      } else {
        document.getElementById('message').innerText = 'Not connected: "' + device + ' ' + action + '" was not sent';
      }
    }
    
    connectWebSocket();
  </script>
</body>
</html>
)rawliteral";

// ============ WEBSOCKET HANDLER ============
void broadcastStatus();

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
    
    JsonDocument doc;
    deserializeJson(doc, (char*)data);
    
    String device = doc["device"];
    String action = doc["action"];
    
    if (device == "led") {
      ledState = (action == "on");
      digitalWrite(LED_PIN, ledState);
    } else if (device == "relay") {
      setRelay(action == "on");  // Anything but "on" switches it off
    }
    
    // Broadcast state to all clients
    JsonDocument response;
    response["led"] = ledState;
    response["relay"] = relayState;
    String responseStr;
    serializeJson(response, responseStr);
    ws.textAll(responseStr);
  }
}

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
               void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("WebSocket client #%u connected\n", client->id());
      broadcastStatus();
      break;
    case WS_EVT_DISCONNECT:
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
      break;
    default:
      break;
  }
}

// ============ BROADCAST STATUS ============
void broadcastStatus() {
  JsonDocument doc;
  doc["led"] = ledState;
  doc["relay"] = relayState;
  doc["freeHeap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  doc["rssi"] = WiFi.RSSI();
  
  String payload;
  serializeJson(doc, payload);
  ws.textAll(payload);
}

// ============ SETUP ============
void setup() {
  // Relay off first. The level is set before the pin becomes an output, so the relay does not click on.
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  
  Serial.begin(115200);
  
  pinMode(LED_PIN, OUTPUT);
  
  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  
  // Setup WebSocket
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  // Serve web page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.begin();
  Serial.println("Web server started!");
}

// ============ LOOP ============
void loop() {
  ws.cleanupClients();
  
  static unsigned long lastBroadcast = 0;
  if (millis() - lastBroadcast > 1000) {
    lastBroadcast = millis();
    broadcastStatus();
  }
}
