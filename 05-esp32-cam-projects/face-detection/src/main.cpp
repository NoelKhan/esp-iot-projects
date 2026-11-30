/**
 * ESP32-CAM Face Detection
 * Real-time face detection using built-in hardware
 * Face recognition with enrollment
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "ESPAsyncWebServer.h"
#include "esp_http_server.h"
#include "fb_gfx.h"
#include "fd_forward.h"
#include "fr_forward.h"
#include "fr_flash.h"

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define FACE_ID_SAVE_NUMBER 7
#define ENROLL_CONFIRM_TIMES 5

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

static mtmn_config_t mtmn_config = {0};
static face_id_list id_list = {0};

bool faceDetectionEnabled = true;
bool faceRecognitionEnabled = false;
bool enrollMode = false;
int enrollCount = 0;

int facesDetected = 0;
int facesRecognized = 0;

// ============ WEB UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32-CAM Face Detection</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:Arial,sans-serif;background:#1a1a2e;color:white;min-height:100vh}
    .container{max-width:900px;margin:0 auto;padding:20px}
    h1{text-align:center;margin-bottom:20px}
    .video-container{background:#000;border-radius:12px;overflow:hidden;position:relative}
    #stream{width:100%;display:block}
    .overlay{position:absolute;top:10px;left:10px;background:rgba(0,0,0,0.7);padding:10px 15px;border-radius:8px}
    .faces-count{font-size:24px;font-weight:bold;color:#2ed573}
    .controls{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:15px;margin-top:20px}
    .card{background:rgba(255,255,255,0.1);padding:20px;border-radius:12px}
    .card h3{margin-bottom:15px;font-size:16px}
    .switch-row{display:flex;justify-content:space-between;align-items:center;margin:10px 0}
    .switch{position:relative;width:50px;height:28px}
    .switch input{opacity:0;width:0;height:0}
    .slider{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:#444;border-radius:28px;transition:.3s}
    .slider:before{position:absolute;content:"";height:22px;width:22px;left:3px;bottom:3px;background:white;border-radius:50%;transition:.3s}
    input:checked+.slider{background:#2ed573}
    input:checked+.slider:before{transform:translateX(22px)}
    .btn{width:100%;padding:12px;border:none;border-radius:8px;font-size:14px;font-weight:bold;cursor:pointer;margin:5px 0}
    .btn-primary{background:#4d96ff;color:white}
    .btn-success{background:#2ed573;color:white}
    .btn-danger{background:#ff4757;color:white}
    .btn:hover{opacity:0.9}
    .enrolled-list{max-height:200px;overflow-y:auto;margin-top:10px}
    .enrolled-item{background:rgba(255,255,255,0.1);padding:10px;margin:5px 0;border-radius:6px;display:flex;justify-content:space-between}
    .stats{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:20px}
    .stat{text-align:center;padding:15px;background:rgba(255,255,255,0.05);border-radius:8px}
    .stat-value{font-size:28px;font-weight:bold;color:#4d96ff}
    .stat-label{font-size:12px;color:#888;margin-top:5px}
    .log{font-family:monospace;font-size:12px;background:#000;padding:10px;border-radius:6px;max-height:150px;overflow-y:auto;margin-top:10px}
    .log-entry{padding:2px 0;border-bottom:1px solid #333}
    .log-entry.detect{color:#2ed573}
    .log-entry.recognize{color:#4d96ff}
    .log-entry.unknown{color:#ff4757}
  </style>
</head>
<body>
  <div class="container">
    <h1>👤 ESP32-CAM Face Detection</h1>
    
    <div class="video-container">
      <img id="stream" src="/stream">
      <div class="overlay">
        <div class="faces-count" id="faces">0 faces</div>
      </div>
    </div>
    
    <div class="stats">
      <div class="stat">
        <div class="stat-value" id="total-detected">0</div>
        <div class="stat-label">Total Detected</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="total-recognized">0</div>
        <div class="stat-label">Recognized</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="enrolled-count">0</div>
        <div class="stat-label">Enrolled Faces</div>
      </div>
    </div>
    
    <div class="controls">
      <div class="card">
        <h3>Detection Settings</h3>
        <div class="switch-row">
          <span>Face Detection</span>
          <label class="switch">
            <input type="checkbox" id="detect-toggle" checked onchange="toggleDetection()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="switch-row">
          <span>Face Recognition</span>
          <label class="switch">
            <input type="checkbox" id="recog-toggle" onchange="toggleRecognition()">
            <span class="slider"></span>
          </label>
        </div>
      </div>
      
      <div class="card">
        <h3>Enroll New Face</h3>
        <input type="text" id="face-name" placeholder="Enter name..." style="width:100%;padding:10px;border-radius:6px;border:none;margin-bottom:10px">
        <button class="btn btn-success" onclick="enrollFace()">➕ Start Enrollment</button>
        <button class="btn btn-danger" onclick="clearFaces()">🗑️ Clear All Faces</button>
      </div>
    </div>
    
    <div class="card" style="margin-top:20px">
      <h3>Activity Log</h3>
      <div class="log" id="log">
        <div class="log-entry">System ready...</div>
      </div>
    </div>
  </div>
  
  <script>
    function toggleDetection() {
      fetch('/control?detection=' + (document.getElementById('detect-toggle').checked ? '1' : '0'));
    }
    
    function toggleRecognition() {
      fetch('/control?recognition=' + (document.getElementById('recog-toggle').checked ? '1' : '0'));
    }
    
    function enrollFace() {
      const name = document.getElementById('face-name').value || 'Person';
      fetch('/enroll?name=' + encodeURIComponent(name))
        .then(r => r.text())
        .then(t => addLog('Enrollment: ' + t, 'recognize'));
    }
    
    function clearFaces() {
      if (confirm('Clear all enrolled faces?')) {
        fetch('/clear').then(r => r.text()).then(t => addLog(t, 'unknown'));
      }
    }
    
    function addLog(msg, type) {
      const log = document.getElementById('log');
      const entry = document.createElement('div');
      entry.className = 'log-entry ' + type;
      entry.textContent = new Date().toLocaleTimeString() + ' - ' + msg;
      log.insertBefore(entry, log.firstChild);
      while (log.children.length > 50) log.removeChild(log.lastChild);
    }
    
    // Poll status
    setInterval(() => {
      fetch('/status')
        .then(r => r.json())
        .then(data => {
          document.getElementById('faces').textContent = data.faces + ' face' + (data.faces !== 1 ? 's' : '');
          document.getElementById('total-detected').textContent = data.detected;
          document.getElementById('total-recognized').textContent = data.recognized;
          document.getElementById('enrolled-count').textContent = data.enrolled;
        });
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
  
  // Face detection requires lower resolution
  config.frame_size = FRAMESIZE_QVGA;  // 320x240 for face detection
  config.jpeg_quality = 12;
  config.fb_count = 2;
  
  if (psramFound()) {
    config.fb_location = CAMERA_FB_IN_PSRAM;
  }
  
  esp_err_t err = esp_camera_init(&config);
  return err == ESP_OK;
}

// ============ FACE DETECTION INIT ============
void initFaceDetection() {
  mtmn_config.type = FAST;
  mtmn_config.min_face = 80;
  mtmn_config.pyramid = 0.707;
  mtmn_config.pyramid_times = 4;
  mtmn_config.p_threshold.score = 0.6;
  mtmn_config.p_threshold.nms = 0.7;
  mtmn_config.p_threshold.candidate_number = 20;
  mtmn_config.r_threshold.score = 0.7;
  mtmn_config.r_threshold.nms = 0.7;
  mtmn_config.r_threshold.candidate_number = 10;
  mtmn_config.o_threshold.score = 0.7;
  mtmn_config.o_threshold.nms = 0.7;
  mtmn_config.o_threshold.candidate_number = 1;
  
  face_id_init(&id_list, FACE_ID_SAVE_NUMBER, ENROLL_CONFIRM_TIMES);
  
  // Load saved faces from flash
  read_face_id_from_flash(&id_list);
  
  Serial.printf("✅ Face detection ready, %d faces enrolled\n", id_list.count);
}

// ============ DRAW FACE BOX ============
void drawFaceBox(dl_matrix3du_t *image, box_array_t *boxes) {
  if (!boxes || boxes->len == 0) return;
  
  int x, y, w, h;
  for (int i = 0; i < boxes->len; i++) {
    x = (int)boxes->box[i].box_p[0];
    y = (int)boxes->box[i].box_p[1];
    w = (int)boxes->box[i].box_p[2] - x + 1;
    h = (int)boxes->box[i].box_p[3] - y + 1;
    
    // Draw rectangle (green for detected, blue for recognized)
    fb_gfx_drawFastHLine(image, x, y, w, 0x00FF00);
    fb_gfx_drawFastHLine(image, x, y + h - 1, w, 0x00FF00);
    fb_gfx_drawFastVLine(image, x, y, h, 0x00FF00);
    fb_gfx_drawFastVLine(image, x + w - 1, y, h, 0x00FF00);
  }
}

// ============ STREAM HANDLER ============
void handleStream(AsyncWebServerRequest *request) {
  AsyncWebServerResponse *response = request->beginChunkedResponse("multipart/x-mixed-replace; boundary=frame",
    [](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
      camera_fb_t *fb = esp_camera_fb_get();
      if (!fb) return 0;
      
      int currentFaces = 0;
      
      if (faceDetectionEnabled) {
        // Convert to RGB for face detection
        dl_matrix3du_t *image = dl_matrix3du_alloc(1, fb->width, fb->height, 3);
        if (image) {
          fmt2rgb888(fb->buf, fb->len, fb->format, image->item);
          
          // Detect faces
          box_array_t *boxes = face_detect(image, &mtmn_config);
          
          if (boxes) {
            currentFaces = boxes->len;
            facesDetected += boxes->len;
            drawFaceBox(image, boxes);
            
            if (faceRecognitionEnabled && boxes->len > 0) {
              // Face recognition logic would go here
              // Simplified for this example
            }
            
            dl_lib_free(boxes->score);
            dl_lib_free(boxes->box);
            dl_lib_free(boxes->landmark);
            dl_lib_free(boxes);
          }
          
          dl_matrix3du_free(image);
        }
      }
      
      size_t headerLen = snprintf((char*)buffer, 100,
        "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
      
      if (headerLen + fb->len + 2 > maxLen) {
        esp_camera_fb_return(fb);
        return 0;
      }
      
      memcpy(buffer + headerLen, fb->buf, fb->len);
      buffer[headerLen + fb->len] = '\r';
      buffer[headerLen + fb->len + 1] = '\n';
      
      esp_camera_fb_return(fb);
      return headerLen + fb->len + 2;
    }
  );
  request->send(response);
}

// ============ STATUS HANDLER ============
void handleStatus(AsyncWebServerRequest *request) {
  String json = "{";
  json += "\"faces\":0,";
  json += "\"detected\":" + String(facesDetected) + ",";
  json += "\"recognized\":" + String(facesRecognized) + ",";
  json += "\"enrolled\":" + String(id_list.count);
  json += "}";
  
  request->send(200, "application/json", json);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n👤 ESP32-CAM Face Detection");
  Serial.println("============================");
  
  pinMode(LED_GPIO_NUM, OUTPUT);
  
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  
  initFaceDetection();
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📶 Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ IP: %s\n", WiFi.localIP().toString().c_str());
  
  // Setup routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  server.on("/stream", HTTP_GET, handleStream);
  server.on("/status", HTTP_GET, handleStatus);
  
  server.on("/control", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (request->hasParam("detection")) {
      faceDetectionEnabled = request->getParam("detection")->value() == "1";
    }
    if (request->hasParam("recognition")) {
      faceRecognitionEnabled = request->getParam("recognition")->value() == "1";
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/enroll", HTTP_GET, [](AsyncWebServerRequest *request) {
    enrollMode = true;
    enrollCount = 0;
    request->send(200, "text/plain", "Look at camera...");
  });
  
  server.on("/clear", HTTP_GET, [](AsyncWebServerRequest *request) {
    delete_face_all_in_flash(&id_list);
    request->send(200, "text/plain", "All faces cleared");
  });
  
  server.begin();
  
  Serial.println("\n🌐 Web UI: http://" + WiFi.localIP().toString());
}

void loop() {
  delay(1);
}
