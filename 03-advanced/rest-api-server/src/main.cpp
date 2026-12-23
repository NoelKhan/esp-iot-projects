/**
 * REST API Server
 * Full CRUD API for IoT device control
 * JSON responses, authentication, error handling
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* API_KEY = "your-secret-api-key";  // For authentication

#define LED_PIN 2
#define RELAY_PIN 25
#define SENSOR_PIN 34

// ============ GLOBALS ============
AsyncWebServer server(80);

// Data storage
struct Device {
  String id;
  String name;
  String type;
  bool state;
  int value;
} devices[10];

int deviceCount = 0;

// ============ API DOCUMENTATION HTML ============
const char api_docs[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>REST API Documentation</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: 'Courier New', monospace; background: #0a0a0a; color: #0f0; padding: 20px; }
    .header { background: #1a1a1a; padding: 20px; border: 2px solid #0f0; margin-bottom: 20px; }
    .endpoint { background: #1a1a1a; padding: 15px; margin: 10px 0; border-left: 4px solid #0f0; }
    .method { display: inline-block; padding: 5px 10px; font-weight: bold; margin-right: 10px; }
    .get { background: #10b981; color: black; }
    .post { background: #3b82f6; color: white; }
    .put { background: #f59e0b; color: black; }
    .delete { background: #ef4444; color: white; }
    .path { color: #60a5fa; }
    .description { color: #999; margin: 10px 0; }
    .example { background: #0a0a0a; padding: 10px; margin: 10px 0; border: 1px solid #333; overflow-x: auto; }
    .response { color: #fbbf24; }
    .test-btn { background: #0f0; color: black; padding: 10px 20px; border: none; cursor: pointer; margin: 5px; }
    #output { background: #0a0a0a; padding: 15px; margin: 20px 0; border: 1px solid #0f0; min-height: 100px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>📡 REST API Documentation</h1>
    <p>Base URL: http://${location.host}/api</p>
    <p>API Key: Include in X-API-Key header</p>
  </div>
  
  <h2>🔧 System Endpoints</h2>
  
  <div class="endpoint">
    <span class="method get">GET</span>
    <span class="path">/api/status</span>
    <div class="description">Get system status and information</div>
    <div class="example">
      <strong>Response:</strong><br>
      {"uptime":12345,"freeHeap":250000,"wifiRssi":-65}
    </div>
    <button class="test-btn" onclick="test('GET', '/api/status')">Test</button>
  </div>
  
  <div class="endpoint">
    <span class="method get">GET</span>
    <span class="path">/api/sensors</span>
    <div class="description">Read all sensor values</div>
    <div class="example">
      <strong>Response:</strong><br>
      {"sensor1":2048,"sensor2":1024,"temperature":25.5}
    </div>
    <button class="test-btn" onclick="test('GET', '/api/sensors')">Test</button>
  </div>
  
  <h2>💡 Device Endpoints (CRUD)</h2>
  
  <div class="endpoint">
    <span class="method get">GET</span>
    <span class="path">/api/devices</span>
    <div class="description">List all devices</div>
    <button class="test-btn" onclick="test('GET', '/api/devices')">Test</button>
  </div>
  
  <div class="endpoint">
    <span class="method get">GET</span>
    <span class="path">/api/devices/:id</span>
    <div class="description">Get specific device</div>
    <button class="test-btn" onclick="test('GET', '/api/devices/device1')">Test</button>
  </div>
  
  <div class="endpoint">
    <span class="method post">POST</span>
    <span class="path">/api/devices</span>
    <div class="description">Create new device</div>
    <div class="example">
      <strong>Body:</strong><br>
      {"id":"device1","name":"LED Light","type":"light","state":false}
    </div>
    <button class="test-btn" onclick="testCreate()">Test</button>
  </div>
  
  <div class="endpoint">
    <span class="method put">PUT</span>
    <span class="path">/api/devices/:id</span>
    <div class="description">Update device</div>
    <div class="example">
      <strong>Body:</strong><br>
      {"state":true,"value":255}
    </div>
    <button class="test-btn" onclick="testUpdate()">Test</button>
  </div>
  
  <div class="endpoint">
    <span class="method delete">DELETE</span>
    <span class="path">/api/devices/:id</span>
    <div class="description">Delete device</div>
    <button class="test-btn" onclick="test('DELETE', '/api/devices/device1')">Test</button>
  </div>
  
  <h2>⚡ Control Endpoints</h2>
  
  <div class="endpoint">
    <span class="method post">POST</span>
    <span class="path">/api/led</span>
    <div class="description">Control LED (on/off/toggle)</div>
    <div class="example">
      <strong>Body:</strong> {"action":"on"} or {"action":"off"} or {"action":"toggle"}
    </div>
    <button class="test-btn" onclick="testLED('on')">ON</button>
    <button class="test-btn" onclick="testLED('off')">OFF</button>
    <button class="test-btn" onclick="testLED('toggle')">Toggle</button>
  </div>
  
  <h2>📊 Output</h2>
  <div id="output">Ready to test...</div>
  
  <script>
    function test(method, path) {
      fetch(path, {
        method: method,
        headers: {'X-API-Key': 'your-secret-api-key'}
      })
      .then(r => r.json())
      .then(data => {
        document.getElementById('output').innerHTML = 
          '<strong>' + method + ' ' + path + '</strong><br>' +
          '<span class="response">' + JSON.stringify(data, null, 2) + '</span>';
      })
      .catch(e => {
        document.getElementById('output').innerHTML = 
          '<strong style="color: #ef4444;">Error:</strong> ' + e.message;
      });
    }
    
    function testCreate() {
      fetch('/api/devices', {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'X-API-Key': 'your-secret-api-key'
        },
        body: JSON.stringify({
          id: 'device' + Date.now(),
          name: 'Test Device',
          type: 'sensor',
          state: true
        })
      })
      .then(r => r.json())
      .then(data => {
        document.getElementById('output').innerHTML = 
          '<strong>POST /api/devices</strong><br>' +
          '<span class="response">' + JSON.stringify(data, null, 2) + '</span>';
      });
    }
    
    function testUpdate() {
      fetch('/api/devices/device1', {
        method: 'PUT',
        headers: {
          'Content-Type': 'application/json',
          'X-API-Key': 'your-secret-api-key'
        },
        body: JSON.stringify({state: true, value: 128})
      })
      .then(r => r.json())
      .then(data => {
        document.getElementById('output').innerHTML = 
          '<strong>PUT /api/devices/device1</strong><br>' +
          '<span class="response">' + JSON.stringify(data, null, 2) + '</span>';
      });
    }
    
    function testLED(action) {
      fetch('/api/led', {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'X-API-Key': 'your-secret-api-key'
        },
        body: JSON.stringify({action: action})
      })
      .then(r => r.json())
      .then(data => {
        document.getElementById('output').innerHTML = 
          '<strong>POST /api/led</strong><br>' +
          '<span class="response">' + JSON.stringify(data, null, 2) + '</span>';
      });
    }
  </script>
</body>
</html>
)rawliteral";

// ============ AUTHENTICATION ============
bool checkAuth(AsyncWebServerRequest *request) {
  if (!request->hasHeader("X-API-Key")) {
    return false;
  }
  
  const AsyncWebHeader* header = request->getHeader("X-API-Key");
  return header->value() == API_KEY;
}

void sendUnauthorized(AsyncWebServerRequest *request) {
  JsonDocument doc;
  doc["error"] = "Unauthorized";
  doc["message"] = "Invalid or missing API key";
  
  String json;
  serializeJson(doc, json);
  request->send(401, "application/json", json);
}

// ============ API ENDPOINTS ============

// GET /api/status
void handleStatus(AsyncWebServerRequest *request) {
  JsonDocument doc;
  doc["uptime"] = millis() / 1000;
  doc["freeHeap"] = ESP.getFreeHeap();
  doc["wifiRssi"] = WiFi.RSSI();
  doc["ipAddress"] = WiFi.localIP().toString();
  
  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
}

// GET /api/sensors
void handleSensors(AsyncWebServerRequest *request) {
  JsonDocument doc;
  doc["sensor1"] = analogRead(SENSOR_PIN);
  doc["sensor2"] = random(0, 4095);
  
  #ifdef ESP32
    doc["temperature"] = temperatureRead();
  #else
    doc["temperature"] = 25.0;
  #endif
  
  doc["timestamp"] = millis();
  
  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
}

// GET /api/devices
void handleGetDevices(AsyncWebServerRequest *request) {
  JsonDocument doc;
  JsonArray arr = doc["devices"].to<JsonArray>();
  
  for (int i = 0; i < deviceCount; i++) {
    JsonObject obj = arr.add<JsonObject>();
    obj["id"] = devices[i].id;
    obj["name"] = devices[i].name;
    obj["type"] = devices[i].type;
    obj["state"] = devices[i].state;
    obj["value"] = devices[i].value;
  }
  
  doc["count"] = deviceCount;
  
  String json;
  serializeJson(doc, json);
  request->send(200, "application/json", json);
}

// GET /api/devices/:id
void handleGetDevice(AsyncWebServerRequest *request) {
  String id = request->pathArg(0);
  
  for (int i = 0; i < deviceCount; i++) {
    if (devices[i].id == id) {
      JsonDocument doc;
      doc["id"] = devices[i].id;
      doc["name"] = devices[i].name;
      doc["type"] = devices[i].type;
      doc["state"] = devices[i].state;
      doc["value"] = devices[i].value;
      
      String json;
      serializeJson(doc, json);
      request->send(200, "application/json", json);
      return;
    }
  }
  
  request->send(404, "application/json", "{\"error\":\"Device not found\"}");
}

// POST /api/devices (Create)
void handleCreateDevice(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  if (!checkAuth(request)) return;  // the request handler answers with 401
  JsonDocument doc;
  deserializeJson(doc, data, len);
  
  if (deviceCount >= 10) {
    request->send(400, "application/json", "{\"error\":\"Maximum devices reached\"}");
    return;
  }
  
  devices[deviceCount].id = doc["id"].as<String>();
  devices[deviceCount].name = doc["name"].as<String>();
  devices[deviceCount].type = doc["type"].as<String>();
  devices[deviceCount].state = doc["state"];
  devices[deviceCount].value = doc["value"] | 0;
  deviceCount++;
  
  Serial.println("✅ Device created: " + devices[deviceCount-1].name);
  
  JsonDocument response;
  response["success"] = true;
  response["message"] = "Device created";
  response["id"] = devices[deviceCount-1].id;
  
  String json;
  serializeJson(response, json);
  request->send(201, "application/json", json);
}

// PUT /api/devices/:id (Update)
void handleUpdateDevice(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  if (!checkAuth(request)) return;  // the request handler answers with 401
  String id = request->pathArg(0);
  
  for (int i = 0; i < deviceCount; i++) {
    if (devices[i].id == id) {
      JsonDocument doc;
      deserializeJson(doc, data, len);
      
      if (doc.containsKey("name")) devices[i].name = doc["name"].as<String>();
      if (doc.containsKey("type")) devices[i].type = doc["type"].as<String>();
      if (doc.containsKey("state")) devices[i].state = doc["state"];
      if (doc.containsKey("value")) devices[i].value = doc["value"];
      
      Serial.println("✏️ Device updated: " + devices[i].name);
      
      JsonDocument response;
      response["success"] = true;
      response["message"] = "Device updated";
      
      String json;
      serializeJson(response, json);
      request->send(200, "application/json", json);
      return;
    }
  }
  
  request->send(404, "application/json", "{\"error\":\"Device not found\"}");
}

// DELETE /api/devices/:id
void handleDeleteDevice(AsyncWebServerRequest *request) {
  String id = request->pathArg(0);
  
  for (int i = 0; i < deviceCount; i++) {
    if (devices[i].id == id) {
      // Shift remaining devices
      for (int j = i; j < deviceCount - 1; j++) {
        devices[j] = devices[j + 1];
      }
      deviceCount--;
      
      Serial.println("🗑️ Device deleted: " + id);
      
      JsonDocument response;
      response["success"] = true;
      response["message"] = "Device deleted";
      
      String json;
      serializeJson(response, json);
      request->send(200, "application/json", json);
      return;
    }
  }
  
  request->send(404, "application/json", "{\"error\":\"Device not found\"}");
}

// POST /api/led
void handleLED(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  if (!checkAuth(request)) return;  // the request handler answers with 401
  JsonDocument doc;
  deserializeJson(doc, data, len);
  
  String action = doc["action"];
  bool newState;
  
  if (action == "on") {
    newState = true;
  } else if (action == "off") {
    newState = false;
  } else if (action == "toggle") {
    newState = !digitalRead(LED_PIN);
  } else {
    request->send(400, "application/json", "{\"error\":\"Invalid action\"}");
    return;
  }
  
  digitalWrite(LED_PIN, newState);
  
  JsonDocument response;
  response["success"] = true;
  response["state"] = newState;
  response["action"] = action;
  
  String json;
  serializeJson(response, json);
  request->send(200, "application/json", json);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📡 REST API Server");
  Serial.println("===================\n");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(SENSOR_PIN, INPUT);
  
  // Add sample devices
  devices[0] = {"device1", "LED Light", "light", false, 0};
  devices[1] = {"device2", "Temperature Sensor", "sensor", true, 25};
  deviceCount = 2;
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", api_docs);
  });
  
  // System endpoints
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/sensors", HTTP_GET, [](AsyncWebServerRequest *request){
    if (!checkAuth(request)) {
      sendUnauthorized(request);
      return;
    }
    handleSensors(request);
  });
  
  // CRUD endpoints
  // Registered before "/api/devices", which also matches "/api/devices/<id>"
  server.on("^\\/api\\/devices\\/([a-zA-Z0-9]+)$", HTTP_GET, [](AsyncWebServerRequest *request){
    if (!checkAuth(request)) {
      sendUnauthorized(request);
      return;
    }
    handleGetDevice(request);
  });
  
  server.on("/api/devices", HTTP_GET, [](AsyncWebServerRequest *request){
    if (!checkAuth(request)) {
      sendUnauthorized(request);
      return;
    }
    handleGetDevices(request);
  });
  
  server.on("/api/devices", HTTP_POST, [](AsyncWebServerRequest *request){
    if (!checkAuth(request)) {
      sendUnauthorized(request);
      return;
    }
  }, NULL, handleCreateDevice);
  
  server.on("^\\/api\\/devices\\/([a-zA-Z0-9]+)$", HTTP_PUT, [](AsyncWebServerRequest *request){
    if (!checkAuth(request)) {
      sendUnauthorized(request);
      return;
    }
  }, NULL, handleUpdateDevice);
  
  server.on("^\\/api\\/devices\\/([a-zA-Z0-9]+)$", HTTP_DELETE, [](AsyncWebServerRequest *request){
    if (!checkAuth(request)) {
      sendUnauthorized(request);
      return;
    }
    handleDeleteDevice(request);
  });
  
  // Control endpoints
  server.on("/api/led", HTTP_POST, [](AsyncWebServerRequest *request){
    if (!checkAuth(request)) {
      sendUnauthorized(request);
      return;
    }
  }, NULL, handleLED);
  
  server.begin();
  
  Serial.println("📱 API Docs: http://" + WiFi.localIP().toString());
  Serial.println("🔑 API Key: " + String(API_KEY));
  Serial.println("✅ Ready!\n");
}

// ============ LOOP ============
void loop() {
  delay(10);
}

/*
 * REST API FEATURES:
 * 
 * - Full CRUD operations
 * - JSON request/response
 * - API key authentication
 * - Error handling
 * - Interactive documentation
 * - Standard HTTP methods
 * 
 * EXAMPLE REQUESTS (curl):
 * 
 * # Get status
 * curl http://ESP_IP/api/status
 * 
 * # Get sensors (with auth)
 * curl -H "X-API-Key: your-secret-api-key" http://ESP_IP/api/sensors
 * 
 * # List devices
 * curl -H "X-API-Key: your-secret-api-key" http://ESP_IP/api/devices
 * 
 * # Create device
 * curl -X POST -H "X-API-Key: your-secret-api-key" \
 *      -H "Content-Type: application/json" \
 *      -d '{"id":"dev3","name":"Relay","type":"switch","state":false}' \
 *      http://ESP_IP/api/devices
 * 
 * # Update device
 * curl -X PUT -H "X-API-Key: your-secret-api-key" \
 *      -H "Content-Type: application/json" \
 *      -d '{"state":true}' \
 *      http://ESP_IP/api/devices/dev3
 * 
 * # Delete device
 * curl -X DELETE -H "X-API-Key: your-secret-api-key" \
 *      http://ESP_IP/api/devices/dev3
 * 
 * # Control LED
 * curl -X POST -H "X-API-Key: your-secret-api-key" \
 *      -H "Content-Type: application/json" \
 *      -d '{"action":"toggle"}' \
 *      http://ESP_IP/api/led
 * 
 * INTEGRATION:
 * - Python: requests library
 * - Node.js: axios, fetch
 * - Mobile apps: HTTP clients
 * - Web apps: fetch API
 * - IoT platforms: HTTP integration
 * 
 * SECURITY:
 * - API key authentication
 * - HTTPS (add SSL certificates)
 * - Rate limiting
 * - CORS headers
 * - Input validation
 * 
 * APPLICATIONS:
 * - Mobile app backend
 * - Third-party integrations
 * - Automation systems
 * - Data collection
 * - Remote control
 */
