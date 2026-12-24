/**
 * ESP32-CAM Web Server
 * Live MJPEG streaming with camera controls
 * Resolution, quality, effects adjustable via web UI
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

// Runs before every page.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}
bool ledState = false;

// ============ WEB UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32-CAM Live</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body { font-family: Arial, sans-serif; background: #1a1a2e; color: white; min-height: 100vh; }
    .container { max-width: 900px; margin: 0 auto; padding: 20px; }
    h1 { text-align: center; margin-bottom: 20px; font-size: 24px; }
    .stream-container { background: #000; border-radius: 12px; overflow: hidden; margin-bottom: 20px; }
    #stream { width: 100%; display: block; }
    .controls { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 15px; }
    .control-group { background: rgba(255,255,255,0.1); padding: 15px; border-radius: 8px; }
    .control-group label { display: block; margin-bottom: 8px; font-size: 14px; color: #aaa; }
    select, input[type="range"] { width: 100%; padding: 8px; border-radius: 4px; border: none; }
    select { background: #333; color: white; }
    .btn { padding: 12px 24px; border: none; border-radius: 8px; cursor: pointer; font-weight: bold; }
    .btn-primary { background: #4d96ff; color: white; }
    .btn-danger { background: #ff4757; color: white; }
    .btn-success { background: #2ed573; color: white; }
    .btn:hover { opacity: 0.9; transform: translateY(-1px); }
    .actions { display: flex; gap: 10px; flex-wrap: wrap; margin-top: 20px; justify-content: center; }
    .status { text-align: center; margin-top: 15px; font-size: 12px; color: #888; }
    .value-display { font-size: 12px; color: #4d96ff; text-align: right; }
  </style>
</head>
<body>
  <div class="container">
    <h1>📷 ESP32-CAM Live Stream</h1>
    
    <div class="stream-container">
      <img id="stream" src="/stream" alt="Camera Stream">
    </div>
    
    <div class="controls">
      <div class="control-group">
        <label>Resolution</label>
        <select id="resolution" onchange="setResolution(this.value)">
          <option value="13">UXGA (1600x1200)</option>
          <option value="12">SXGA (1280x1024)</option>
          <option value="11">HD (1280x720)</option>
          <option value="10" selected>XGA (1024x768)</option>
          <option value="9">SVGA (800x600)</option>
          <option value="8">VGA (640x480)</option>
          <option value="5">CIF (400x296)</option>
          <option value="3">QVGA (320x240)</option>
        </select>
      </div>
      
      <div class="control-group">
        <label>Quality (10-63)</label>
        <input type="range" id="quality" min="10" max="63" value="12" onchange="setQuality(this.value)">
        <div class="value-display" id="quality-val">12</div>
      </div>
      
      <div class="control-group">
        <label>Brightness</label>
        <input type="range" id="brightness" min="-2" max="2" value="0" onchange="setSetting('brightness', this.value)">
        <div class="value-display" id="brightness-val">0</div>
      </div>
      
      <div class="control-group">
        <label>Contrast</label>
        <input type="range" id="contrast" min="-2" max="2" value="0" onchange="setSetting('contrast', this.value)">
        <div class="value-display" id="contrast-val">0</div>
      </div>
      
      <div class="control-group">
        <label>Saturation</label>
        <input type="range" id="saturation" min="-2" max="2" value="0" onchange="setSetting('saturation', this.value)">
        <div class="value-display" id="saturation-val">0</div>
      </div>
      
      <div class="control-group">
        <label>Special Effect</label>
        <select id="effect" onchange="setSetting('special_effect', this.value)">
          <option value="0">None</option>
          <option value="1">Negative</option>
          <option value="2">Grayscale</option>
          <option value="3">Red Tint</option>
          <option value="4">Green Tint</option>
          <option value="5">Blue Tint</option>
          <option value="6">Sepia</option>
        </select>
      </div>
    </div>
    
    <div class="actions">
      <button class="btn btn-primary" onclick="capture()">📸 Capture Photo</button>
      <button class="btn btn-success" onclick="toggleFlash()">💡 Toggle Flash</button>
      <button class="btn btn-danger" onclick="location.reload()">🔄 Refresh</button>
    </div>
    
    <div class="status">
      Stream: <span id="fps">--</span> FPS | <span id="ip"></span>
    </div>
  </div>
  
  <script>
    const CHANGE = { method: 'POST', headers: { 'X-Web-UI': '1' } };  // For requests that change something
    document.getElementById('ip').textContent = window.location.host;
    
    // Update value displays
    ['quality', 'brightness', 'contrast', 'saturation'].forEach(id => {
      const el = document.getElementById(id);
      el.oninput = () => document.getElementById(id + '-val').textContent = el.value;
    });
    
    function setResolution(val) {
      fetch('/control?var=framesize&val=' + val, CHANGE);
    }
    
    function setQuality(val) {
      fetch('/control?var=quality&val=' + val, CHANGE);
    }
    
    function setSetting(name, val) {
      fetch('/control?var=' + name + '&val=' + val, CHANGE);
    }
    
    function capture() {
      window.open('/capture', '_blank');
    }
    
    function toggleFlash() {
      fetch('/flash', CHANGE).then(r => r.text()).then(s => alert('Flash: ' + s));
    }
    
    // FPS counter
    let frames = 0;
    const img = document.getElementById('stream');
    img.onload = () => frames++;
    setInterval(() => {
      document.getElementById('fps').textContent = frames;
      frames = 0;
    }, 1000);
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
    config.frame_size = FRAMESIZE_XGA;
    config.jpeg_quality = 12;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    return false;
  }
  
  sensor_t *s = esp_camera_sensor_get();
  s->set_vflip(s, 0);
  s->set_hmirror(s, 0);
  
  return true;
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

// ============ CAPTURE HANDLER ============
void handleCapture(AsyncWebServerRequest *request) {
  sendPhoto(request, "attachment; filename=capture.jpg");
}

// ============ CONTROL HANDLER ============
void handleControl(AsyncWebServerRequest *request) {
  if (!request->hasParam("var") || !request->hasParam("val")) {
    request->send(400, "text/plain", "Missing parameters");
    return;
  }
  
  String var = request->getParam("var")->value();
  int val = request->getParam("val")->value().toInt();
  
  sensor_t *s = esp_camera_sensor_get();
  
  if (var == "framesize") s->set_framesize(s, (framesize_t)val);
  else if (var == "quality") s->set_quality(s, val);
  else if (var == "brightness") s->set_brightness(s, val);
  else if (var == "contrast") s->set_contrast(s, val);
  else if (var == "saturation") s->set_saturation(s, val);
  else if (var == "special_effect") s->set_special_effect(s, val);
  else if (var == "hmirror") s->set_hmirror(s, val);
  else if (var == "vflip") s->set_vflip(s, val);
  
  request->send(200, "text/plain", "OK");
}

// ============ FLASH HANDLER ============
void handleFlash(AsyncWebServerRequest *request) {
  ledState = !ledState;
  digitalWrite(LED_GPIO_NUM, ledState);
  request->send(200, "text/plain", ledState ? "ON" : "OFF");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📷 ESP32-CAM Web Server");
  Serial.println("========================");
  
  // Initialize LED
  pinMode(LED_GPIO_NUM, OUTPUT);
  digitalWrite(LED_GPIO_NUM, LOW);
  
  // Initialize camera
  if (!initCamera()) {
    Serial.println("❌ Camera initialization failed!");
    return;
  }
  Serial.println("✅ Camera initialized");
  Serial.printf("   PSRAM: %s\n", psramFound() ? "Found" : "Not found");
  
  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("📶 Connecting to %s", WIFI_SSID);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ Connected! IP: %s\n", WiFi.localIP().toString().c_str());
  
  // Setup routes
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  server.on("/stream", HTTP_GET, sendStream);
  server.on("/capture", HTTP_GET, handleCapture);
  server.on("/control", HTTP_POST, handleControl);
  server.on("/flash", HTTP_POST, handleFlash);
  
  server.begin();
  
  Serial.println("\n🌐 Endpoints:");
  Serial.println("   http://" + WiFi.localIP().toString() + " - Web UI");
  Serial.println("   http://" + WiFi.localIP().toString() + "/stream - MJPEG stream");
  Serial.println("   http://" + WiFi.localIP().toString() + "/capture - Single photo");
}

void loop() {
  delay(1);
}
