/**
 * WiFi Manager with Captive Portal
 * Professional WiFi setup like commercial IoT devices
 * Multi-network support with fallback
 * Web-based configuration portal
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <DNSServer.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <DNSServer.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <Preferences.h>

// ============ CONFIGURATION ============
#define AP_SSID "ESP32-Setup"
#define AP_PASSWORD "12345678"  // At least 8 characters

#define LED_PIN 2
#define CONFIG_BUTTON_PIN 0  // Boot button

// ============ GLOBALS ============
DNSServer dnsServer;
AsyncWebServer server(80);
Preferences preferences;

bool isConfigMode = false;
const byte DNS_PORT = 53;

struct WiFiCredentials {
  String ssid;
  String password;
};

WiFiCredentials savedNetworks[5];
int networkCount = 0;

// ============ CAPTIVE PORTAL HTML ============
const char portal_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>WiFi Setup</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0a0a0a; color: white; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 20px auto; padding: 20px; }
    .card { background: #1a1a1a; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .network { background: #2a2a2a; padding: 15px; margin: 10px 0; border-radius: 10px; cursor: pointer; display: flex; justify-content: space-between; align-items: center; }
    .network:hover { background: #333; }
    .signal { font-size: 24px; }
    input { width: 100%; padding: 12px; margin: 10px 0; border: none; border-radius: 8px; background: #2a2a2a; color: white; font-size: 16px; }
    .btn { padding: 15px; background: #667eea; border: none; border-radius: 10px; color: white; cursor: pointer; font-size: 16px; width: 100%; margin: 10px 0; }
    .btn:hover { background: #5568d3; }
    .status { padding: 10px; margin: 10px 0; border-radius: 5px; text-align: center; }
    .success { background: #10b981; }
    .error { background: #ef4444; }
    #passwordForm { display: none; }
  </style>
</head>
<body>
  <div class="header">
    <h1>📶 WiFi Setup</h1>
    <p>Configure your device</p>
  </div>
  <div class="container">
    <div class="card">
      <h3>Available Networks</h3>
      <p style="color: #999; margin: 10px 0;">Scanning...</p>
      <div id="networks"></div>
    </div>
    
    <div class="card" id="passwordForm">
      <h3>Connect to <span id="selectedSSID"></span></h3>
      <input type="password" id="password" placeholder="Enter password" autocomplete="off">
      <button class="btn" onclick="connect()">🔒 Connect</button>
      <button class="btn" style="background: #666;" onclick="cancelConnect()">Cancel</button>
    </div>
    
    <div class="card">
      <h3>Manual Configuration</h3>
      <input type="text" id="manualSSID" placeholder="WiFi SSID">
      <input type="password" id="manualPassword" placeholder="WiFi Password">
      <button class="btn" onclick="connectManual()">📶 Connect</button>
    </div>
    
    <div id="status"></div>
  </div>
  
  <script>
    let selectedSSID = '';
    
    // Scan networks
    fetch('/api/scan').then(r => r.json()).then(data => {
      const container = document.getElementById('networks');
      container.innerHTML = '';
      
      if (data.networks.length === 0) {
        container.innerHTML = '<p style="color: #999;">No networks found</p>';
        return;
      }
      
      data.networks.forEach(net => {
        const signal = net.rssi > -50 ? '📶📶📶' : net.rssi > -70 ? '📶📶' : '📶';
        const lock = net.encryption ? '🔒' : '';
        
        const div = document.createElement('div');
        div.className = 'network';
        div.innerHTML = `
          <div><strong>${net.ssid}</strong> ${lock}</div>
          <div class="signal">${signal}</div>
        `;
        div.onclick = () => selectNetwork(net.ssid, net.encryption);
        container.appendChild(div);
      });
    });
    
    function selectNetwork(ssid, encrypted) {
      selectedSSID = ssid;
      document.getElementById('selectedSSID').textContent = ssid;
      
      if (encrypted) {
        document.getElementById('passwordForm').style.display = 'block';
        document.getElementById('password').value = '';
        document.getElementById('password').focus();
      } else {
        connect();
      }
    }
    
    function cancelConnect() {
      document.getElementById('passwordForm').style.display = 'none';
      selectedSSID = '';
    }
    
    function connect() {
      const password = document.getElementById('password').value;
      showStatus('Connecting to ' + selectedSSID + '...', 'success');
      
      fetch('/api/connect', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({ssid: selectedSSID, password: password})
      }).then(r => r.json()).then(data => {
        if (data.success) {
          showStatus('✅ Connected! Device will restart...', 'success');
          setTimeout(() => location.reload(), 3000);
        } else {
          showStatus('❌ Connection failed: ' + data.message, 'error');
        }
      });
    }
    
    function connectManual() {
      const ssid = document.getElementById('manualSSID').value;
      const password = document.getElementById('manualPassword').value;
      
      if (!ssid) {
        showStatus('❌ Please enter SSID', 'error');
        return;
      }
      
      showStatus('Connecting to ' + ssid + '...', 'success');
      
      fetch('/api/connect', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({ssid: ssid, password: password})
      }).then(r => r.json()).then(data => {
        if (data.success) {
          showStatus('✅ Connected! Device will restart...', 'success');
          setTimeout(() => location.reload(), 3000);
        } else {
          showStatus('❌ Connection failed: ' + data.message, 'error');
        }
      });
    }
    
    function showStatus(msg, type) {
      const status = document.getElementById('status');
      status.innerHTML = '<div class="status ' + type + '">' + msg + '</div>';
    }
  </script>
</body>
</html>
)rawliteral";

// ============ WiFi MANAGEMENT ============
void loadSavedNetworks() {
  preferences.begin("wifi", false);
  networkCount = preferences.getInt("count", 0);
  
  for (int i = 0; i < networkCount && i < 5; i++) {
    savedNetworks[i].ssid = preferences.getString(("ssid" + String(i)).c_str(), "");
    savedNetworks[i].password = preferences.getString(("pass" + String(i)).c_str(), "");
  }
  
  preferences.end();
  
  Serial.println("📱 Loaded " + String(networkCount) + " saved networks");
}

void saveNetwork(String ssid, String password) {
  // Check if already exists
  for (int i = 0; i < networkCount; i++) {
    if (savedNetworks[i].ssid == ssid) {
      savedNetworks[i].password = password;
      Serial.println("📝 Updated network: " + ssid);
      goto save_prefs;
    }
  }
  
  // Add new network
  if (networkCount < 5) {
    savedNetworks[networkCount].ssid = ssid;
    savedNetworks[networkCount].password = password;
    networkCount++;
    Serial.println("📝 Saved new network: " + ssid);
  }
  
save_prefs:
  preferences.begin("wifi", false);
  preferences.putInt("count", networkCount);
  
  for (int i = 0; i < networkCount; i++) {
    preferences.putString(("ssid" + String(i)).c_str(), savedNetworks[i].ssid);
    preferences.putString(("pass" + String(i)).c_str(), savedNetworks[i].password);
  }
  
  preferences.end();
}

bool connectToWiFi(String ssid, String password, int timeout = 20) {
  Serial.println("🔌 Connecting to: " + ssid);
  
  WiFi.begin(ssid.c_str(), password.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < timeout) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
    return true;
  }
  
  Serial.println("\n❌ Connection failed");
  return false;
}

bool tryConnectSavedNetworks() {
  for (int i = 0; i < networkCount; i++) {
    if (connectToWiFi(savedNetworks[i].ssid, savedNetworks[i].password, 10)) {
      return true;
    }
  }
  return false;
}

// ============ CONFIG MODE ============
void startConfigMode() {
  isConfigMode = true;
  Serial.println("\n🔧 Starting configuration mode...");
  
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  
  Serial.println("✅ Access Point started");
  Serial.println("📶 SSID: " + String(AP_SSID));
  Serial.println("🔒 Password: " + String(AP_PASSWORD));
  Serial.println("📱 IP: " + WiFi.softAPIP().toString());
  
  // Start DNS server for captive portal
  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  
  // Setup web server
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", portal_html);
  });
  
  server.on("/api/scan", HTTP_GET, [](AsyncWebServerRequest *request){
    int n = WiFi.scanNetworks();
    
    String json = "{\"networks\":[";
    for (int i = 0; i < n; i++) {
      if (i > 0) json += ",";
      json += "{";
      json += "\"ssid\":\"" + WiFi.SSID(i) + "\",";
      json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
      json += "\"encryption\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
      json += "}";
    }
    json += "]}";
    
    request->send(200, "application/json", json);
  });
  
  server.on("/api/connect", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
      String body = "";
      for (size_t i = 0; i < len; i++) {
        body += (char)data[i];
      }
      
      // Parse JSON (simple)
      int ssidStart = body.indexOf("\"ssid\":\"") + 8;
      int ssidEnd = body.indexOf("\"", ssidStart);
      String ssid = body.substring(ssidStart, ssidEnd);
      
      int passStart = body.indexOf("\"password\":\"") + 12;
      int passEnd = body.indexOf("\"", passStart);
      String password = body.substring(passStart, passEnd);
      
      // Try to connect
      if (connectToWiFi(ssid, password)) {
        saveNetwork(ssid, password);
        request->send(200, "application/json", "{\"success\":true}");
        delay(1000);
        ESP.restart();
      } else {
        request->send(200, "application/json", "{\"success\":false,\"message\":\"Connection failed\"}");
      }
    }
  );
  
  server.begin();
  Serial.println("✅ Web server started");
}

// ============ BUTTON HANDLING ============
void checkConfigButton() {
  static unsigned long pressStart = 0;
  static bool wasPressed = false;
  
  bool isPressed = (digitalRead(CONFIG_BUTTON_PIN) == LOW);
  
  if (isPressed && !wasPressed) {
    pressStart = millis();
    wasPressed = true;
  }
  
  if (!isPressed && wasPressed) {
    unsigned long pressDuration = millis() - pressStart;
    
    if (pressDuration > 5000) {
      Serial.println("\n🔧 Config mode button held - starting setup...");
      startConfigMode();
    }
    
    wasPressed = false;
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📶 WiFi Manager with Captive Portal");
  Serial.println("=====================================\n");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(CONFIG_BUTTON_PIN, INPUT_PULLUP);
  
  // Load saved networks
  loadSavedNetworks();
  
  // Try to connect to saved networks
  if (networkCount > 0) {
    Serial.println("🔌 Trying saved networks...");
    if (tryConnectSavedNetworks()) {
      Serial.println("✅ Connected to saved network!");
      Serial.println("\n💡 Hold BOOT button for 5 seconds to enter config mode\n");
      return;
    }
  }
  
  // No saved networks or connection failed
  Serial.println("⚠️ No connection - starting config mode");
  startConfigMode();
}

// ============ LOOP ============
void loop() {
  if (isConfigMode) {
    dnsServer.processNextRequest();
  } else {
    checkConfigButton();
    
    // Blink LED to show running
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 1000) {
      lastBlink = millis();
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    }
    
    // Check connection
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("⚠️ Connection lost - trying to reconnect...");
      if (!tryConnectSavedNetworks()) {
        Serial.println("❌ Reconnection failed - entering config mode");
        startConfigMode();
      }
    }
  }
}

/*
 * USAGE:
 * 
 * First Time Setup:
 * 1. Power on device
 * 2. Device creates "ESP32-Setup" WiFi network
 * 3. Connect to it (password: 12345678)
 * 4. Browser opens automatically (captive portal)
 * 5. Or manually go to: http://192.168.4.1
 * 6. Select your WiFi network
 * 7. Enter password and connect
 * 8. Device saves and restarts
 * 
 * Changing Networks:
 * 1. Hold BOOT button for 5 seconds
 * 2. Device enters config mode
 * 3. Follow setup steps above
 * 
 * Multiple Networks:
 * - Saves up to 5 networks
 * - Tries each one on startup
 * - Automatic fallback
 * - Perfect for mobile devices
 * 
 * FEATURES:
 * - Captive portal (auto-opens)
 * - Network scanning
 * - Signal strength display
 * - Secure password entry
 * - Multiple network storage
 * - Automatic reconnection
 * - Factory reset via button
 * 
 * APPLICATIONS:
 * - Products for end users
 * - Field deployment
 * - No hardcoded WiFi
 * - Easy setup like commercial IoT
 * - Conference/travel friendly
 * 
 * CUSTOMIZATION:
 * - Change AP_SSID to your product name
 * - Add logo to HTML
 * - Customize colors/theme
 * - Add device-specific config
 * - Integrate with your app
 */
