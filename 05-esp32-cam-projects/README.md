# 📸 ESP32-CAM Projects

**Build smart camera projects with AI, computer vision, and IoT integration**

Capture photos, stream video, detect objects, and create surveillance systems - all for $10!

---

## � Complete Project Collection (10 Projects)

| Project | Description | Features |
|---------|-------------|----------|
| [camera-webserver](camera-webserver/) | Live MJPEG streaming server | Resolution controls, effects, web UI |
| [motion-capture](motion-capture/) | PIR-triggered photo capture | Burst mode, SD storage, timestamps |
| [timelapse](timelapse/) | Automated interval photography | Web config, deep sleep, folder organization |
| [face-detection](../unverified/05-esp32-cam-projects/face-detection/) | Does not compile, kept in `unverified/` | Needs Arduino core 1.x |
| [telegram-camera](telegram-camera/) | Telegram bot camera control | Remote capture, motion alerts, flash control |
| [sd-capture](sd-capture/) | Web gallery for SD photos | Browse, download, delete, live preview |
| [doorbell-cam](doorbell-cam/) | Doorbell with still photos | Button capture, WebSocket alerts, webhook notifications |
| [streaming-rtsp](streaming-rtsp/) | Professional video streaming | VLC/OBS compatible, multi-resolution |
| [qr-scanner](qr-scanner/) | QR/barcode scanner | Web-based detection, history, URL handling |
| [pan-tilt-cam](pan-tilt-cam/) | Servo-controlled camera mount | Presets, auto-patrol, keyboard control |

---

## 📋 Project Overview

### What You'll Build

- **Security camera** - Motion detection, notifications
- **Timelapse camera** - Days/weeks captured in seconds
- **Face detection** - Recognize people
- **Video streaming** - Watch live from anywhere
- **QR code scanner** - Automated identification
- **Pan-tilt control** - Servo-motorized camera positioning
- **Doorbell camera** - Doorbell button, still photos and alerts
- **Telegram integration** - Remote camera control via chat

### Hardware Cost

| Component | Price |
|-----------|-------|
| ESP32-CAM (AI-Thinker) | $8 |
| FTDI Programmer | $5 |
| MicroSD card (16GB) | $5 |
| Power supply (5V 2A) | $3 |
| PIR motion sensor | $2 |
| **TOTAL** | **$23** |

---

## 🔧 Hardware Setup

### ESP32-CAM Specifications

```
ESP32-CAM Module
├── Camera: OV2640 (2MP)
│   ├── Resolution: 1600x1200 (UXGA)
│   ├── JPEG compression
│   └── Face detection hardware
├── ESP32 Chip
│   ├── WiFi 802.11 b/g/n
│   ├── Bluetooth 4.2
│   ├── Dual-core 240 MHz
│   └── 520 KB RAM
├── Storage: MicroSD slot (up to 4GB)
├── Flash LED
└── GPIO pins (limited)
```

---

### Pinout & Wiring

```
ESP32-CAM Pinout:
- 5V → Power supply +5V
- GND → Power supply GND
- U0T (GPIO 1) → FTDI RX (for programming)
- U0R (GPIO 3) → FTDI TX (for programming)
- GPIO 0 → GND (for programming mode)
- GPIO 4 → Flash LED
- GPIO 12 → PIR motion sensor (optional)
- GPIO 13 → SD_CS (microSD)
- GPIO 14-15 → SD data pins
```

**Programming setup**:

1. Connect FTDI: TX→RX, RX→TX, GND→GND, 5V→5V
2. Connect GPIO 0 to GND
3. Press reset button
4. Upload code
5. Disconnect GPIO 0 from GND
6. Press reset to run

---

## 💻 Project 1: Basic Camera Web Server

### Code

**File**: `camera_webserver.ino`

