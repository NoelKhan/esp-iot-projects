/**
 * ESP32-CAM QR Code Scanner
 * Web-based QR and barcode scanner with history
 * Uses JavaScript decoder (quirc not needed on ESP32)
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "ESPAsyncWebServer.h"
#include <memory>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Login for the web page
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";  // At least 8 characters. The web page stays off until you change this

// AI-Thinker ESP32-CAM pins
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define LED_GPIO_NUM       4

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

struct ScanHistory {
  String code;
  String type;
  unsigned long timestamp;
};

#define MAX_HISTORY 50
ScanHistory history[MAX_HISTORY];
int historyCount = 0;
bool flashEnabled = false;
unsigned long totalScans = 0;

// ============ WEB UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>QR Scanner</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <script src="https://cdn.jsdelivr.net/npm/jsqr@1.4.0/dist/jsQR.min.js"></script>
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:Arial,sans-serif;background:#0d1117;color:#c9d1d9;min-height:100vh}
    .container{max-width:900px;margin:0 auto;padding:20px}
    h1{text-align:center;margin-bottom:20px;color:#58a6ff}
    .scanner-area{position:relative;background:#161b22;border-radius:12px;overflow:hidden}
    #video{width:100%;display:block}
    canvas{position:absolute;top:0;left:0;width:100%;height:100%;pointer-events:none}
    .overlay{position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);width:250px;height:250px;border:3px solid #58a6ff;border-radius:10px}
    .overlay::before,.overlay::after{content:'';position:absolute;width:40px;height:40px;border-color:#58a6ff;border-style:solid}
    .overlay::before{top:-3px;left:-3px;border-width:4px 0 0 4px;border-radius:10px 0 0 0}
    .overlay::after{bottom:-3px;right:-3px;border-width:0 4px 4px 0;border-radius:0 0 10px 0}
    .scan-line{position:absolute;top:0;left:10%;width:80%;height:2px;background:linear-gradient(90deg,transparent,#58a6ff,transparent);animation:scan 2s infinite}
    @keyframes scan{0%,100%{top:0}50%{top:100%}}
    .result{padding:20px;margin-top:20px;background:#21262d;border-radius:8px}
    .result.success{border-left:4px solid #3fb950}
    .result-text{font-size:18px;word-break:break-all;font-family:monospace;color:#f0f6fc}
    .result-type{color:#8b949e;font-size:12px;margin-top:5px}
    .controls{display:flex;gap:10px;margin-top:20px;flex-wrap:wrap}
    .btn{flex:1;padding:15px;border:none;border-radius:8px;font-size:14px;font-weight:bold;cursor:pointer;min-width:120px}
    .btn-primary{background:#238636;color:white}
    .btn-secondary{background:#21262d;color:#c9d1d9;border:1px solid #30363d}
    .btn-danger{background:#da3633;color:white}
    .stats{display:grid;grid-template-columns:repeat(3,1fr);gap:15px;margin-top:20px}
    .stat{background:#21262d;padding:15px;border-radius:8px;text-align:center}
    .stat-value{font-size:24px;font-weight:bold;color:#58a6ff}
    .stat-label{font-size:12px;color:#8b949e;margin-top:5px}
    .history{margin-top:20px}
    .history h3{margin-bottom:15px;color:#8b949e}
    .history-item{display:flex;justify-content:space-between;align-items:center;padding:12px 15px;background:#21262d;border-radius:6px;margin-bottom:8px}
    .history-item:hover{background:#30363d}
    .history-code{font-family:monospace;font-size:13px;flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;margin-right:10px}
    .history-time{font-size:11px;color:#8b949e}
    .history-actions{display:flex;gap:5px}
    .icon-btn{width:32px;height:32px;border:none;border-radius:4px;cursor:pointer;background:#30363d;color:#c9d1d9;font-size:14px}
    .icon-btn:hover{background:#484f58}
    .toast{position:fixed;bottom:20px;left:50%;transform:translateX(-50%);background:#238636;color:white;padding:12px 24px;border-radius:8px;display:none;z-index:1000}
    .toast.show{display:block;animation:fadeInOut 2s}
    @keyframes fadeInOut{0%,100%{opacity:0}10%,90%{opacity:1}}
  </style>
</head>
<body>
  <div class="container">
    <h1>📱 QR Code Scanner</h1>
    
    <div class="scanner-area">
      <img id="video" src="/stream.mjpg">
      <canvas id="canvas"></canvas>
      <div class="overlay">
        <div class="scan-line"></div>
      </div>
    </div>
    
    <div id="result" class="result" style="display:none">
      <div class="result-text" id="result-text"></div>
      <div class="result-type" id="result-type"></div>
    </div>
    
    <div class="controls">
      <button class="btn btn-primary" id="scanBtn" onclick="toggleScan()">▶️ Start Scanning</button>
      <button class="btn btn-secondary" onclick="toggleFlash()">💡 Flash</button>
      <button class="btn btn-secondary" onclick="copyResult()">📋 Copy</button>
      <button class="btn btn-danger" onclick="clearHistory()">🗑️ Clear History</button>
    </div>
    
    <div class="stats">
      <div class="stat">
        <div class="stat-value" id="total-scans">0</div>
        <div class="stat-label">Total Scans</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="today-scans">0</div>
        <div class="stat-label">Today</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="history-count">0</div>
        <div class="stat-label">In History</div>
      </div>
    </div>
    
    <div class="history">
      <h3>📜 Scan History</h3>
      <div id="history-list"></div>
    </div>
  </div>
  
  <div class="toast" id="toast">Copied!</div>
  
  <script>
    const CHANGE = { method: 'POST', headers: { 'X-Web-UI': '1' } };  // For requests that change something
    let scanning = false;
    let lastResult = '';
    let canvas, ctx;
    
    window.onload = function() {
      canvas = document.getElementById('canvas');
      ctx = canvas.getContext('2d');
      loadHistory();
      loadStats();
    };
    
    function toggleScan() {
      scanning = !scanning;
      document.getElementById('scanBtn').textContent = scanning ? '⏹️ Stop' : '▶️ Start Scanning';
      if (scanning) startScanning();
    }
    
    function startScanning() {
      if (!scanning) return;
      
      const video = document.getElementById('video');
      canvas.width = video.naturalWidth || 640;
      canvas.height = video.naturalHeight || 480;
      
      // Draw current frame to canvas for QR detection
      ctx.drawImage(video, 0, 0);
      
      try {
        const imageData = ctx.getImageData(0, 0, canvas.width, canvas.height);
        const code = jsQR(imageData.data, imageData.width, imageData.height, {
          inversionAttempts: "dontInvert"
        });
        
        if (code && code.data && code.data !== lastResult) {
          lastResult = code.data;
          showResult(code.data);
          saveToHistory(code.data);
          playBeep();
        }
      } catch(e) {
        console.log('Scan error:', e);
      }
      
      requestAnimationFrame(startScanning);
    }
    
    function showResult(text) {
      document.getElementById('result').style.display = 'block';
      document.getElementById('result').className = 'result success';
      document.getElementById('result-text').textContent = text;
      document.getElementById('result-type').textContent = detectType(text);
    }
    
    function detectType(text) {
      if (text.startsWith('http://') || text.startsWith('https://')) return '🌐 URL';
      if (text.startsWith('mailto:')) return '📧 Email';
      if (text.startsWith('tel:')) return '📞 Phone';
      if (text.startsWith('WIFI:')) return '📶 WiFi Config';
      if (text.startsWith('BEGIN:VCARD')) return '👤 Contact Card';
      if (/^\d{8,14}$/.test(text)) return '🏷️ Barcode';
      return '📝 Text';
    }
    
    function playBeep() {
      const audio = new (window.AudioContext || window.webkitAudioContext)();
      const osc = audio.createOscillator();
      const gain = audio.createGain();
      osc.connect(gain);
      gain.connect(audio.destination);
      osc.frequency.value = 1000;
      gain.gain.value = 0.1;
      osc.start();
      osc.stop(audio.currentTime + 0.1);
    }
    
    async function saveToHistory(code) {
      await fetch('/history', {
        method: 'POST',
        headers: {'Content-Type': 'application/json', 'X-Web-UI': '1'},
        body: JSON.stringify({code: code})
      });
      loadHistory();
      loadStats();
    }
    
    async function loadHistory() {
      try {
        const res = await fetch('/history');
        const data = await res.json();
        const list = document.getElementById('history-list');
        list.innerHTML = '';
        
        data.forEach((item, i) => {
          const div = document.createElement('div');
          div.className = 'history-item';
          div.innerHTML = `
            <span class="history-code">${item.code}</span>
            <span class="history-time">${formatTime(item.timestamp)}</span>
            <div class="history-actions">
              <button class="icon-btn" onclick="copyText('${escapeHtml(item.code)}')">📋</button>
              <button class="icon-btn" onclick="openUrl('${escapeHtml(item.code)}')">🔗</button>
            </div>
          `;
          list.appendChild(div);
        });
        
        document.getElementById('history-count').textContent = data.length;
      } catch(e) {}
    }
    
    async function loadStats() {
      try {
        const res = await fetch('/stats');
        const data = await res.json();
        document.getElementById('total-scans').textContent = data.total;
        document.getElementById('today-scans').textContent = data.today;
      } catch(e) {}
    }
    
    function formatTime(ts) {
      const d = new Date(ts * 1000);
      return d.toLocaleTimeString();
    }
    
    function escapeHtml(text) {
      return text.replace(/'/g, "\\'").replace(/"/g, "&quot;");
    }
    
    function copyText(text) {
      navigator.clipboard.writeText(text);
      showToast('Copied!');
    }
    
    function copyResult() {
      const text = document.getElementById('result-text').textContent;
      if (text) {
        navigator.clipboard.writeText(text);
        showToast('Copied!');
      }
    }
    
    function openUrl(text) {
      if (text.startsWith('http')) window.open(text, '_blank');
      else if (text.startsWith('mailto:') || text.startsWith('tel:')) window.location = text;
      else showToast('Not a URL');
    }
    
    async function toggleFlash() {
      await fetch('/flash', CHANGE);
    }
    
    async function clearHistory() {
      if (confirm('Clear all scan history?')) {
        await fetch('/history', {method: 'DELETE', headers: {'X-Web-UI': '1'}});
        loadHistory();
      }
    }
    
    function showToast(msg) {
      const toast = document.getElementById('toast');
      toast.textContent = msg;
      toast.classList.add('show');
      setTimeout(() => toast.classList.remove('show'), 2000);
    }
  </script>
</body>
</html>
)rawliteral";

// ============ CAMERA INIT ============
bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST;
  
  // Use VGA for faster processing
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 10;
  config.fb_count = 2;
  
  if (psramFound()) {
    config.fb_location = CAMERA_FB_IN_PSRAM;
  }
  
  return esp_camera_init(&config) == ESP_OK;
}

// ============ PICTURES ============
// A copy of the current picture. The camera gets its own memory back at once, because sending takes longer
struct Photo {
  std::shared_ptr<uint8_t> data;
  size_t len = 0;
};

Photo grabPhoto() {
  Photo photo;
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return photo;
  
  uint8_t *copy = (uint8_t *)(psramFound() ? ps_malloc(fb->len) : malloc(fb->len));
  if (copy) {
    memcpy(copy, fb->buf, fb->len);
    photo.data = std::shared_ptr<uint8_t>(copy, free);
    photo.len = fb->len;
  }
  esp_camera_fb_return(fb);
  return photo;
}

// Sends pictures one after the other until the viewer leaves. The server asks for a few KB at a time, so a picture goes
// out in many pieces
struct VideoStream {
  Photo photo;
  String header;
  size_t sent = 0;  // Of the header and the picture together
};

void sendStream(AsyncWebServerRequest *request) {
  auto stream = std::make_shared<VideoStream>();
  request->send(request->beginChunkedResponse("multipart/x-mixed-replace; boundary=frame",
    [stream](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
      if (stream->sent == stream->header.length() + stream->photo.len) {
        stream->photo = Photo();  // Free the last picture before taking the next one
        stream->header = "";
        stream->sent = 0;
        stream->photo = grabPhoto();
        if (!stream->photo.data) return RESPONSE_TRY_AGAIN;
        stream->header = "\r\n--frame\r\nContent-Type: image/jpeg\r\nContent-Length: " + String(stream->photo.len) + "\r\n\r\n";
      }
      
      size_t headerLen = stream->header.length();
      size_t n;
      if (stream->sent < headerLen) {
        n = min(maxLen, headerLen - stream->sent);
        memcpy(buffer, stream->header.c_str() + stream->sent, n);
      } else {
        size_t from = stream->sent - headerLen;
        n = min(maxLen, stream->photo.len - from);
        memcpy(buffer, stream->photo.data.get() + from, n);
      }
      stream->sent += n;
      return n;
    }));
}

// ============ API HANDLERS ============
void handleHistoryGet(AsyncWebServerRequest *request) {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  
  for (int i = historyCount - 1; i >= 0 && i >= historyCount - 20; i--) {
    JsonObject obj = arr.add<JsonObject>();
    obj["code"] = history[i].code;
    obj["type"] = history[i].type;
    obj["timestamp"] = history[i].timestamp;
  }
  
  String response;
  serializeJson(doc, response);
  request->send(200, "application/json", response);
}

void handleHistoryPost(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  JsonDocument doc;
  deserializeJson(doc, data, len);
  
  String code = doc["code"].as<String>();
  if (code.length() > 0) {
    if (historyCount < MAX_HISTORY) {
      history[historyCount].code = code;
      history[historyCount].timestamp = millis() / 1000;
      historyCount++;
    }
    totalScans++;
    Serial.printf("📱 Scanned: %s\n", code.c_str());
  }
  
  request->send(200, "application/json", "{\"ok\":true}");
}

void handleHistoryDelete(AsyncWebServerRequest *request) {
  historyCount = 0;
  request->send(200, "application/json", "{\"ok\":true}");
}

void handleStats(AsyncWebServerRequest *request) {
  String json = "{\"total\":" + String(totalScans) + ",\"today\":" + String(historyCount) + "}";
  request->send(200, "application/json", json);
}

void handleFlash(AsyncWebServerRequest *request) {
  flashEnabled = !flashEnabled;
  digitalWrite(LED_GPIO_NUM, flashEnabled ? HIGH : LOW);
  request->send(200, "text/plain", flashEnabled ? "on" : "off");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📱 ESP32-CAM QR Scanner");
  Serial.println("========================");
  
  pinMode(LED_GPIO_NUM, OUTPUT);
  digitalWrite(LED_GPIO_NUM, LOW);
  
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📶 Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ IP: %s\n", WiFi.localIP().toString().c_str());
  
  server.addMiddleware(checkLogin);
  
  // Routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  server.on("/stream.mjpg", HTTP_GET, sendStream);
  server.on("/history", HTTP_GET, handleHistoryGet);
  server.on("/history", HTTP_DELETE, handleHistoryDelete);
  server.on("/stats", HTTP_GET, handleStats);
  server.on("/flash", HTTP_POST, handleFlash);
  
  server.onRequestBody([](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    if (request->url() == "/history" && request->method() == HTTP_POST && whyRefused(request) == 0) {
      handleHistoryPost(request, data, len, index, total);
    }
  });
  
  server.begin();
  
  Serial.println("\n🌐 Web UI: http://" + WiFi.localIP().toString());
  Serial.println("📷 Point camera at QR codes to scan!");
}

void loop() {
  delay(1);
}
