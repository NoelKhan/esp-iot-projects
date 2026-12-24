/**
 * ESP32-CAM RTSP Streaming Server
 * Professional video streaming compatible with VLC, OBS, NVR
 * Multiple resolution support
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "ESPAsyncWebServer.h"
#include <memory>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Login for the web page
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";  // At least 8 characters. The web page stays off until you change this

#define STREAM_PORT 80
#define RTSP_PORT 554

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
AsyncWebServer server(STREAM_PORT);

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

// Runs before every page.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}
WiFiServer rtspServer(RTSP_PORT);

int streamClients = 0;
unsigned long frameCount = 0;
unsigned long lastFpsCalc = 0;
float currentFps = 0;

// Frame sizes
typedef struct {
  const char* name;
  framesize_t size;
  int width;
  int height;
} Resolution;

Resolution resolutions[] = {
  {"UXGA", FRAMESIZE_UXGA, 1600, 1200},
  {"SXGA", FRAMESIZE_SXGA, 1280, 1024},
  {"HD", FRAMESIZE_HD, 1280, 720},
  {"XGA", FRAMESIZE_XGA, 1024, 768},
  {"SVGA", FRAMESIZE_SVGA, 800, 600},
  {"VGA", FRAMESIZE_VGA, 640, 480},
  {"CIF", FRAMESIZE_CIF, 400, 296},
  {"QVGA", FRAMESIZE_QVGA, 320, 240}
};
int currentRes = 4;  // SVGA default

// ============ WEB UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32-CAM Stream</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:Arial,sans-serif;background:#0a0a0a;color:white;min-height:100vh}
    .container{max-width:1200px;margin:0 auto;padding:20px}
    h1{text-align:center;margin-bottom:20px}
    .video-container{background:#000;border-radius:8px;overflow:hidden;position:relative}
    #stream{width:100%;display:block}
    .overlay{position:absolute;top:0;left:0;right:0;padding:15px;background:linear-gradient(to bottom,rgba(0,0,0,0.7),transparent);display:flex;justify-content:space-between}
    .badge{background:rgba(255,255,255,0.2);padding:5px 10px;border-radius:4px;font-size:12px}
    .badge.live{background:#ff4757}
    .controls{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px;margin-top:20px}
    .card{background:#1a1a1a;padding:20px;border-radius:8px}
    .card h3{margin-bottom:15px;font-size:14px;color:#888;text-transform:uppercase}
    select,input{width:100%;padding:10px;border-radius:6px;border:none;background:#2a2a2a;color:white;margin:5px 0}
    .btn{padding:12px 20px;border:none;border-radius:6px;cursor:pointer;font-weight:bold}
    .btn-primary{background:#4d96ff;color:white}
    .url-box{background:#2a2a2a;padding:15px;border-radius:6px;margin:10px 0;font-family:monospace;font-size:12px;word-break:break-all}
    .url-box .label{color:#888;font-size:10px;margin-bottom:5px}
    .stats{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-top:20px}
    .stat{text-align:center;padding:15px;background:#1a1a1a;border-radius:8px}
    .stat-value{font-size:24px;font-weight:bold;color:#4d96ff}
    .stat-label{font-size:11px;color:#888;margin-top:5px}
  </style>
</head>
<body>
  <div class="container">
    <h1>📡 ESP32-CAM Streaming Server</h1>
    
    <div class="video-container">
      <div class="overlay">
        <span class="badge live">● LIVE</span>
        <span class="badge" id="res-badge">800x600</span>
        <span class="badge" id="fps-badge">-- FPS</span>
      </div>
      <img id="stream" src="/stream.mjpg">
    </div>
    
    <div class="stats">
      <div class="stat">
        <div class="stat-value" id="clients">0</div>
        <div class="stat-label">Viewers</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="fps">--</div>
        <div class="stat-label">FPS</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="uptime">--</div>
        <div class="stat-label">Uptime</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="rssi">--</div>
        <div class="stat-label">WiFi dBm</div>
      </div>
    </div>
    
    <div class="controls">
      <div class="card">
        <h3>Stream URLs</h3>
        <div class="url-box">
          <div class="label">MJPEG Stream (VLC, Browser)</div>
          <div id="mjpeg-url">http://--/stream.mjpg</div>
        </div>
        <div class="url-box">
          <div class="label">Single Frame</div>
          <div id="capture-url">http://--/capture.jpg</div>
        </div>
        <button class="btn btn-primary" onclick="copyUrl()">📋 Copy Stream URL</button>
      </div>
      
      <div class="card">
        <h3>Resolution</h3>
        <select id="resolution" onchange="setResolution(this.value)">
          <option value="0">UXGA (1600x1200)</option>
          <option value="1">SXGA (1280x1024)</option>
          <option value="2">HD (1280x720)</option>
          <option value="3">XGA (1024x768)</option>
          <option value="4" selected>SVGA (800x600)</option>
          <option value="5">VGA (640x480)</option>
          <option value="6">CIF (400x296)</option>
          <option value="7">QVGA (320x240)</option>
        </select>
        
        <h3 style="margin-top:20px">Quality</h3>
        <input type="range" id="quality" min="10" max="63" value="12" onchange="setQuality(this.value)">
        <div style="text-align:center;color:#888">Quality: <span id="quality-val">12</span></div>
      </div>
    </div>
  </div>
  
  <script>
    const CHANGE = { method: 'POST', headers: { 'X-Web-UI': '1' } };  // For requests that change something
    const host = location.host;
    document.getElementById('mjpeg-url').textContent = 'http://' + host + '/stream.mjpg';
    document.getElementById('capture-url').textContent = 'http://' + host + '/capture.jpg';
    
    function setResolution(idx) {
      fetch('/control?resolution=' + idx, CHANGE);
    }
    
    function setQuality(val) {
      document.getElementById('quality-val').textContent = val;
      fetch('/control?quality=' + val, CHANGE);
    }
    
    function copyUrl() {
      navigator.clipboard.writeText('http://' + host + '/stream.mjpg');
      alert('URL copied!');
    }
    
    // Poll status
    setInterval(async () => {
      try {
        const res = await fetch('/status');
        const data = await res.json();
        document.getElementById('clients').textContent = data.clients;
        document.getElementById('fps').textContent = data.fps.toFixed(1);
        document.getElementById('fps-badge').textContent = data.fps.toFixed(0) + ' FPS';
        document.getElementById('uptime').textContent = Math.floor(data.uptime / 60) + 'm';
        document.getElementById('rssi').textContent = data.rssi;
        document.getElementById('res-badge').textContent = data.resolution;
      } catch(e) {}
    }, 2000);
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

// Sends one picture. The lambda keeps it in memory until all of it has gone
void sendPhoto(AsyncWebServerRequest *request, const char *disposition) {
  Photo photo = grabPhoto();
  if (!photo.data) {
    request->send(500, "text/plain", "Camera capture failed");
    return;
  }
  AsyncWebServerResponse *response = request->beginResponse("image/jpeg", photo.len,
    [photo](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
      size_t n = min(maxLen, photo.len - index);
      memcpy(buffer, photo.data.get() + index, n);
      return n;
    });
  response->addHeader("Content-Disposition", disposition);
  request->send(response);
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
        frameCount++;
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

// ============ CAPTURE SINGLE FRAME ============
void handleCapture(AsyncWebServerRequest *request) {
  sendPhoto(request, "inline; filename=capture.jpg");
}

// ============ CONTROL HANDLER ============
void handleControl(AsyncWebServerRequest *request) {
  sensor_t *s = esp_camera_sensor_get();
  
  if (request->hasParam("resolution")) {
    int idx = request->getParam("resolution")->value().toInt();
    if (idx >= 0 && idx < 8) {
      currentRes = idx;
      s->set_framesize(s, resolutions[idx].size);
      Serial.printf("📐 Resolution: %s\n", resolutions[idx].name);
    }
  }
  
  if (request->hasParam("quality")) {
    int q = request->getParam("quality")->value().toInt();
    s->set_quality(s, q);
    Serial.printf("🎚️ Quality: %d\n", q);
  }
  
  request->send(200, "text/plain", "OK");
}

// ============ STATUS HANDLER ============
void handleStatus(AsyncWebServerRequest *request) {
  String json = "{";
  json += "\"clients\":" + String(streamClients) + ",";
  json += "\"fps\":" + String(currentFps, 1) + ",";
  json += "\"uptime\":" + String(millis() / 1000) + ",";
  json += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"resolution\":\"" + String(resolutions[currentRes].width) + "x" + String(resolutions[currentRes].height) + "\"";
  json += "}";
  
  request->send(200, "application/json", json);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📡 ESP32-CAM Streaming Server");
  Serial.println("==============================");
  
  pinMode(LED_GPIO_NUM, OUTPUT);
  digitalWrite(LED_GPIO_NUM, LOW);
  
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  Serial.printf("   PSRAM: %s\n", psramFound() ? "Yes" : "No");
  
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
  
  server.on("/stream.mjpg", HTTP_GET, [](AsyncWebServerRequest *request) {
    streamClients++;
    request->onDisconnect([]() { streamClients--; });
    sendStream(request);
  });
  server.on("/capture.jpg", HTTP_GET, handleCapture);
  server.on("/control", HTTP_POST, handleControl);
  server.on("/status", HTTP_GET, handleStatus);
  
  server.begin();
  
  Serial.println("\n🌐 Stream URLs:");
  Serial.println("   Web UI: http://" + WiFi.localIP().toString());
  Serial.println("   MJPEG:  http://" + WiFi.localIP().toString() + "/stream.mjpg");
  Serial.println("   Frame:  http://" + WiFi.localIP().toString() + "/capture.jpg");
  Serial.println("\n📺 Use in VLC: Media > Open Network Stream");
}

void loop() {
  // Calculate FPS
  unsigned long now = millis();
  if (now - lastFpsCalc >= 1000) {
    currentFps = frameCount;
    frameCount = 0;
    lastFpsCalc = now;
  }
  
  delay(1);
}
