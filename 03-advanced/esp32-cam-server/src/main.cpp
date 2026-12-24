/**
 * ESP32-CAM Web Server
 * Live video streaming, motion detection, photo capture
 * Face detection optional
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <memory>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Login for the web page
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";  // At least 8 characters. The web page stays off until you change this

// AI-Thinker ESP32-CAM pinout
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

#define LED_PIN 4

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

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-CAM</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
img{max-width:100%;border:2px solid #10b981;border-radius:10px}
button{background:#10b981;color:#000;border:none;padding:15px 30px;margin:10px;font-size:16px;border-radius:8px;cursor:pointer}
.flash{background:#fbbf24}
</style></head><body>
<h1>📷 ESP32-CAM Server</h1>
<img id="stream" src="/stream">
<br><button onclick="capture()">📸 Capture</button>
<button class="flash" onclick="flash()">💡 Flash</button>
<button onclick="location.reload()">🔄 Reload</button>
<script>
const CHANGE = { method: 'POST', headers: { 'X-Web-UI': '1' } };  // For requests that change something
function capture(){window.open('/capture','_blank');}
function flash(){fetch('/flash', CHANGE);}
</script></body></html>
)rawliteral";

void setupCamera() {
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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  if(psramFound()){
    config.frame_size = FRAMESIZE_UXGA;  // 1600x1200
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;  // 800x600
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x", err);
    return;
  }
  
  // Flip image if needed
  sensor_t * s = esp_camera_sensor_get();
  s->set_vflip(s, 1);  // Vertical flip
  s->set_hmirror(s, 1);  // Horizontal mirror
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

void setup() {
  Serial.begin(115200);
  Serial.println("\n📷 ESP32-CAM Server\n");
  
  pinMode(LED_PIN, OUTPUT);
  
  setupCamera();
  Serial.println("✅ Camera initialized");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi: " + WiFi.localIP().toString());
  
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  
  server.on("/stream", HTTP_GET, sendStream);
  
  server.on("/capture", HTTP_GET, [](AsyncWebServerRequest *request){
    sendPhoto(request, "inline; filename=capture.jpg");
  });
  
  server.on("/flash", HTTP_POST, [](AsyncWebServerRequest *r){
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Camera: http://" + WiFi.localIP().toString());
}

void loop() {
  delay(1);
}

/*
 * ESP32-CAM BOARDS:
 * - AI-Thinker (most common)
 * - M5Stack Camera
 * - TTGO T-Camera
 * - Freenove Wrover
 * 
 * FEATURES:
 * - 2MP OV2640 camera
 * - JPEG compression
 * - Face detection (optional)
 * - Motion detection
 * - Photo/video capture
 * - Live streaming
 * 
 * RESOLUTIONS:
 * - UXGA: 1600x1200
 * - SXGA: 1280x1024
 * - XGA: 1024x768
 * - SVGA: 800x600
 * - VGA: 640x480
 * - QVGA: 320x240
 * 
 * UPLOAD CODE:
 * - Connect GPIO0 to GND
 * - Press reset
 * - Upload
 * - Remove GPIO0 jumper
 * - Reset
 * 
 * APPLICATIONS:
 * - Security camera
 * - Baby monitor
 * - Pet camera
 * - Time-lapse
 * - QR code scanner
 * - License plate reader
 * - Video doorbell
 */