```cpp
#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Camera pins (AI-Thinker ESP32-CAM)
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

void setup() {
  Serial.begin(115200);
  
  // Camera configuration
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
  
  // Image quality settings
  if(psramFound()){
    config.frame_size = FRAMESIZE_UXGA;  // 1600x1200
    config.jpeg_quality = 10;  // 0-63, lower = higher quality
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;  // 800x600
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }
  
  // Initialize camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x", err);
    return;
  }
  
  // Adjust camera settings
  sensor_t * s = esp_camera_sensor_get();
  s->set_brightness(s, 0);     // -2 to 2
  s->set_contrast(s, 0);       // -2 to 2
  s->set_saturation(s, 0);     // -2 to 2
  s->set_special_effect(s, 0); // 0-6 (0=none)
  s->set_whitebal(s, 1);       // 0=disable, 1=enable
  s->set_awb_gain(s, 1);       // 0=disable, 1=enable
  s->set_wb_mode(s, 0);        // 0-4 (auto, sunny, cloudy, etc)
  s->set_exposure_ctrl(s, 1);  // 0=disable, 1=enable
  s->set_aec2(s, 0);           // 0=disable, 1=enable
  s->set_ae_level(s, 0);       // -2 to 2
  s->set_aec_value(s, 300);    // 0-1200
  s->set_gain_ctrl(s, 1);      // 0=disable, 1=enable
  s->set_agc_gain(s, 0);       // 0-30
  s->set_gainceiling(s, (gainceiling_t)0);  // 0-6
  s->set_bpc(s, 0);            // 0=disable, 1=enable
  s->set_wpc(s, 1);            // 0=disable, 1=enable
  s->set_raw_gma(s, 1);        // 0=disable, 1=enable
  s->set_lenc(s, 1);           // 0=disable, 1=enable
  s->set_hmirror(s, 0);        // 0=disable, 1=enable
  s->set_vflip(s, 0);          // 0=disable, 1=enable
  s->set_dcw(s, 1);            // 0=disable, 1=enable
  s->set_colorbar(s, 0);       // 0=disable, 1=enable
  
  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("Camera Stream URL: http://");
  Serial.println(WiFi.localIP());
  
  // Start web server
  startCameraServer();
}

void loop() {
  delay(10000);
}

void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  
  httpd_uri_t index_uri = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };
  
  httpd_handle_t camera_httpd = NULL;
  if (httpd_start(&camera_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(camera_httpd, &index_uri);
  }
}

static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t * fb = NULL;
  esp_err_t res = ESP_OK;
  size_t _jpg_buf_len;
  uint8_t * _jpg_buf;
  char * part_buf[64];
  
  static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";
  static const char* _STREAM_BOUNDARY = "\r\n--frame\r\n";
  static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";
  
  res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  if(res != ESP_OK){
    return res;
  }
  
  while(true){
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      res = ESP_FAIL;
      break;
    }
    
    if(fb->format != PIXFORMAT_JPEG){
      bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
      if(!jpeg_converted){
        Serial.println("JPEG compression failed");
        esp_camera_fb_return(fb);
        res = ESP_FAIL;
      }
    } else {
      _jpg_buf_len = fb->len;
      _jpg_buf = fb->buf;
    }
    
    if(res == ESP_OK){
      res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
    }
    if(res == ESP_OK){
      size_t hlen = snprintf((char *)part_buf, 64, _STREAM_PART, _jpg_buf_len);
      res = httpd_resp_send_chunk(req, (const char *)part_buf, hlen);
    }
    if(res == ESP_OK){
      res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
    }
    
    if(fb->format != PIXFORMAT_JPEG){
      free(_jpg_buf);
    }
    esp_camera_fb_return(fb);
    
    if(res != ESP_OK){
      break;
    }
  }
  
  return res;
}
```

**Access**: Open browser → `http://[ESP32_IP_ADDRESS]`

---

## 🔒 Project 2: Motion Detection Security Camera

### Features

- Detects motion using PIR sensor
- Captures photo when motion detected
- Saves to microSD card
- Sends notification (Telegram/email)

### Code additions

