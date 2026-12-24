/**
 * Web-based Configuration Manager
 * Save device settings via web interface
 * No recompiling needed for config changes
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
#include <Preferences.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Login for the web page
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";  // At least 8 characters. The web page stays off until you change this

#define LED_PIN 2
#define MAX_SETTINGS_SIZE 2048  // Bytes

// ============ GLOBALS ============
AsyncWebServer server(80);

// ============ LOGIN ============
// Returns 0 if the request may go on, otherwise the HTTP code to refuse it with.
// A request that changes something also needs the X-Web-UI header. Another website cannot add it, so it cannot use a
// login that the browser remembers.
int whyRefused(AsyncWebServerRequest *request) {
  if (strcmp(WEB_PASSWORD, "changeme") == 0 || strlen(WEB_PASSWORD) < 8) return 403;
  if (!request->authenticate(WEB_USER, WEB_PASSWORD)) return 401;
  if (request->method() != HTTP_GET && !request->hasHeader("X-Web-UI")) return 403;
  return 0;
}

// Runs before every page. Uploads and request bodies arrive earlier, so their handlers ask whyRefused() themselves.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}
Preferences preferences;

// Configuration structure
struct DeviceConfig {
  String deviceName;
  int ledBrightness;
  int updateInterval;
  bool enableNotifications;
  String mqttServer;
  int mqttPort;
  int sensorThreshold;
  String timezone;
} config;

// ============ WEB INTERFACE ============
const char config_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Device Configuration</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0a0a0a; color: white; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 800px; margin: 20px auto; padding: 20px; }
    .card { background: #1a1a1a; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .form-group { margin: 20px 0; }
    label { display: block; margin-bottom: 8px; color: #999; font-size: 14px; }
    input[type="text"], input[type="number"], select { width: 100%; padding: 12px; border: none; border-radius: 8px; background: #2a2a2a; color: white; font-size: 16px; }
    input[type="checkbox"] { width: 24px; height: 24px; cursor: pointer; }
    .toggle-group { display: flex; align-items: center; gap: 10px; }
    .btn { padding: 15px 30px; background: #667eea; border: none; border-radius: 10px; color: white; cursor: pointer; font-size: 16px; margin: 5px; }
    .btn:hover { background: #5568d3; }
    .btn-danger { background: #ef4444; }
    .btn-danger:hover { background: #dc2626; }
    .status { padding: 15px; margin: 15px 0; border-radius: 8px; text-align: center; display: none; }
    .success { background: #10b981; display: block; }
    .error { background: #ef4444; display: block; }
    .info-row { display: flex; justify-content: space-between; padding: 10px 0; border-bottom: 1px solid #333; }
  </style>
</head>
<body>
  <div class="header">
    <h1>⚙️ Device Configuration</h1>
  </div>
  <div class="container">
    <div class="card">
      <h3>Device Information</h3>
      <div class="info-row"><span>Device ID:</span><span id="deviceId">-</span></div>
      <div class="info-row"><span>IP Address:</span><span id="ipAddr">-</span></div>
      <div class="info-row"><span>Uptime:</span><span id="uptime">-</span></div>
      <div class="info-row"><span>Free Heap:</span><span id="heap">-</span></div>
    </div>
    
    <form id="configForm">
      <div class="card">
        <h3>General Settings</h3>
        
        <div class="form-group">
          <label>Device Name</label>
          <input type="text" name="deviceName" id="deviceName" required>
        </div>
        
        <div class="form-group">
          <label>LED Brightness (0-255)</label>
          <input type="number" name="ledBrightness" id="ledBrightness" min="0" max="255" required>
        </div>
        
        <div class="form-group">
          <label>Update Interval (seconds)</label>
          <input type="number" name="updateInterval" id="updateInterval" min="1" max="3600" required>
        </div>
        
        <div class="form-group">
          <div class="toggle-group">
            <input type="checkbox" name="enableNotifications" id="enableNotifications">
            <label for="enableNotifications" style="margin: 0;">Enable Notifications</label>
          </div>
        </div>
      </div>
      
      <div class="card">
        <h3>Network Settings</h3>
        
        <div class="form-group">
          <label>MQTT Server</label>
          <input type="text" name="mqttServer" id="mqttServer">
        </div>
        
        <div class="form-group">
          <label>MQTT Port</label>
          <input type="number" name="mqttPort" id="mqttPort" min="1" max="65535">
        </div>
      </div>
      
      <div class="card">
        <h3>Sensor Settings</h3>
        
        <div class="form-group">
          <label>Sensor Threshold</label>
          <input type="number" name="sensorThreshold" id="sensorThreshold" min="0" max="4095">
        </div>
        
        <div class="form-group">
          <label>Timezone</label>
          <select name="timezone" id="timezone">
            <option value="UTC">UTC</option>
            <option value="EST">Eastern (EST)</option>
            <option value="CST">Central (CST)</option>
            <option value="MST">Mountain (MST)</option>
            <option value="PST">Pacific (PST)</option>
            <option value="GMT">GMT</option>
          </select>
        </div>
      </div>
      
      <div class="card">
        <button type="submit" class="btn">💾 Save Configuration</button>
        <button type="button" class="btn" onclick="loadConfig()">🔄 Reload</button>
        <button type="button" class="btn btn-danger" onclick="resetConfig()">🗑️ Reset to Defaults</button>
      </div>
    </form>
    
    <div id="status" class="status"></div>
  </div>
  
  <script>
    // Load device info
    function loadInfo() {
      fetch('/api/info').then(r => r.json()).then(data => {
        document.getElementById('deviceId').textContent = data.deviceId;
        document.getElementById('ipAddr').textContent = data.ip;
        document.getElementById('uptime').textContent = data.uptime;
        document.getElementById('heap').textContent = data.heap;
      });
    }
    
    // Load configuration
    function loadConfig() {
      fetch('/api/config').then(r => r.json()).then(data => {
        document.getElementById('deviceName').value = data.deviceName;
        document.getElementById('ledBrightness').value = data.ledBrightness;
        document.getElementById('updateInterval').value = data.updateInterval;
        document.getElementById('enableNotifications').checked = data.enableNotifications;
        document.getElementById('mqttServer').value = data.mqttServer;
        document.getElementById('mqttPort').value = data.mqttPort;
        document.getElementById('sensorThreshold').value = data.sensorThreshold;
        document.getElementById('timezone').value = data.timezone;
      });
    }
    
    // Save configuration
    document.getElementById('configForm').onsubmit = function(e) {
      e.preventDefault();
      
      const data = {
        deviceName: document.getElementById('deviceName').value,
        ledBrightness: parseInt(document.getElementById('ledBrightness').value),
        updateInterval: parseInt(document.getElementById('updateInterval').value),
        enableNotifications: document.getElementById('enableNotifications').checked,
        mqttServer: document.getElementById('mqttServer').value,
        mqttPort: parseInt(document.getElementById('mqttPort').value),
        sensorThreshold: parseInt(document.getElementById('sensorThreshold').value),
        timezone: document.getElementById('timezone').value
      };
      
      fetch('/api/config', {
        method: 'POST',
        headers: {'Content-Type': 'application/json', 'X-Web-UI': '1'},
        body: JSON.stringify(data)
      }).then(r => r.json()).then(result => {
        showStatus(result.message, result.success ? 'success' : 'error');
        if (result.success) {
          setTimeout(() => location.reload(), 2000);
        }
      });
    };
    
    // Reset configuration
    function resetConfig() {
      if (confirm('Reset to default settings?')) {
        fetch('/api/reset', {method: 'POST', headers: {'X-Web-UI': '1'}})
          .then(r => r.json())
          .then(result => {
            showStatus(result.message, 'success');
            setTimeout(() => location.reload(), 2000);
          });
      }
    }
    
    function showStatus(msg, type) {
      const status = document.getElementById('status');
      status.textContent = msg;
      status.className = 'status ' + type;
      setTimeout(() => status.style.display = 'none', 5000);
    }
    
    // Initialize
    loadInfo();
    loadConfig();
    setInterval(loadInfo, 5000);
  </script>
</body>
</html>
)rawliteral";

// ============ CONFIG MANAGEMENT ============
void loadDefaultConfig() {
  config.deviceName = "ESP32-Device";
  config.ledBrightness = 128;
  config.updateInterval = 10;
  config.enableNotifications = true;
  config.mqttServer = "mqtt.example.com";
  config.mqttPort = 1883;
  config.sensorThreshold = 2000;
  config.timezone = "UTC";
}

void loadConfig() {
  preferences.begin("config", false);
  
  config.deviceName = preferences.getString("deviceName", "ESP32-Device");
  config.ledBrightness = preferences.getInt("ledBright", 128);
  config.updateInterval = preferences.getInt("updateInt", 10);
  config.enableNotifications = preferences.getBool("notifications", true);
  config.mqttServer = preferences.getString("mqttServer", "mqtt.example.com");
  config.mqttPort = preferences.getInt("mqttPort", 1883);
  config.sensorThreshold = preferences.getInt("sensorThresh", 2000);
  config.timezone = preferences.getString("timezone", "UTC");
  
  preferences.end();
  
  Serial.println("✅ Configuration loaded");
}

void saveConfig() {
  preferences.begin("config", false);
  
  preferences.putString("deviceName", config.deviceName);
  preferences.putInt("ledBright", config.ledBrightness);
  preferences.putInt("updateInt", config.updateInterval);
  preferences.putBool("notifications", config.enableNotifications);
  preferences.putString("mqttServer", config.mqttServer);
  preferences.putInt("mqttPort", config.mqttPort);
  preferences.putInt("sensorThresh", config.sensorThreshold);
  preferences.putString("timezone", config.timezone);
  
  preferences.end();
  
  Serial.println("💾 Configuration saved");
}

void printConfig() {
  Serial.println("\n⚙️ Current Configuration:");
  Serial.println("Device Name: " + config.deviceName);
  Serial.println("LED Brightness: " + String(config.ledBrightness));
  Serial.println("Update Interval: " + String(config.updateInterval) + "s");
  Serial.println("Notifications: " + String(config.enableNotifications ? "ON" : "OFF"));
  Serial.println("MQTT Server: " + config.mqttServer);
  Serial.println("MQTT Port: " + String(config.mqttPort));
  Serial.println("Sensor Threshold: " + String(config.sensorThreshold));
  Serial.println("Timezone: " + config.timezone);
  Serial.println();
}

// ============ WEB SERVER ============
void setupWebServer() {
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", config_html);
  });
  
  server.on("/api/info", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["deviceId"] = String((uint32_t)ESP.getEfuseMac(), HEX);
    doc["ip"] = WiFi.localIP().toString();
    doc["uptime"] = String(millis() / 1000) + "s";
    doc["heap"] = String(ESP.getFreeHeap() / 1024) + " KB";
    
    String json;
    serializeJson(doc, json);
    request->send(200, "application/json", json);
  });
  
  server.on("/api/config", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["deviceName"] = config.deviceName;
    doc["ledBrightness"] = config.ledBrightness;
    doc["updateInterval"] = config.updateInterval;
    doc["enableNotifications"] = config.enableNotifications;
    doc["mqttServer"] = config.mqttServer;
    doc["mqttPort"] = config.mqttPort;
    doc["sensorThreshold"] = config.sensorThreshold;
    doc["timezone"] = config.timezone;
    
    String json;
    serializeJson(doc, json);
    request->send(200, "application/json", json);
  });
  
  server.on("/api/config", HTTP_POST, [](AsyncWebServerRequest *request){
      // The body handler below has collected the text
      JsonDocument doc;
      const char *text = (const char*)request->_tempObject;
      if (text == nullptr || deserializeJson(doc, text) || !doc.is<JsonObject>()) {
        request->send(400, "application/json", "{\"success\":false,\"message\":\"Not saved: settings not readable\"}");
        return;
      }
      
      config.deviceName = doc["deviceName"].as<String>();
      config.ledBrightness = doc["ledBrightness"];
      config.updateInterval = doc["updateInterval"];
      config.enableNotifications = doc["enableNotifications"];
      config.mqttServer = doc["mqttServer"].as<String>();
      config.mqttPort = doc["mqttPort"];
      config.sensorThreshold = doc["sensorThreshold"];
      config.timezone = doc["timezone"].as<String>();
      
      saveConfig();
      printConfig();
      
      request->send(200, "application/json", "{\"success\":true,\"message\":\"Configuration saved!\"}");
    }, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
      // The settings can arrive in several parts. The library frees _tempObject after the request
      if (whyRefused(request) != 0) return;
      if (index == 0 && request->_tempObject == nullptr && total <= MAX_SETTINGS_SIZE) {
        request->_tempObject = calloc(total + 1, 1);
      }
      if (request->_tempObject != nullptr && index + len <= total) {
        memcpy((char*)request->_tempObject + index, data, len);
      }
    }
  );
  
  server.on("/api/reset", HTTP_POST, [](AsyncWebServerRequest *request){
    loadDefaultConfig();
    saveConfig();
    request->send(200, "application/json", "{\"success\":true,\"message\":\"Reset to defaults!\"}");
  });
  
  server.begin();
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚙️ Web Configuration Manager");
  Serial.println("=============================\n");
  
  pinMode(LED_PIN, OUTPUT);
  
  // Load configuration
  loadConfig();
  printConfig();
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup web server
  setupWebServer();
  
  Serial.println("📱 Config Portal: http://" + WiFi.localIP().toString());
  Serial.println("✅ Ready!\n");
}

// ============ LOOP ============
void loop() {
  // Use configuration values
  analogWrite(LED_PIN, config.ledBrightness);
  
  // Your application logic using config values
  delay(1000);
}

/*
 * WEB CONFIGURATION FEATURES:
 * 
 * - No recompiling needed for changes
 * - Professional web interface
 * - Persistent storage (survives reboots)
 * - Input validation
 * - Default values
 * - Reset to factory settings
 * - Real-time device info
 * 
 * APPLICATIONS:
 * - Production devices
 * - Field deployment
 * - User customization
 * - Multiple installations
 * - Easy troubleshooting
 * 
 * EXPANDABLE:
 * - Add more config fields
 * - Import/export settings
 * - Configuration backup
 * - Multiple profiles
 * - Access control
 */
