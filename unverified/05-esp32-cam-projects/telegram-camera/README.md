# ESP32-CAM Telegram Photo Bot

Send photos to Telegram on demand or when motion is detected.

## platformio.ini

```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = arduino
monitor_speed = 115200
board_build.partitions = huge_app.csv
lib_deps = 
    witnessmenow/UniversalTelegramBot@^1.3.0
    bblanchon/ArduinoJson@^6.21.0
```

## Setup

1. Create bot via @BotFather on Telegram
2. Get your BOT_TOKEN
3. Get your CHAT_ID (message @userinfobot)

## Code

```cpp
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include "esp_camera.h"

// Credentials
const char* ssid = "YOUR_WIFI";
const char* password = "YOUR_PASS";
#define BOT_TOKEN "123456789:ABCdefGHIjklMNOpqrsTUVwxyz"
#define CHAT_ID "987654321"

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

// PIR Motion Sensor (optional)
#define PIR_PIN 13
volatile bool motionDetected = false;

void IRAM_ATTR onMotion() {
    motionDetected = true;
}

void setup() {
    Serial.begin(115200);
    
    // Init Camera
    initCamera();
    
    // Connect WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
    }
    
    secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
    
    // PIR Interrupt
    pinMode(PIR_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(PIR_PIN), onMotion, RISING);
    
    bot.sendMessage(CHAT_ID, "🤖 Camera Bot Online!", "");
}

void loop() {
    // Check for Telegram commands
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
        handleMessages(numNewMessages);
        numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    
    // Motion triggered photo
    if (motionDetected) {
        motionDetected = false;
        sendPhotoToTelegram("🚨 Motion Detected!");
    }
    
    delay(1000);
}

void handleMessages(int numNewMessages) {
    for (int i = 0; i < numNewMessages; i++) {
        String chat_id = bot.messages[i].chat_id;
        String text = bot.messages[i].text;
        
        if (text == "/photo" || text == "/capture") {
            sendPhotoToTelegram("📸 Here's your photo:");
        }
        else if (text == "/flash") {
            digitalWrite(4, !digitalRead(4)); // Toggle flash
            bot.sendMessage(chat_id, "💡 Flash toggled", "");
        }
        else if (text == "/start") {
            String welcome = "ESP32-CAM Bot\n";
            welcome += "/photo - Take photo\n";
            welcome += "/flash - Toggle flash\n";
            bot.sendMessage(chat_id, welcome, "");
        }
    }
}

void sendPhotoToTelegram(String caption) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return;
    
    bot.sendPhotoByBinary(CHAT_ID, "image/jpeg", fb->len, 
        [fb](uint8_t *buf, size_t maxLen) -> size_t {
            static size_t index = 0;
            size_t toSend = min(maxLen, fb->len - index);
            memcpy(buf, fb->buf + index, toSend);
            index += toSend;
            if (index >= fb->len) index = 0;
            return toSend;
        },
        nullptr, caption);
    
    esp_camera_fb_return(fb);
}
```

## Commands

| Command | Action |
|---------|--------|
| /photo  | Capture and send photo |
| /flash  | Toggle LED flash |
| /start  | Show help menu |