```cpp
#include <SD_MMC.h>

#define PIR_PIN 12
#define FLASH_LED 4

bool motionDetected = false;
unsigned long lastMotion = 0;
int photoCount = 0;

void IRAM_ATTR detectMotion() {
  motionDetected = true;
}

void setup() {
  // ... previous setup code ...
  
  // Setup PIR
  pinMode(PIR_PIN, INPUT);
  attachInterrupt(PIR_PIN, detectMotion, RISING);
  
  // Setup flash LED
  pinMode(FLASH_LED, OUTPUT);
  digitalWrite(FLASH_LED, LOW);
  
  // Initialize SD card
  if(!SD_MMC.begin()){
    Serial.println("SD Card Mount Failed");
    return;
  }
  
  Serial.println("Motion detection ready!");
}

void loop() {
  if (motionDetected && (millis() - lastMotion > 5000)) {  // 5 second cooldown
    Serial.println("Motion detected! Taking photo...");
    
    // Flash LED on
    digitalWrite(FLASH_LED, HIGH);
    delay(100);
    
    // Capture photo
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      digitalWrite(FLASH_LED, LOW);
      return;
    }
    
    // Flash LED off
    digitalWrite(FLASH_LED, LOW);
    
    // Save to SD card
    String filename = "/motion_" + String(photoCount) + ".jpg";
    File file = SD_MMC.open(filename.c_str(), FILE_WRITE);
    if (file) {
      file.write(fb->buf, fb->len);
      file.close();
      Serial.printf("Saved: %s\n", filename.c_str());
      photoCount++;
      
      // TODO: Send Telegram notification
      // sendTelegramPhoto(fb);
    }
    
    esp_camera_fb_return(fb);
    
    motionDetected = false;
    lastMotion = millis();
  }
  
  delay(100);
}
```

---

## 📸 Project 3: Timelapse Camera

### Features

- Captures photo every X seconds/minutes
- Saves to microSD card with timestamp
- Battery-powered with deep sleep
- Can run for weeks on single battery

### Code

```cpp
#include <SD_MMC.h>
#include <time.h>

#define TIMELAPSE_INTERVAL 60  // seconds between photos

RTC_DATA_ATTR int bootCount = 0;
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = -28800;  // PST
const int daylightOffset_sec = 3600;

void setup() {
  Serial.begin(115200);
  
  bootCount++;
  Serial.printf("Boot number: %d\n", bootCount);
  
  // Initialize camera
  // ... camera init code ...
  
  // Initialize SD card
  if(!SD_MMC.begin()){
    Serial.println("SD Card Mount Failed");
    return;
  }
  
  // Connect to WiFi (for time sync)
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  // Get time from NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  
  // Capture photo
  captureTimelapse();
  
  // Enter deep sleep
  esp_sleep_enable_timer_wakeup(TIMELAPSE_INTERVAL * 1000000ULL);
  Serial.println("Going to sleep...");
  delay(100);
  esp_deep_sleep_start();
}

void loop() {
  // Never reached (deep sleep resets)
}

void captureTimelapse() {
  // Get timestamp
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return;
  }
  
  char filename[32];
  strftime(filename, sizeof(filename), "/timelapse/%Y%m%d_%H%M%S.jpg", &timeinfo);
  
  // Capture photo
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    return;
  }
  
  // Save to SD
  File file = SD_MMC.open(filename, FILE_WRITE);
  if (file) {
    file.write(fb->buf, fb->len);
    file.close();
    Serial.printf("Saved: %s (%d bytes)\n", filename, fb->len);
  }
  
  esp_camera_fb_return(fb);
}
```

**Create video from images**:

```bash
ffmpeg -framerate 30 -pattern_type glob -i 'timelapse/*.jpg' -c:v libx264 -pix_fmt yuv420p timelapse.mp4
```

---

## 🤖 Project 4: Face Detection

### ESP32-CAM has hardware face detection!

```cpp
void setup() {
  // ... camera init ...
  
  // Enable face detection
  sensor_t * s = esp_camera_sensor_get();
  s->set_framesize(s, FRAMESIZE_QVGA);  // Face detection works best at low res
  s->set_hmirror(s, 1);  // Optional: mirror image
  
  // Face detection settings
  mtmn_config_t mtmn_config = {0};
  mtmn_config.type = FAST;
  mtmn_config.min_face = 80;
  mtmn_config.pyramid = 0.707;
  mtmn_config.pyramid_times = 4;
  mtmn_config.p_threshold.score = 0.6;
  mtmn_config.p_threshold.nms = 0.7;
  mtmn_config.r_threshold.score = 0.7;
  mtmn_config.r_threshold.nms = 0.7;
  mtmn_config.r_threshold.candidate_number = 4;
  mtmn_config.o_threshold.score = 0.7;
  mtmn_config.o_threshold.nms = 0.4;
  mtmn_config.o_threshold.candidate_number = 1;
}

void loop() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    return;
  }
  
  // Detect faces
  dl_matrix3du_t *image_matrix = dl_matrix3du_alloc(1, fb->width, fb->height, 3);
  fmt2rgb888(fb->buf, fb->len, fb->format, image_matrix->item);
  
  box_array_t *boxes = face_detect(image_matrix, &mtmn_config);
  
  if (boxes) {
    Serial.printf("Detected %d faces\n", boxes->len);
    
    for (int i = 0; i < boxes->len; i++) {
      box_t *box = &boxes->box[i];
      Serial.printf("Face %d: x=%d, y=%d, w=%d, h=%d\n", 
                    i, box->box_p[0], box->box_p[1], 
                    box->box_p[2] - box->box_p[0], 
                    box->box_p[3] - box->box_p[1]);
    }
    
    free(boxes);
  }
  
  dl_matrix3du_free(image_matrix);
  esp_camera_fb_return(fb);
  
  delay(1000);
}
```

