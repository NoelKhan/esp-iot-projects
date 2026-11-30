# ESP32-CAM Smart Doorbell

Video doorbell with PIR detection, push notifications, and two-way audio.

## platformio.ini

```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = arduino
monitor_speed = 115200
board_build.partitions = huge_app.csv
lib_deps = 
    WiFi
    HTTPClient
    ESP32Servo
```

## Features

- Motion detection triggers recording
- Push notification via Pushover/IFTTT
- MJPEG stream to phone app
- Optional: Solenoid for electric door strike

## Hardware

| Component | GPIO |
|-----------|------|
| PIR Sensor | GPIO 13 |
| Doorbell Button | GPIO 12 |
| Door Lock Relay | GPIO 14 |
| Speaker (I2S) | GPIO 2 |
| Mic (I2S) | GPIO 15 |

## Code

```cpp
#include <WiFi.h>
#include <HTTPClient.h>
#include "esp_camera.h"

const char* ssid = "YOUR_WIFI";
const char* password = "YOUR_PASS";

// Pushover credentials
#define PUSHOVER_TOKEN "YOUR_APP_TOKEN"
#define PUSHOVER_USER "YOUR_USER_KEY"

#define PIR_PIN 13
#define BUTTON_PIN 12
#define RELAY_PIN 14

volatile bool motionAlert = false;
volatile bool buttonPressed = false;
unsigned long lastAlertTime = 0;
#define ALERT_COOLDOWN 30000 // 30 seconds

void IRAM_ATTR onMotion() {
    motionAlert = true;
}

void IRAM_ATTR onButton() {
    buttonPressed = true;
}

void setup() {
    Serial.begin(115200);
    
    pinMode(PIR_PIN, INPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, LOW);
    
    initCamera();
    connectWiFi();
    
    attachInterrupt(digitalPinToInterrupt(PIR_PIN), onMotion, RISING);
    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onButton, FALLING);
    
    startCameraServer();
    
    Serial.printf("Stream: http://%s:81/stream\n", WiFi.localIP().toString().c_str());
}

void loop() {
    unsigned long now = millis();
    
    if (buttonPressed) {
        buttonPressed = false;
        if (now - lastAlertTime > ALERT_COOLDOWN) {
            sendPushNotification("🔔 Doorbell pressed!", true);
            lastAlertTime = now;
        }
    }
    
    if (motionAlert) {
        motionAlert = false;
        if (now - lastAlertTime > ALERT_COOLDOWN) {
            sendPushNotification("👤 Motion at door", false);
            lastAlertTime = now;
        }
    }
    
    delay(100);
}

void sendPushNotification(String message, bool highPriority) {
    if (WiFi.status() != WL_CONNECTED) return;
    
    // Capture photo
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return;
    
    HTTPClient http;
    http.begin("https://api.pushover.net/1/messages.json");
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    String postData = "token=" + String(PUSHOVER_TOKEN);
    postData += "&user=" + String(PUSHOVER_USER);
    postData += "&message=" + message;
    postData += "&priority=" + String(highPriority ? 1 : 0);
    postData += "&sound=" + String(highPriority ? "pushover" : "none");
    
    int httpCode = http.POST(postData);
    http.end();
    
    esp_camera_fb_return(fb);
}

void unlockDoor(int duration_ms) {
    digitalWrite(RELAY_PIN, HIGH);
    delay(duration_ms);
    digitalWrite(RELAY_PIN, LOW);
}
```

## Web Interface Commands

- `/unlock` - Trigger door relay for 3 seconds
- `/stream` - Live MJPEG video
- `/capture` - Single frame JPEG
