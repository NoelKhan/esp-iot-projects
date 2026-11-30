/**
 * ESP32-CAM Timelapse Camera
 * Configurable intervals, deep sleep between shots
 * Web UI for configuration and preview
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "FS.h"
#include "SD_MMC.h"
#include <time.h>
#include <Preferences.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Default timelapse settings (can be changed via web)
#define DEFAULT_INTERVAL_SEC  60     // 1 minute between shots
#define DEFAULT_DURATION_HR   24     // Total duration in hours
#define USE_DEEP_SLEEP        false  // Deep sleep between shots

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
Preferences prefs;
WiFiServer server(80);

int intervalSec = DEFAULT_INTERVAL_SEC;
int durationHr = DEFAULT_DURATION_HR;
bool timelapseRunning = false;
unsigned long startTime = 0;
unsigned long lastCapture = 0;
int photoCount = 0;
String currentFolder = "";

RTC_DATA_ATTR int bootCount = 0;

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
  
  esp_err_t err = esp_camera_init(&config);
  return err == ESP_OK;
}

// ============ SD CARD ============
bool initSDCard() {
  if (!SD_MMC.begin("/sdcard", true)) {
    return false;
  }
  return SD_MMC.cardType() != CARD_NONE;
}

// ============ CAPTURE PHOTO ============
bool capturePhoto() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return false;
  
  char filename[64];
  sprintf(filename, "%s/IMG_%05d.jpg", currentFolder.c_str(), photoCount);
  
  File file = SD_MMC.open(filename, FILE_WRITE);
  if (!file) {
    esp_camera_fb_return(fb);
    return false;
  }
  
  file.write(fb->buf, fb->len);
  file.close();
  esp_camera_fb_return(fb);
  
  photoCount++;
  Serial.printf("📸 %s (%d/%d)\n", filename, photoCount, 
    (durationHr * 3600) / intervalSec);
  
  return true;
}

// ============ START TIMELAPSE ============
void startTimelapse() {
  struct tm timeinfo;
  char folderName[32];
  
  if (getLocalTime(&timeinfo)) {
    strftime(folderName, sizeof(folderName), "/TL_%Y%m%d_%H%M", &timeinfo);
  } else {
    sprintf(folderName, "/TL_%06d", millis() / 1000);
  }
  
  currentFolder = String(folderName);
  SD_MMC.mkdir(currentFolder);
  
  photoCount = 0;
  startTime = millis();
  lastCapture = 0;
  timelapseRunning = true;
  
  Serial.printf("🎬 Timelapse started: %s\n", currentFolder.c_str());
  Serial.printf("   Interval: %ds, Duration: %dh, Est. photos: %d\n",
    intervalSec, durationHr, (durationHr * 3600) / intervalSec);
  
  // Take first photo immediately
  capturePhoto();
  lastCapture = millis();
}

// ============ STOP TIMELAPSE ============
void stopTimelapse() {
  timelapseRunning = false;
  Serial.printf("🛑 Timelapse stopped: %d photos captured\n", photoCount);
}

// ============ WEB SERVER ============
void handleClient(WiFiClient client) {
  String request = client.readStringUntil('\r');
  client.flush();
  
  // Parse commands
  if (request.indexOf("GET /start") >= 0) {
    int intIdx = request.indexOf("interval=");
    int durIdx = request.indexOf("duration=");
    
    if (intIdx > 0) {
      intervalSec = request.substring(intIdx + 9, request.indexOf('&', intIdx)).toInt();
      if (intervalSec < 1) intervalSec = 1;
    }
    if (durIdx > 0) {
      durationHr = request.substring(durIdx + 9, request.indexOf(' ', durIdx)).toInt();
      if (durationHr < 1) durationHr = 1;
    }
    
    startTimelapse();
  } 
  else if (request.indexOf("GET /stop") >= 0) {
    stopTimelapse();
  }
  else if (request.indexOf("GET /preview") >= 0) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (fb) {
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: image/jpeg");
      client.printf("Content-Length: %d\r\n", fb->len);
      client.println();
      client.write(fb->buf, fb->len);
      esp_camera_fb_return(fb);
      return;
    }
  }
  
  // HTML response
  unsigned long elapsed = timelapseRunning ? (millis() - startTime) / 1000 : 0;
  int remaining = timelapseRunning ? 
    max(0, (int)(durationHr * 3600 - elapsed)) : 0;
  
  String html = R"rawliteral(
<!DOCTYPE html><html><head><title>ESP32-CAM Timelapse</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body{font-family:Arial;background:#1a1a2e;color:white;padding:20px;max-width:600px;margin:auto}
h1{text-align:center}
.card{background:rgba(255,255,255,0.1);padding:20px;border-radius:12px;margin:15px 0}
.status{font-size:24px;text-align:center;margin:20px 0}
.running{color:#2ed573}.stopped{color:#ff4757}
input,select{width:100%;padding:10px;margin:5px 0;border-radius:6px;border:none}
.btn{width:100%;padding:15px;border:none;border-radius:8px;font-size:16px;cursor:pointer;margin:5px 0}
.btn-start{background:#2ed573;color:white}.btn-stop{background:#ff4757;color:white}
.preview{width:100%;border-radius:8px;margin:10px 0}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:10px;text-align:center}
.stat-value{font-size:28px;font-weight:bold;color:#4d96ff}
</style></head><body>
<h1>⏱️ ESP32-CAM Timelapse</h1>

<div class="card">
<div class="status )rawliteral";

  html += timelapseRunning ? "running\">🔴 RECORDING" : "stopped\">⚫ STOPPED";
  html += "</div></div>";
  
  if (timelapseRunning) {
    html += "<div class=\"card\"><div class=\"stats\">";
    html += "<div><div class=\"stat-value\">" + String(photoCount) + "</div><div>Photos</div></div>";
    html += "<div><div class=\"stat-value\">" + String(elapsed/60) + "m</div><div>Elapsed</div></div>";
    html += "<div><div class=\"stat-value\">" + String(remaining/60) + "m</div><div>Remaining</div></div>";
    html += "<div><div class=\"stat-value\">" + String(intervalSec) + "s</div><div>Interval</div></div>";
    html += "</div></div>";
    html += "<a href=\"/stop\"><button class=\"btn btn-stop\">⏹️ Stop Timelapse</button></a>";
  } else {
    html += R"rawliteral(
<div class="card">
<h3>Settings</h3>
<form action="/start">
<label>Interval (seconds)</label>
<input type="number" name="interval" value="60" min="1" max="3600">
<label>Duration (hours)</label>
<input type="number" name="duration" value="24" min="1" max="168">
<button type="submit" class="btn btn-start">▶️ Start Timelapse</button>
</form>
</div>
)rawliteral";
  }
  
  html += R"rawliteral(
<div class="card">
<h3>Preview</h3>
<img class="preview" src="/preview" onclick="this.src='/preview?'+Date.now()">
<p style="text-align:center;color:#888">Click to refresh</p>
</div>
</body></html>
)rawliteral";
  
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println();
  client.print(html);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  bootCount++;
  Serial.printf("\n⏱️ ESP32-CAM Timelapse (boot #%d)\n", bootCount);
  Serial.println("================================");
  
  pinMode(LED_GPIO_NUM, OUTPUT);
  
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  
  if (!initSDCard()) {
    Serial.println("❌ SD Card failed!");
    return;
  }
  Serial.printf("✅ SD Card: %lluMB free\n", 
    (SD_MMC.totalBytes() - SD_MMC.usedBytes()) / (1024*1024));
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📶 Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ IP: %s\n", WiFi.localIP().toString().c_str());
  
  configTime(0, 0, "pool.ntp.org");
  
  server.begin();
  Serial.println("\n🌐 Web UI: http://" + WiFi.localIP().toString());
}

// ============ MAIN LOOP ============
void loop() {
  // Handle web clients
  WiFiClient client = server.available();
  if (client) {
    handleClient(client);
    client.stop();
  }
  
  // Handle timelapse
  if (timelapseRunning) {
    unsigned long now = millis();
    unsigned long elapsed = (now - startTime) / 1000;
    
    // Check if duration exceeded
    if (elapsed >= durationHr * 3600UL) {
      stopTimelapse();
      return;
    }
    
    // Check if interval elapsed
    if (now - lastCapture >= intervalSec * 1000UL) {
      digitalWrite(LED_GPIO_NUM, HIGH);
      capturePhoto();
      digitalWrite(LED_GPIO_NUM, LOW);
      lastCapture = now;
    }
  }
  
  delay(100);
}
