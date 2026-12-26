/**
 * ESP32-CAM Motion Capture
 * PIR sensor triggers photo capture to SD card
 * Optional email/Telegram notification
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "FS.h"
#include "SD_MMC.h"
#include <time.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* NTP_SERVER = "pool.ntp.org";

// GPIO pins
#define PIR_PIN           13   // GPIO13 for PIR sensor
#define LED_GPIO_NUM       4   // Flash LED

// Timing
#define COOLDOWN_MS     5000   // Minimum time between captures
#define FLASH_DURATION   100   // Flash on time in ms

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
unsigned long lastCapture = 0;
int captureCount = 0;
bool sdCardOK = false;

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
    config.frame_size = FRAMESIZE_UXGA;  // 1600x1200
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
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    return false;
  }
  
  return true;
}

// ============ SD CARD ============
bool initSDCard() {
  if (!SD_MMC.begin("/sdcard", true)) {  // 1-bit mode
    Serial.println("❌ SD Card mount failed");
    return false;
  }
  
  uint8_t cardType = SD_MMC.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("❌ No SD card attached");
    return false;
  }
  
  Serial.printf("✅ SD Card: %s, Size: %lluMB\n",
    cardType == CARD_MMC ? "MMC" : cardType == CARD_SD ? "SDSC" : "SDHC",
    SD_MMC.cardSize() / (1024 * 1024));
  
  // Create captures directory
  if (!SD_MMC.exists("/motion")) {
    SD_MMC.mkdir("/motion");
  }
  
  return true;
}

// ============ CAPTURE PHOTO ============
String capturePhoto(bool useFlash) {
  // Flash on
  if (useFlash) {
    digitalWrite(LED_GPIO_NUM, HIGH);
    delay(FLASH_DURATION);
  }
  
  camera_fb_t *fb = esp_camera_fb_get();
  
  // Flash off
  if (useFlash) {
    digitalWrite(LED_GPIO_NUM, LOW);
  }
  
  if (!fb) {
    Serial.println("❌ Camera capture failed");
    return "";
  }
  
  // Generate filename with timestamp
  struct tm timeinfo;
  char filename[64];
  
  if (getLocalTime(&timeinfo)) {
    strftime(filename, sizeof(filename), "/motion/%Y%m%d_%H%M%S.jpg", &timeinfo);
  } else {
    sprintf(filename, "/motion/capture_%06d.jpg", captureCount);
  }
  
  // Save to SD card
  File file = SD_MMC.open(filename, FILE_WRITE);
  if (!file) {
    Serial.println("❌ Failed to open file");
    esp_camera_fb_return(fb);
    return "";
  }
  
  size_t size = fb->len;  // fb must not be used after it is given back
  file.write(fb->buf, size);
  file.close();
  esp_camera_fb_return(fb);
  
  captureCount++;
  Serial.printf("📸 Saved: %s (%u bytes)\n", filename, (unsigned)size);
  
  return String(filename);
}

// ============ MOTION HANDLER ============
void IRAM_ATTR motionISR() {
  // Just set a flag, do capture in loop
}

volatile bool motionDetected = false;

void motionCallback() {
  motionDetected = true;
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📷 ESP32-CAM Motion Capture");
  Serial.println("============================");
  
  // Initialize pins
  pinMode(LED_GPIO_NUM, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  digitalWrite(LED_GPIO_NUM, LOW);
  
  // Initialize camera
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  
  // Initialize SD card
  sdCardOK = initSDCard();
  
  // Connect WiFi (for NTP time)
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📶 Connecting to WiFi");
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n✅ Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    
    // Sync time
    configTime(0, 0, NTP_SERVER);
    Serial.println("🕐 Time synced via NTP");
  } else {
    Serial.println("\n⚠️ WiFi failed - using counter for filenames");
  }
  
  // Setup motion interrupt
  attachInterrupt(digitalPinToInterrupt(PIR_PIN), motionCallback, RISING);
  
  Serial.println("\n🎯 Ready! Waiting for motion...");
  Serial.printf("   PIR sensor on GPIO%d\n", PIR_PIN);
  Serial.printf("   Cooldown: %dms\n", COOLDOWN_MS);
  
  // Take initial test photo
  Serial.println("\n📸 Taking test photo...");
  capturePhoto(true);
}

// ============ MAIN LOOP ============
void loop() {
  // Check for motion
  if (motionDetected || digitalRead(PIR_PIN) == HIGH) {
    motionDetected = false;
    
    unsigned long now = millis();
    if (now - lastCapture > COOLDOWN_MS) {
      Serial.println("\n🚨 Motion detected!");
      
      // Flash LED briefly to indicate detection
      digitalWrite(LED_GPIO_NUM, HIGH);
      delay(50);
      digitalWrite(LED_GPIO_NUM, LOW);
      
      if (sdCardOK) {
        // Capture multiple photos in burst mode
        Serial.println("📸 Capturing burst...");
        for (int i = 0; i < 3; i++) {
          capturePhoto(i == 0);  // Flash on first photo only
          delay(200);
        }
        Serial.printf("✅ Burst complete! Total captures: %d\n", captureCount);
      } else {
        Serial.println("⚠️ SD card not available");
      }
      
      lastCapture = now;
    }
  }
  
  delay(100);
}
