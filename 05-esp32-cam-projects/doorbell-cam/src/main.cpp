/**
 * ESP32-CAM Video Doorbell
 * Button press triggers photo capture & notification
 * Live stream access from anywhere
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "ESPAsyncWebServer.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <atomic>
#include <memory>
#include <mutex>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Notification webhook (IFTTT, Pushover, etc.)
const char* WEBHOOK_URL = "YOUR_WEBHOOK_URL";

// GPIO pins
#define BUTTON_PIN        12   // Doorbell button (GPIO12)
#define LED_GPIO_NUM       4   // Flash LED
#define BUZZER_PIN        15   // Optional buzzer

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

// ============ GLOBALS ============
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

volatile bool buttonPressed = false;

// The web server only asks. loop() takes the photo and sends the message, because that can take seconds.
std::atomic<bool> ringRequested(false);
std::atomic<bool> captureRequested(false);
std::mutex dataMutex;  // For lastRingTime and recentCaptures, which loop() and the web server share

unsigned long lastRing = 0;
const unsigned long RING_COOLDOWN = 5000;

int totalRings = 0;
String lastRingTime = "Never";

// Recent captures circular buffer
// Copies, because the camera driver only has two frame buffers
#define MAX_CAPTURES 5
struct Photo {
  std::shared_ptr<uint8_t> data;
  size_t len = 0;
};
Photo recentCaptures[MAX_CAPTURES];
int captureIndex = 0;

// ============ WEB UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32-CAM Doorbell</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:Arial,sans-serif;background:linear-gradient(135deg,#1a1a2e,#16213e);color:white;min-height:100vh}
    .container{max-width:600px;margin:0 auto;padding:20px}
    h1{text-align:center;margin-bottom:10px}
    .subtitle{text-align:center;color:#888;margin-bottom:20px}
    .video-container{background:#000;border-radius:16px;overflow:hidden;margin-bottom:20px;position:relative}
    #stream{width:100%;display:block}
    .live-badge{position:absolute;top:15px;left:15px;background:#ff4757;padding:5px 12px;border-radius:20px;font-size:12px;font-weight:bold;animation:pulse 2s infinite}
    @keyframes pulse{0%,100%{opacity:1}50%{opacity:0.7}}
    .status-card{background:rgba(255,255,255,0.1);border-radius:12px;padding:20px;margin-bottom:20px}
    .status-row{display:flex;justify-content:space-between;padding:10px 0;border-bottom:1px solid rgba(255,255,255,0.1)}
    .status-row:last-child{border:none}
    .status-label{color:#888}
    .status-value{font-weight:bold}
    .status-value.online{color:#2ed573}
    .ring-alert{background:#ff4757;color:white;padding:20px;border-radius:12px;text-align:center;margin-bottom:20px;display:none;animation:shake 0.5s}
    .ring-alert.active{display:block}
    @keyframes shake{0%,100%{transform:translateX(0)}25%{transform:translateX(-5px)}75%{transform:translateX(5px)}}
    .ring-alert h2{font-size:24px;margin-bottom:5px}
    .btn{width:100%;padding:15px;border:none;border-radius:10px;font-size:16px;font-weight:bold;cursor:pointer;margin:5px 0}
    .btn-primary{background:#4d96ff;color:white}
    .btn-success{background:#2ed573;color:white}
    .captures{display:grid;grid-template-columns:repeat(5,1fr);gap:10px;margin-top:20px}
    .capture-thumb{width:100%;aspect-ratio:4/3;object-fit:cover;border-radius:6px;cursor:pointer}
    .modal{display:none;position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.9);z-index:100;justify-content:center;align-items:center}
    .modal.active{display:flex}
    .modal img{max-width:90%;max-height:90%}
    .close-btn{position:absolute;top:20px;right:20px;font-size:30px;cursor:pointer}
  </style>
</head>
<body>
  <div class="container">
    <h1>🔔 Smart Doorbell</h1>
    <p class="subtitle">ESP32-CAM Video Doorbell</p>
    
    <div class="ring-alert" id="ring-alert">
      <h2>🔔 DOORBELL RINGING!</h2>
      <p>Someone is at the door</p>
    </div>
    
    <div class="video-container">
      <div class="live-badge">🔴 LIVE</div>
      <img id="stream" src="/stream">
    </div>
    
    <div class="status-card">
      <div class="status-row">
        <span class="status-label">Status</span>
        <span class="status-value online" id="status">● Online</span>
      </div>
      <div class="status-row">
        <span class="status-label">Total Rings</span>
        <span class="status-value" id="total-rings">0</span>
      </div>
      <div class="status-row">
        <span class="status-label">Last Ring</span>
        <span class="status-value" id="last-ring">Never</span>
      </div>
      <div class="status-row">
        <span class="status-label">WiFi Signal</span>
        <span class="status-value" id="wifi-signal">--</span>
      </div>
    </div>
    
    <button class="btn btn-primary" onclick="testRing()">🔔 Test Doorbell</button>
    <button class="btn btn-success" onclick="capturePhoto()">📸 Capture Now</button>
    
    <h3 style="margin-top:20px">Recent Visitors</h3>
    <div class="captures" id="captures">
      <p style="color:#888;grid-column:1/-1">No captures yet</p>
    </div>
  </div>
  
  <div class="modal" id="modal" onclick="this.classList.remove('active')">
    <span class="close-btn">&times;</span>
    <img id="modal-img" src="">
  </div>
  
  <script>
    let ws;
    
    function connect() {
      ws = new WebSocket('ws://' + location.host + '/ws');
      ws.onopen = loadCaptures;  // Photos taken while the page was not connected
      ws.onclose = () => setTimeout(connect, 2000);
      ws.onmessage = onMessage;
    }
    
    function onMessage(event) {
      const data = JSON.parse(event.data);
      
      if (data.type === 'ring') {
        showRingAlert();
        loadCaptures();
      } else if (data.type === 'captured') {
        loadCaptures();
      } else if (data.type === 'status') {
        document.getElementById('total-rings').textContent = data.totalRings;
        document.getElementById('last-ring').textContent = data.lastRing;
        document.getElementById('wifi-signal').textContent = data.rssi + ' dBm';
      }
    }
    
    function showRingAlert() {
      const alert = document.getElementById('ring-alert');
      alert.classList.add('active');
      
      // Play sound
      const audio = new Audio('data:audio/wav;base64,UklGRl9vT19XQVZFZm10IBAAAAABAAEAQB8AAEAfAAABAAgAZGF0YU...');
      audio.play().catch(() => {});
      
      setTimeout(() => alert.classList.remove('active'), 5000);
    }
    
    function testRing() {
      fetch('/api/test-ring');
    }
    
    function capturePhoto() {
      fetch('/api/capture');  // The board sends 'captured' when the photo is ready
    }
    
    function loadCaptures() {
      fetch('/api/captures')
        .then(r => r.json())
        .then(data => {
          const container = document.getElementById('captures');
          if (data.captures.length === 0) {
            container.innerHTML = '<p style="color:#888;grid-column:1/-1">No captures yet</p>';
            return;
          }
          container.innerHTML = data.captures.map((c, i) => 
            `<img class="capture-thumb" src="/capture/${i}" onclick="openModal(${i})">`
          ).join('');
        });
    }
    
    function openModal(idx) {
      document.getElementById('modal-img').src = '/capture/' + idx;
      document.getElementById('modal').classList.add('active');
    }
    
    // Initial load
    loadCaptures();
    connect();
    
    // Poll status
    setInterval(() => {
      if (ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify({type: 'status'}));
    }, 5000);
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
  
  if (psramFound()) {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }
  
  return esp_camera_init(&config) == ESP_OK;
}

// ============ CAPTURE PHOTO ============
// Copy the current frame and give the buffer back to the camera driver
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

// The lambda keeps the photo alive until the whole response has been sent
void sendPhoto(AsyncWebServerRequest *request, Photo photo) {
  if (!photo.data) {
    request->send(404);
    return;
  }
  request->send(request->beginResponse("image/jpeg", photo.len,
    [photo](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
      size_t n = min(maxLen, photo.len - index);
      memcpy(buffer, photo.data.get() + index, n);
      return n;
    }));
}

void captureVisitor() {
  // Flash on
  digitalWrite(LED_GPIO_NUM, HIGH);
  delay(100);
  
  Photo photo = grabPhoto();
  
  // Flash off
  digitalWrite(LED_GPIO_NUM, LOW);
  
  if (!photo.data) return;
  
  // Replaces (and frees) the oldest capture
  {
    std::lock_guard<std::mutex> lock(dataMutex);
    recentCaptures[captureIndex] = photo;
    captureIndex = (captureIndex + 1) % MAX_CAPTURES;
  }
  
  Serial.println("📸 Visitor captured!");
}

// ============ SEND NOTIFICATION ============
void sendNotification() {
  if (strlen(WEBHOOK_URL) < 10) return;
  
  HTTPClient http;
  http.begin(WEBHOOK_URL);
  http.addHeader("Content-Type", "application/json");
  
  String payload = "{\"event\":\"doorbell\",\"time\":\"" + String(millis()/1000) + "\"}";
  http.POST(payload);
  http.end();
  
  Serial.println("📤 Notification sent");
}

// ============ HANDLE DOORBELL RING ============
void handleDoorbellRing() {
  unsigned long now = millis();
  if (now - lastRing < RING_COOLDOWN) return;
  
  lastRing = now;
  totalRings++;
  
  // Update last ring time
  String ringTime;
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    char buf[32];
    strftime(buf, sizeof(buf), "%H:%M:%S", &timeinfo);
    ringTime = String(buf);
  } else {
    ringTime = String(now / 1000) + "s after start";
  }
  {
    std::lock_guard<std::mutex> lock(dataMutex);
    lastRingTime = ringTime;
  }
  
  Serial.println("🔔 DOORBELL RING!");
  
  // Capture photo
  captureVisitor();
  
  // Broadcast to websocket clients
  StaticJsonDocument<128> doc;
  doc["type"] = "ring";
  doc["time"] = ringTime;
  String json;
  serializeJson(doc, json);
  ws.textAll(json);
  
  // Send push notification
  sendNotification();
}

// ============ BUTTON ISR ============
void IRAM_ATTR buttonISR() {
  buttonPressed = true;
}

// ============ WEBSOCKET HANDLER ============
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    StaticJsonDocument<64> doc;
    deserializeJson(doc, data, len);
    
    if (doc["type"] == "status") {
      StaticJsonDocument<128> resp;
      resp["type"] = "status";
      resp["totalRings"] = totalRings;
      {
        std::lock_guard<std::mutex> lock(dataMutex);
        resp["lastRing"] = lastRingTime;
      }
      resp["rssi"] = WiFi.RSSI();
      
      String json;
      serializeJson(resp, json);
      client->text(json);
    }
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔔 ESP32-CAM Video Doorbell");
  Serial.println("============================");
  
  pinMode(LED_GPIO_NUM, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  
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
  
  configTime(0, 0, "pool.ntp.org");
  
  // Setup button interrupt
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);
  
  // WebSocket
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  // Routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  server.on("/stream", HTTP_GET, [](AsyncWebServerRequest *request) {
    // One still per request, not a video stream
    sendPhoto(request, grabPhoto());
  });
  
  server.on("/api/test-ring", HTTP_GET, [](AsyncWebServerRequest *request) {
    ringRequested = true;
    request->send(202);
  });
  
  server.on("/api/capture", HTTP_GET, [](AsyncWebServerRequest *request) {
    captureRequested = true;
    request->send(202);
  });
  
  server.on("/api/captures", HTTP_GET, [](AsyncWebServerRequest *request) {
    String json = "{\"captures\":[";
    int count = 0;
    {
      std::lock_guard<std::mutex> lock(dataMutex);
      for (int i = 0; i < MAX_CAPTURES; i++) {
        if (recentCaptures[i].data) count++;
      }
    }
    for (int i = 0; i < count; i++) {
      if (i > 0) json += ",";
      json += String(i);
    }
    json += "]}";
    request->send(200, "application/json", json);
  });
  
  // Serve captures
  server.on("^\\/capture\\/(\\d+)$", HTTP_GET, [](AsyncWebServerRequest *request) {
    int idx = request->pathArg(0).toInt();
    if (idx >= 0 && idx < MAX_CAPTURES) {
      Photo photo;
      {
        std::lock_guard<std::mutex> lock(dataMutex);
        photo = recentCaptures[idx];
      }
      sendPhoto(request, photo);
    } else {
      request->send(404);
    }
  });
  
  server.begin();
  
  Serial.println("\n🌐 Doorbell UI: http://" + WiFi.localIP().toString());
  Serial.printf("🔘 Button on GPIO%d\n", BUTTON_PIN);
}

void loop() {
  // Button on the door or on the page
  bool ring = ringRequested.exchange(false);
  if (buttonPressed) {
    buttonPressed = false;
    ring = true;
  }
  if (ring) handleDoorbellRing();
  
  if (captureRequested.exchange(false)) {
    captureVisitor();
    ws.textAll("{\"type\":\"captured\"}");
  }
  
  ws.cleanupClients();
  delay(10);
}
