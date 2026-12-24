/**
 * ESP32-CAM Telegram Camera Bot
 * Send photos via Telegram commands
 * Motion-triggered alerts
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Telegram Bot Token (from @BotFather)
#define BOT_TOKEN "YOUR_BOT_TOKEN"

// Allowed chat ID (your Telegram user ID from @userinfobot)
#define CHAT_ID "YOUR_CHAT_ID"

// GPIO pins
#define PIR_PIN           13
#define LED_GPIO_NUM       4
#define FLASH_LED          4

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
WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

unsigned long lastCheck = 0;
const unsigned long CHECK_INTERVAL = 1000;

bool flashEnabled = true;
bool motionAlerts = false;
volatile bool motionDetected = false;

int photosTaken = 0;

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
  return err == ESP_OK;
}

// ============ SEND PHOTO ============
// UniversalTelegramBot takes plain function pointers, so the frame is a global
camera_fb_t *photoFb = nullptr;
bool photoPending = false;

bool morePhotoData() {
  bool pending = photoPending;
  photoPending = false;
  return pending;
}

byte *photoBuffer() { return photoFb->buf; }
int photoLength() { return photoFb->len; }

bool sendPhoto(String chatId, String caption = "") {
  Serial.println("📸 Capturing photo...");
  
  // Flash on
  if (flashEnabled) {
    digitalWrite(FLASH_LED, HIGH);
    delay(100);
  }
  
  camera_fb_t *fb = esp_camera_fb_get();
  
  // Flash off
  if (flashEnabled) {
    digitalWrite(FLASH_LED, LOW);
  }
  
  if (!fb) {
    Serial.println("❌ Camera capture failed");
    bot.sendMessage(chatId, "❌ Camera capture failed", "");
    return false;
  }
  
  Serial.printf("📤 Sending photo (%d bytes)...\n", fb->len);
  
  // This call has no caption argument, so the caption goes first as a message
  if (caption.length() > 0) bot.sendMessage(chatId, caption, "");
  
  photoFb = fb;
  photoPending = true;
  String response = bot.sendPhotoByBinary(chatId, "image/jpeg", fb->len,
                                          morePhotoData, nullptr, photoBuffer, photoLength);
  bool success = response.indexOf("\"ok\":true") >= 0;
  
  photoFb = nullptr;
  esp_camera_fb_return(fb);
  
  if (success) {
    photosTaken++;
    Serial.println("✅ Photo sent!");
  } else {
    Serial.println("❌ Failed to send photo");
  }
  
  return success;
}

// ============ HANDLE MESSAGES ============
void handleMessages(int numMessages) {
  Serial.printf("📨 Processing %d messages\n", numMessages);
  
  for (int i = 0; i < numMessages; i++) {
    String chatId = String(bot.messages[i].chat_id);
    String text = bot.messages[i].text;
    String fromName = bot.messages[i].from_name;
    
    Serial.printf("   From %s: %s\n", fromName.c_str(), text.c_str());
    
    // Only respond to authorized user
    if (chatId != CHAT_ID) {
      bot.sendMessage(chatId, "⛔ Unauthorized", "");
      continue;
    }
    
    // Commands
    if (text == "/start" || text == "/help") {
      String welcome = "📷 *ESP32-CAM Bot*\n\n";
      welcome += "Commands:\n";
      welcome += "/photo - Take a photo\n";
      welcome += "/flash - Toggle flash\n";
      welcome += "/motion - Toggle motion alerts\n";
      welcome += "/status - Camera status\n";
      welcome += "/hd - High resolution\n";
      welcome += "/sd - Standard resolution\n";
      bot.sendMessage(chatId, welcome, "Markdown");
    }
    else if (text == "/photo" || text == "/pic" || text == "/snap") {
      sendPhoto(chatId, "📸 Photo from ESP32-CAM");
    }
    else if (text == "/flash") {
      flashEnabled = !flashEnabled;
      bot.sendMessage(chatId, flashEnabled ? "💡 Flash: ON" : "💡 Flash: OFF", "");
    }
    else if (text == "/motion") {
      motionAlerts = !motionAlerts;
      motionDetected = false;  // Motion from before does not count
      bot.sendMessage(chatId, motionAlerts ? "🚨 Motion alerts: ON" : "🚨 Motion alerts: OFF", "");
    }
    else if (text == "/status") {
      String status = "📊 *Status*\n\n";
      status += "📸 Photos taken: " + String(photosTaken) + "\n";
      status += "💡 Flash: " + String(flashEnabled ? "ON" : "OFF") + "\n";
      status += "🚨 Motion alerts: " + String(motionAlerts ? "ON" : "OFF") + "\n";
      status += "📶 WiFi: " + String(WiFi.RSSI()) + " dBm\n";
      status += "🧠 Free heap: " + String(ESP.getFreeHeap()) + "\n";
      status += "⏱️ Uptime: " + String(millis() / 60000) + " min\n";
      bot.sendMessage(chatId, status, "Markdown");
    }
    else if (text == "/hd") {
      sensor_t *s = esp_camera_sensor_get();
      s->set_framesize(s, FRAMESIZE_UXGA);
      bot.sendMessage(chatId, "📐 Resolution: HD (1600x1200)", "");
    }
    else if (text == "/sd") {
      sensor_t *s = esp_camera_sensor_get();
      s->set_framesize(s, FRAMESIZE_VGA);
      bot.sendMessage(chatId, "📐 Resolution: SD (640x480)", "");
    }
    else {
      bot.sendMessage(chatId, "❓ Unknown command. Try /help", "");
    }
  }
}

// ============ MOTION ISR ============
// The library cannot read a very long message, and then never gets past it. Everything behind it would wait too.
// If the same message is still unread on 5 checks, it is skipped. Fewer could be a bad connection.
// Returns true if a message is waiting.
bool skipUnreadableMessage() {
  static long waitingId = 0;
  static int timesSeen = 0;
  String answer = bot.sendGetToTelegram(
      bot.buildCommand("getUpdates?offset=" + String(bot.last_message_received + 1) + "&limit=1"));
  client.stop();  // The rest of a long answer must not end up in the next one
  
  int found = answer.indexOf("\"update_id\":");
  if (found < 0) {
    waitingId = 0;
    return false;
  }
  long id = answer.substring(found + 12).toInt();
  timesSeen = id == waitingId ? timesSeen + 1 : 1;
  waitingId = id;
  if (id > 0 && timesSeen >= 5) {
    bot.last_message_received = id;
    Serial.println("⚠️ Skipped a message that is too long to read");
    
    // The chat comes before the text, so it is in the part that was read. An ID can be too long for a number here.
    int chat = answer.indexOf("\"chat\":{\"id\":");
    if (chat >= 0 && answer.substring(chat + 13, answer.indexOf(",", chat)) == CHAT_ID) {
      bot.sendMessage(CHAT_ID, "⚠️ Your message was too long to read. Send commands as a new message, not as a reply.", "");
    }
  }
  return true;
}

void IRAM_ATTR motionISR() {
  motionDetected = true;
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📱 ESP32-CAM Telegram Bot");
  Serial.println("==========================");
  
  // Initialize pins
  pinMode(LED_GPIO_NUM, OUTPUT);
  pinMode(FLASH_LED, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  
  digitalWrite(LED_GPIO_NUM, LOW);
  digitalWrite(FLASH_LED, LOW);
  
  // Initialize camera
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  Serial.printf("   PSRAM: %s\n", psramFound() ? "Yes" : "No");
  
  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📶 Connecting to WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ Connected! IP: %s\n", WiFi.localIP().toString().c_str());
  
  bot.maxMessageLength = 4000;  // The default of 1500 is too short for a command sent as a reply to a longer message
  
  // Setup HTTPS client
  client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  
  // Motion interrupt
  attachInterrupt(digitalPinToInterrupt(PIR_PIN), motionISR, RISING);
  
  // Send startup message
  bot.sendMessage(CHAT_ID, "🟢 ESP32-CAM Bot Online!\n\nType /help for commands", "");
  
  Serial.println("\n✅ Bot ready! Waiting for commands...");
}

// ============ MAIN LOOP ============
void loop() {
  // Check for motion
  if (motionAlerts && motionDetected) {
    motionDetected = false;
    Serial.println("🚨 Motion detected!");
    bot.sendMessage(CHAT_ID, "🚨 *Motion Detected!*", "Markdown");
    sendPhoto(CHAT_ID, "🚨 Motion Alert");
    delay(5000);  // Cooldown
  }
  
  // Check for new messages
  unsigned long now = millis();
  if (now - lastCheck > CHECK_INTERVAL) {
    static int emptyPolls = 0;
    int numMessages = bot.getUpdates(bot.last_message_received + 1);
    
    if (numMessages) {
      emptyPolls = 0;
    } else if (++emptyPolls >= 10) {
      // While something is waiting, check again after the next poll
      emptyPolls = skipUnreadableMessage() ? 9 : 0;
    }
    
    while (numMessages) {
      handleMessages(numMessages);
      numMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    
    lastCheck = now;
  }
  
  delay(10);
}