---

## 📱 Project 5: Telegram Bot Integration

### Send photos to Telegram when motion detected

```cpp
#include <UniversalTelegramBot.h>
#include <WiFiClientSecure.h>

#define BOT_TOKEN "YOUR_BOT_TOKEN"
#define CHAT_ID "YOUR_CHAT_ID"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

void sendTelegramPhoto(camera_fb_t * fb) {
  Serial.println("Sending photo to Telegram...");
  
  String sent = bot.sendPhotoByBinary(CHAT_ID, "image/jpeg", fb->len,
                                      fb->buf, "Motion detected!");
  
  if (sent) {
    Serial.println("Photo sent successfully!");
  } else {
    Serial.println("Failed to send photo");
  }
}

void sendTelegramMessage(String message) {
  bot.sendMessage(CHAT_ID, message, "");
}
```

**Setup**:

1. Create Telegram bot: Talk to @BotFather
2. Get bot token
3. Get your chat ID: Talk to @userinfobot
4. Add to code

---

## 💡 Advanced Features

### 1. Object Detection (TensorFlow Lite)

Use pre-trained models to detect:

- People
- Cars
- Animals
- Packages

**Model size**: <100 KB (fits on ESP32!)

---

### 2. License Plate Recognition

Capture car license plates automatically:

- OCR on ESP32 (limited)
- Send to cloud API (Google Vision, AWS Rekognition)

---

### 3. QR Code Scanner

Scan QR codes for:

- Access control
- Inventory management
- Ticketing systems

---

### 4. Multi-Camera System

Network multiple ESP32-CAMs:

- Different angles
- Central gateway aggregates streams
- Synchronized recording

---

## 🔋 Power Optimization

### Battery Life

**Active streaming**: 200-300 mA
**Deep sleep**: 10 µA

**Example** (timelapse, 1 photo/minute):
- Active: 5 seconds × 250 mA = 1.25 mAh
- Sleep: 55 seconds × 0.01 mA = 0.009 mAh
- **Total**: ~1.3 mAh per photo

**18650 battery** (3000 mAh):
- Photos: 3000 / 1.3 = **2,300 photos**
- At 1/minute: **38 hours**
- At 1/10 minutes: **380 hours = 16 days**

---

### Solar Powered

**6V 1W solar panel** + **18650 battery**:
- Generates ~150 mAh/day (sunny)
- Timelapse uses ~2 mAh/hour = 48 mAh/day
- **Net positive = infinite runtime!**

---

## 📊 Image Quality Comparison

| Resolution | Size | FPS | Use Case |
|------------|------|-----|----------|
| QVGA (320x240) | 10 KB | 60 | Face detection |
| VGA (640x480) | 30 KB | 30 | Streaming |
| SVGA (800x600) | 50 KB | 25 | Security |
| XGA (1024x768) | 80 KB | 20 | Photos |
| SXGA (1280x1024) | 150 KB | 15 | High quality |
| UXGA (1600x1200) | 250 KB | 10 | Max quality |

---

## 🎯 Project Ideas

1. **Wildlife camera** - Capture animals in backyard
2. **Parking monitor** - Detect when spot is free
3. **Package detector** - Alert when delivery arrives
4. **Pet feeder** - Dispense food when pet detected
5. **Plant growth timelapse** - Watch plants grow
6. **Traffic counter** - Count cars/bikes passing
7. **Door monitor** - Alert when door opens
8. **Baby monitor** - Watch baby with notifications
9. **Astrophotography** - Long-exposure moon/stars
10. **License plate reader** - Log vehicles entering

---

**📸 ESP32-CAM: $8 camera, infinite possibilities!**

*What will you build first?* 🚀
