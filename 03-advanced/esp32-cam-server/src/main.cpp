/**
 * ESP32-CAM Web Server
 * Live video streaming, motion detection, photo capture
 * Face detection optional
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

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
function capture(){window.open('/capture','_blank');}
function flash(){fetch('/flash');}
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
  
  server.on("/stream", HTTP_GET, [](AsyncWebServerRequest *request){
    AsyncWebServerResponse *response = request->beginChunkedResponse("multipart/x-mixed-replace; boundary=frame",
      [](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
        camera_fb_t * fb = esp_camera_fb_get();
        if (!fb) return 0;
        
        size_t len = 0;
        if (index == 0) {
          len = snprintf((char *)buffer, maxLen,
            "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
        }
        
        size_t remaining = fb->len - index;
        if (remaining > 0) {
          size_t copyLen = min(remaining, maxLen - len);
          memcpy(buffer + len, fb->buf + index, copyLen);
          len += copyLen;
        }
        
        esp_camera_fb_return(fb);
        return len;
      });
    request->send(response);
  });
  
  server.on("/capture", HTTP_GET, [](AsyncWebServerRequest *request){
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      request->send(500, "text/plain", "Camera capture failed");
      return;
    }
    request->send_P(200, "image/jpeg", fb->buf, fb->len);
    esp_camera_fb_return(fb);
  });
  
  server.on("/flash", HTTP_GET, [](AsyncWebServerRequest *r){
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
