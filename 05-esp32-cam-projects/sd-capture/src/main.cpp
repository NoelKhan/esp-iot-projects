/**
 * ESP32-CAM SD Capture with Web Gallery
 * Save photos to SD card
 * Browse, download, delete via web interface
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "ESPAsyncWebServer.h"
#include <memory>
#include "FS.h"
#include "SD_MMC.h"
#include <time.h>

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
int photoCount = 0;

// ============ WEB GALLERY UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32-CAM Gallery</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:Arial,sans-serif;background:#1a1a2e;color:white;min-height:100vh}
    .container{max-width:1200px;margin:0 auto;padding:20px}
    h1{text-align:center;margin-bottom:20px}
    .header{display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:10px;margin-bottom:20px}
    .stats{display:flex;gap:20px}
    .stat{text-align:center}
    .stat-value{font-size:24px;font-weight:bold;color:#4d96ff}
    .stat-label{font-size:12px;color:#888}
    .btn{padding:12px 24px;border:none;border-radius:8px;cursor:pointer;font-weight:bold;font-size:14px}
    .btn-capture{background:#2ed573;color:white;font-size:18px}
    .btn-delete{background:#ff4757;color:white}
    .btn-download{background:#4d96ff;color:white}
    .btn:hover{opacity:0.9;transform:translateY(-1px)}
    .preview{background:#000;border-radius:12px;overflow:hidden;margin-bottom:20px}
    .preview img{width:100%;max-height:400px;object-fit:contain}
    .gallery{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:15px}
    .photo-card{background:rgba(255,255,255,0.1);border-radius:8px;overflow:hidden;cursor:pointer;transition:transform 0.2s}
    .photo-card:hover{transform:scale(1.05)}
    .photo-card img{width:100%;height:120px;object-fit:cover}
    .photo-card .info{padding:8px;font-size:11px;color:#aaa}
    .photo-card .name{font-weight:bold;color:white;margin-bottom:4px}
    .modal{display:none;position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.9);z-index:100;justify-content:center;align-items:center;flex-direction:column}
    .modal.active{display:flex}
    .modal img{max-width:90%;max-height:70%;object-fit:contain}
    .modal-actions{margin-top:20px;display:flex;gap:10px}
    .close-btn{position:absolute;top:20px;right:20px;font-size:30px;cursor:pointer;color:white}
    .empty{text-align:center;padding:40px;color:#888}
  </style>
</head>
<body>
  <div class="container">
    <h1>📷 ESP32-CAM Gallery</h1>
    
    <div class="header">
      <div class="stats">
        <div class="stat">
          <div class="stat-value" id="photo-count">0</div>
          <div class="stat-label">Photos</div>
        </div>
        <div class="stat">
          <div class="stat-value" id="sd-free">--</div>
          <div class="stat-label">MB Free</div>
        </div>
      </div>
      <button class="btn btn-capture" onclick="capturePhoto()">📸 Capture</button>
    </div>
    
    <div class="preview">
      <img id="preview" src="/stream" alt="Live Preview">
    </div>
    
    <h2 style="margin-bottom:15px">📁 Saved Photos</h2>
    <div class="gallery" id="gallery">
      <div class="empty">Loading...</div>
    </div>
  </div>
  
  <div class="modal" id="modal">
    <span class="close-btn" onclick="closeModal()">&times;</span>
    <img id="modal-img" src="">
    <div class="modal-actions">
      <a id="download-link" href="" download><button class="btn btn-download">⬇️ Download</button></a>
      <button class="btn btn-delete" onclick="deletePhoto()">🗑️ Delete</button>
    </div>
  </div>
  
  <script>
    const CHANGE = { method: 'POST', headers: { 'X-Web-UI': '1' } };  // For requests that change something
    let currentPhoto = '';
    
    async function loadGallery() {
      const res = await fetch('/api/list');
      const data = await res.json();
      
      document.getElementById('photo-count').textContent = data.photos.length;
      document.getElementById('sd-free').textContent = data.freeSpace;
      
      const gallery = document.getElementById('gallery');
      
      if (data.photos.length === 0) {
        gallery.innerHTML = '<div class="empty">No photos yet. Click Capture to take your first photo!</div>';
        return;
      }
      
      gallery.innerHTML = data.photos.map(p => `
        <div class="photo-card" onclick="openModal('${p.path}')">
          <img src="/photo${p.path}" loading="lazy">
          <div class="info">
            <div class="name">${p.name}</div>
            <div>${p.size} KB</div>
          </div>
        </div>
      `).join('');
    }
    
    async function capturePhoto() {
      const btn = document.querySelector('.btn-capture');
      btn.textContent = '⏳ Capturing...';
      btn.disabled = true;
      
      const res = await fetch('/api/capture', CHANGE);
      const data = await res.json();
      
      btn.textContent = '📸 Capture';
      btn.disabled = false;
      
      if (data.success) {
        loadGallery();
      } else {
        alert('Capture failed: ' + data.error);
      }
    }
    
    function openModal(path) {
      currentPhoto = path;
      document.getElementById('modal-img').src = '/photo' + path;
      document.getElementById('download-link').href = '/photo' + path;
      document.getElementById('modal').classList.add('active');
    }
    
    function closeModal() {
      document.getElementById('modal').classList.remove('active');
    }
    
    async function deletePhoto() {
      if (!confirm('Delete this photo?')) return;
      
      const res = await fetch('/api/delete?path=' + encodeURIComponent(currentPhoto),
        CHANGE);
      const data = await res.json();
      
      if (data.success) {
        closeModal();
        loadGallery();
      } else {
        alert('Delete failed');
      }
    }
    
    // Close modal on escape
    document.addEventListener('keydown', e => {
      if (e.key === 'Escape') closeModal();
    });
    
    loadGallery();
    setInterval(loadGallery, 30000);  // Refresh every 30s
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
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }
  
  return esp_camera_init(&config) == ESP_OK;
}

// ============ SD CARD ============
bool initSDCard() {
  if (!SD_MMC.begin("/sdcard", true)) return false;
  if (SD_MMC.cardType() == CARD_NONE) return false;
  
  if (!SD_MMC.exists("/photos")) {
    SD_MMC.mkdir("/photos");
  }
  
  return true;
}

// ============ CAPTURE PHOTO ============
String captureAndSave() {
  // Flash on
  digitalWrite(LED_GPIO_NUM, HIGH);
  delay(100);
  
  camera_fb_t *fb = esp_camera_fb_get();
  
  // Flash off
  digitalWrite(LED_GPIO_NUM, LOW);
  
  if (!fb) return "";
  
  // Generate filename
  struct tm timeinfo;
  char filename[64];
  
  if (getLocalTime(&timeinfo)) {
    strftime(filename, sizeof(filename), "/photos/IMG_%Y%m%d_%H%M%S.jpg", &timeinfo);
  } else {
    sprintf(filename, "/photos/IMG_%06d.jpg", photoCount++);
  }
  
  // Save to SD
  File file = SD_MMC.open(filename, FILE_WRITE);
  if (!file) {
    esp_camera_fb_return(fb);
    return "";
  }
  
  file.write(fb->buf, fb->len);
  file.close();
  esp_camera_fb_return(fb);
  
  Serial.printf("📸 Saved: %s\n", filename);
  return String(filename);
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

// ============ LIST PHOTOS ============
void handleListPhotos(AsyncWebServerRequest *request) {
  String json = "{\"photos\":[";
  
  File root = SD_MMC.open("/photos");
  if (root && root.isDirectory()) {
    File file = root.openNextFile();
    bool first = true;
    
    while (file) {
      if (!file.isDirectory() && String(file.name()).endsWith(".jpg")) {
        if (!first) json += ",";
        first = false;
        
        json += "{\"name\":\"" + String(file.name()) + "\",";
        json += "\"path\":\"/photos/" + String(file.name()) + "\",";
        json += "\"size\":" + String(file.size() / 1024) + "}";
      }
      file = root.openNextFile();
    }
  }
  
  json += "],\"freeSpace\":";
  json += String((SD_MMC.totalBytes() - SD_MMC.usedBytes()) / (1024 * 1024));
  json += "}";
  
  request->send(200, "application/json", json);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📷 ESP32-CAM SD Gallery");
  Serial.println("========================");
  
  pinMode(LED_GPIO_NUM, OUTPUT);
  digitalWrite(LED_GPIO_NUM, LOW);
  
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  
  if (!initSDCard()) {
    Serial.println("❌ SD Card failed!");
    return;
  }
  Serial.printf("✅ SD Card: %lluMB total, %lluMB used\n",
    SD_MMC.totalBytes() / (1024*1024),
    SD_MMC.usedBytes() / (1024*1024));
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📶 Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ IP: %s\n", WiFi.localIP().toString().c_str());
  
  configTime(0, 0, "pool.ntp.org");
  
  server.addMiddleware(checkLogin);
  
  // Routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  server.on("/stream", HTTP_GET, [](AsyncWebServerRequest *request) {
    // One still per request, not a video stream
    sendPhoto(request, "inline; filename=preview.jpg");
  });
  
  server.on("/api/list", HTTP_GET, handleListPhotos);
  
  server.on("/api/capture", HTTP_POST, [](AsyncWebServerRequest *request) {
    String path = captureAndSave();
    if (path.length() > 0) {
      request->send(200, "application/json", "{\"success\":true,\"path\":\"" + path + "\"}");
    } else {
      request->send(200, "application/json", "{\"success\":false,\"error\":\"Capture failed\"}");
    }
  });
  
  server.on("/api/delete", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (request->hasParam("path")) {
      String path = request->getParam("path")->value();
      if (SD_MMC.remove(path)) {
        request->send(200, "application/json", "{\"success\":true}");
      } else {
        request->send(200, "application/json", "{\"success\":false}");
      }
    }
  });
  
  // Serve photos from SD card
  server.serveStatic("/photo", SD_MMC, "/");
  
  server.begin();
  
  Serial.println("\n🌐 Gallery: http://" + WiFi.localIP().toString());
}

void loop() {
  delay(1);
}
