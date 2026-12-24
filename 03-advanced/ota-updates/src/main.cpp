/**
 * Over-The-Air (OTA) Updates
 * Update ESP32 firmware wirelessly
 * Web interface + Arduino IDE OTA
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
  #include <Update.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoOTA.h>
#include <atomic>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* OTA_HOSTNAME = "esp32-ota";
const char* OTA_USER = "admin";
const char* OTA_PASSWORD = "changeme";  // At least 8 characters. Updates stay off until you change this

#define LED_PIN 2

// ============ VERSION INFO ============
const char* FIRMWARE_VERSION = "1.0.0";
const char* BUILD_DATE = __DATE__ " " __TIME__;

// ============ GLOBALS ============
AsyncWebServer server(80);
std::atomic<bool> restartRequested(false);  // Set by the web server, carried out by loop()

// ============ ACCESS ============
bool passwordIsSet() {
  return strcmp(OTA_PASSWORD, "changeme") != 0 && strlen(OTA_PASSWORD) >= 8;
}

// Returns 0 if the request may go on, otherwise the HTTP code to refuse it with.
// Requests that change something also need the X-OTA header. Another website cannot add it, so it cannot use a
// login that the browser remembers.
int whyRefused(AsyncWebServerRequest *request, bool changesSomething) {
  if (!passwordIsSet()) return 403;
  if (!request->authenticate(OTA_USER, OTA_PASSWORD)) return 401;
  if (changesSomething && !request->hasHeader("X-OTA")) return 403;
  return 0;
}

// Answers a refused request. Returns false if the request may go on.
bool refuse(AsyncWebServerRequest *request, bool changesSomething) {
  int code = whyRefused(request, changesSomething);
  if (code == 401) {
    request->requestAuthentication();
  } else if (code != 0) {
    request->send(code, "text/plain", passwordIsSet() ? "Use the web page for this."
        : "Updates are off. Set your own OTA_PASSWORD (8 characters or more) in src/main.cpp and upload over USB.");
  }
  return code != 0;
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>OTA Update</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0a0a0a; color: white; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 20px auto; padding: 20px; }
    .card { background: #1a1a1a; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .info-row { display: flex; justify-content: space-between; padding: 10px 0; border-bottom: 1px solid #333; }
    .btn { padding: 15px 30px; background: #667eea; border: none; border-radius: 10px; color: white; cursor: pointer; font-size: 16px; width: 100%; margin: 10px 0; }
    .btn:hover { background: #5568d3; }
    #progress-container { display: none; margin-top: 20px; }
    .progress-bar { width: 100%; height: 30px; background: #333; border-radius: 10px; overflow: hidden; }
    .progress-fill { height: 100%; background: linear-gradient(90deg, #667eea, #764ba2); transition: width 0.3s; }
    .status { padding: 10px; margin: 10px 0; border-radius: 5px; }
    .success { background: #10b981; }
    .error { background: #ef4444; }
    .warning { background: #f59e0b; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🔄 OTA Update Manager</h1>
  </div>
  <div class="container">
    <div class="card">
      <h3>Current Firmware</h3>
      <div class="info-row"><span>Version:</span><span id="version">-</span></div>
      <div class="info-row"><span>Build Date:</span><span id="build">-</span></div>
      <div class="info-row"><span>Uptime:</span><span id="uptime">-</span></div>
      <div class="info-row"><span>Free Heap:</span><span id="heap">-</span></div>
      <div class="info-row"><span>Chip ID:</span><span id="chip">-</span></div>
    </div>
    
    <div class="card">
      <h3>Upload New Firmware</h3>
      <p style="color: #999; margin: 10px 0;">Select .bin file from PlatformIO build</p>
      <input type="file" id="file" accept=".bin" style="display: none;">
      <button class="btn" onclick="document.getElementById('file').click()">📁 Choose File</button>
      <button class="btn" id="upload-btn" onclick="uploadFirmware()" disabled>📤 Upload & Update</button>
      
      <div id="progress-container">
        <div class="progress-bar">
          <div class="progress-fill" id="progress"></div>
        </div>
        <p style="text-align: center; margin-top: 10px;" id="progress-text">0%</p>
      </div>
      
      <div id="status"></div>
    </div>
    
    <div class="card">
      <h3>Quick Actions</h3>
      <button class="btn" onclick="reboot()">🔄 Reboot Device</button>
      <button class="btn" onclick="location.reload()">♻️ Refresh Page</button>
    </div>
  </div>
  
  <script>
    let selectedFile = null;
    
    // Load device info
    fetch('/api/info').then(r => r.json()).then(data => {
      document.getElementById('version').textContent = data.version;
      document.getElementById('build').textContent = data.build;
      document.getElementById('uptime').textContent = data.uptime;
      document.getElementById('heap').textContent = data.heap;
      document.getElementById('chip').textContent = data.chip;
    });
    
    // File selection
    document.getElementById('file').onchange = function(e) {
      selectedFile = e.target.files[0];
      if (selectedFile) {
        document.getElementById('upload-btn').disabled = false;
        document.getElementById('upload-btn').textContent = '📤 Upload: ' + selectedFile.name;
      }
    };
    
    // Upload firmware
    function uploadFirmware() {
      if (!selectedFile) return;
      
      document.getElementById('progress-container').style.display = 'block';
      document.getElementById('upload-btn').disabled = true;
      
      const formData = new FormData();
      formData.append('firmware', selectedFile);
      
      const xhr = new XMLHttpRequest();
      
      xhr.upload.onprogress = function(e) {
        if (e.lengthComputable) {
          const percent = (e.loaded / e.total * 100).toFixed(0);
          document.getElementById('progress').style.width = percent + '%';
          document.getElementById('progress-text').textContent = percent + '%';
        }
      };
      
      xhr.onload = function() {
        if (xhr.status === 200) {
          showStatus('✅ Update successful! Rebooting...', 'success');
          setTimeout(() => location.reload(), 5000);
        } else {
          showStatus('❌ Update failed: ' + xhr.responseText, 'error');
          document.getElementById('upload-btn').disabled = false;
        }
      };
      
      xhr.onerror = function() {
        showStatus('❌ Upload failed', 'error');
        document.getElementById('upload-btn').disabled = false;
      };
      
      xhr.open('POST', '/update');
      xhr.setRequestHeader('X-OTA', '1');
      xhr.send(formData);
    }
    
    function reboot() {
      if (confirm('Reboot device?')) {
        showStatus('🔄 Rebooting...', 'warning');
        fetch('/api/reboot', { method: 'POST', headers: { 'X-OTA': '1' } }).then(r => {
          if (!r.ok) throw new Error();
          setTimeout(() => location.reload(), 5000);
        }).catch(() => showStatus('❌ Reboot failed', 'error'));
      }
    }
    
    function showStatus(message, type) {
      const status = document.getElementById('status');
      status.innerHTML = '<div class="status ' + type + '">' + message + '</div>';
    }
  </script>
</body>
</html>
)rawliteral";

// ============ OTA HANDLERS ============
void setupArduinoOTA() {
  if (!passwordIsSet()) {
    Serial.println("⚠️ Updates are off: set your own OTA_PASSWORD (8 characters or more)");
    return;
  }
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  
  ArduinoOTA.onStart([]() {
    String type = (ArduinoOTA.getCommand() == U_FLASH) ? "sketch" : "filesystem";
    Serial.println("🔄 OTA Update Start: " + type);
  });
  
  ArduinoOTA.onEnd([]() {
    Serial.println("\n✅ OTA Update Complete!");
  });
  
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 500) {
      Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
      lastPrint = millis();
    }
  });
  
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("❌ OTA Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR) Serial.println("End Failed");
  });
  
  ArduinoOTA.begin();
  Serial.println("✅ Arduino OTA enabled");
}

// ============ WEB SERVER ============
AsyncWebServerRequest *uploader = nullptr;  // The request that is sending firmware now
bool uploadDone = false;

// Forgets the current upload, so that nothing more of it is written
void dropUpload() {
  uploader = nullptr;
  if (!Update.isRunning()) return;  // Update already stopped by itself
  #ifdef ESP32
    Update.abort();
  #else
    Update.end();
  #endif
}

void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
  if (index == 0 && uploader == nullptr && len > 0) {
    if (whyRefused(request, true) != 0) return;  // Answered when the request is complete
    if (!Update.begin((ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000)) {
      Update.printError(Serial);
      return;
    }
    Serial.printf("📤 Update Start: %s\n", filename.c_str());
    uploader = request;
    uploadDone = false;
    request->onDisconnect([request]() {
      if (uploader != request) return;
      if (uploadDone) {
        uploader = nullptr;
        return;
      }
      Serial.println("❌ Upload broke off");
      dropUpload();
    });
  }
  if (request != uploader || uploadDone) return;
  
  if (Update.write(data, len) != len) {
    Update.printError(Serial);
    dropUpload();
    return;
  }
  if (final) {
    uploadDone = Update.end(true);
    if (uploadDone) {
      Serial.printf("✅ Update Success: %u bytes\n", (unsigned)(index + len));
    } else {
      Update.printError(Serial);
      dropUpload();
    }
  }
}

void setupWebServer() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    if (refuse(request, false)) return;
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/info", HTTP_GET, [](AsyncWebServerRequest *request){
    if (refuse(request, false)) return;
    String json = "{";
    json += "\"version\":\"" + String(FIRMWARE_VERSION) + "\",";
    json += "\"build\":\"" + String(BUILD_DATE) + "\",";
    json += "\"uptime\":\"" + String(millis() / 1000) + "s\",";
    json += "\"heap\":\"" + String(ESP.getFreeHeap() / 1024) + " KB\",";
    json += "\"chip\":\"" + String((uint32_t)ESP.getEfuseMac(), HEX) + "\"";
    json += "}";
    request->send(200, "application/json", json);
  });
  
  server.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest *request){
    if (refuse(request, true)) return;
    request->send(200, "text/plain", "Rebooting...");
    restartRequested = true;
  });
  
  server.on("/update", HTTP_POST, [](AsyncWebServerRequest *request){
    if (refuse(request, true)) return;
    if (request != uploader || !uploadDone) {
      request->send(500, "text/plain", "Nothing was installed. Serial Monitor may say why.");
      return;
    }
    request->send(200, "text/plain", "OK");
    restartRequested = true;
  }, handleUpload);
  
  server.begin();
  Serial.println("✅ Web server started");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔄 OTA Updates System");
  Serial.println("======================");
  Serial.println("Version: " + String(FIRMWARE_VERSION));
  Serial.println("Build: " + String(BUILD_DATE));
  Serial.println();
  
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  }
  
  digitalWrite(LED_PIN, LOW);
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup OTA
  setupArduinoOTA();
  setupWebServer();
  
  Serial.println("\n📱 Web Interface: http://" + WiFi.localIP().toString());
  Serial.println("🔧 Arduino OTA: " + String(OTA_HOSTNAME) + ".local");
  if (passwordIsSet()) Serial.println("✅ Ready for OTA updates!\n");
}

// ============ LOOP ============
void loop() {
  if (passwordIsSet()) ArduinoOTA.handle();
  
  if (restartRequested) {
    delay(1000);  // Time for the answer to reach the browser
    ESP.restart();
  }
  
  // Blink LED to show running
  static unsigned long lastBlink = 0;
  if (millis() - lastBlink > 2000) {
    lastBlink = millis();
    digitalWrite(LED_PIN, HIGH);
    delay(50);
    digitalWrite(LED_PIN, LOW);
  }
}

/*
 * OTA UPDATE METHODS:
 * 
 * 1. WEB INTERFACE (Recommended):
 *    - Open http://[ESP_IP]/ in browser, log in with OTA_USER and OTA_PASSWORD
 *    - Click "Choose File"
 *    - Select .bin file from:
 *      .pio/build/esp32/firmware.bin
 *    - Click "Upload & Update"
 *    - Wait for update and reboot
 * 
 * 2. ARDUINO IDE OTA:
 *    - Tools → Port → [OTA_HOSTNAME] at [IP]
 *    - Tools → Upload
 *    - Enter OTA password if prompted
 * 
 * 3. PLATFORMIO OTA:
 *    - Add to platformio.ini:
 *      upload_protocol = espota
 *      upload_port = [ESP_IP]
 *      upload_flags = --auth=[OTA_PASSWORD]
 *    - Run: pio run -t upload
 * 
 * BUILDING FIRMWARE:
 *    - PlatformIO: pio run
 *    - Arduino IDE: Sketch → Export Binary
 *    - Firmware at: .pio/build/[env]/firmware.bin
 * 
 * SECURITY:
 *    - Change OTA_PASSWORD!
 *    - Use strong passwords in production
 *    - Consider HTTPS for web interface
 *    - Validate firmware signatures
 * 
 * TROUBLESHOOTING:
 *    - Check firewall (port 3232 for Arduino OTA)
 *    - Ensure ESP and computer on same network
 *    - Check free space: ESP.getFreeSketchSpace()
 *    - Verify firmware.bin is correct architecture
 * 
 * VERSION MANAGEMENT:
 *    - Update FIRMWARE_VERSION after changes
 *    - Keep changelog in comments
 *    - Test updates on dev device first
 *    - Always backup working firmware
 * 
 * BEST PRACTICES:
 *    - Test firmware thoroughly before OTA
 *    - Keep OTA code in all firmware versions
 *    - Implement rollback mechanism
 *    - Monitor update success rate
 *    - Use staged rollouts for production
 */
