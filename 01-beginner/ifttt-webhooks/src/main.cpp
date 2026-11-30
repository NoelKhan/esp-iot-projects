/**
 * IFTTT Webhooks Integration
 * Trigger IFTTT applets from ESP32/ESP8266
 * Connect to 700+ services (Gmail, Sheets, Twitter, etc.)
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <HTTPClient.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClient.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* IFTTT_KEY = "YOUR_IFTTT_WEBHOOKS_KEY";

// Sensor/button pins
#define BUTTON_PIN 0      // Boot button on most boards
#define SENSOR_PIN 34     // Analog sensor
#define LED_PIN 2         // Status LED

// ============ IFTTT FUNCTIONS ============
bool sendIFTTTEvent(String eventName, String value1 = "", String value2 = "", String value3 = "") {
  HTTPClient http;
  
  String url = "http://maker.ifttt.com/trigger/" + eventName + "/with/key/" + IFTTT_KEY;
  
  Serial.println("📤 Sending to IFTTT: " + eventName);
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  // Build JSON payload
  String payload = "{";
  if (value1 != "") payload += "\"value1\":\"" + value1 + "\"";
  if (value2 != "") payload += ",\"value2\":\"" + value2 + "\"";
  if (value3 != "") payload += ",\"value3\":\"" + value3 + "\"";
  payload += "}";
  
  int httpCode = http.POST(payload);
  
  if (httpCode > 0) {
    String response = http.getString();
    Serial.println("✅ Response: " + response);
    http.end();
    return true;
  } else {
    Serial.println("❌ Error: " + String(httpCode));
    http.end();
    return false;
  }
}

// ============ EXAMPLE TRIGGERS ============

void sendButtonPress() {
  Serial.println("\n🔘 Button pressed!");
  
  digitalWrite(LED_PIN, HIGH);
  
  // Trigger IFTTT event with timestamp
  String timestamp = String(millis() / 1000) + " seconds";
  
  if (sendIFTTTEvent("button_pressed", timestamp, WiFi.localIP().toString())) {
    Serial.println("✅ Notification sent!");
  }
  
  digitalWrite(LED_PIN, LOW);
}

void sendSensorAlert(int sensorValue) {
  Serial.println("\n🚨 Sensor threshold exceeded!");
  
  digitalWrite(LED_PIN, HIGH);
  
  String value = "Sensor: " + String(sensorValue);
  String time = String(millis() / 1000) + "s";
  
  if (sendIFTTTEvent("sensor_alert", value, time)) {
    Serial.println("✅ Alert sent!");
  }
  
  digitalWrite(LED_PIN, LOW);
}

void sendDailyReport() {
  Serial.println("\n📊 Sending daily report...");
  
  // Collect statistics
  String uptime = String(millis() / 3600000) + " hours";
  String freeHeap = String(ESP.getFreeHeap() / 1024) + " KB";
  String wifiSignal = String(WiFi.RSSI()) + " dBm";
  
  if (sendIFTTTEvent("daily_report", uptime, freeHeap, wifiSignal)) {
    Serial.println("✅ Report sent!");
  }
}

void sendEmailNotification(String subject, String body) {
  Serial.println("\n📧 Sending email...");
  
  if (sendIFTTTEvent("send_email", subject, body)) {
    Serial.println("✅ Email queued!");
  }
}

void logToGoogleSheets(String data) {
  Serial.println("\n📊 Logging to Google Sheets...");
  
  String timestamp = String(millis() / 1000);
  
  if (sendIFTTTEvent("log_to_sheets", timestamp, data)) {
    Serial.println("✅ Data logged!");
  }
}

void sendTweet(String message) {
  Serial.println("\n🐦 Tweeting...");
  
  if (sendIFTTTEvent("send_tweet", message)) {
    Serial.println("✅ Tweet sent!");
  }
}

void sendDiscordMessage(String message) {
  Serial.println("\n💬 Sending to Discord...");
  
  if (sendIFTTTEvent("discord_message", message)) {
    Serial.println("✅ Discord message sent!");
  }
}

void triggerSmartHome(String device, String action) {
  Serial.println("\n🏠 Controlling smart home...");
  
  if (sendIFTTTEvent("smart_home", device, action)) {
    Serial.println("✅ Command sent!");
  }
}

// ============ BUTTON HANDLING ============
unsigned long lastButtonPress = 0;
const unsigned long DEBOUNCE_DELAY = 500;

void checkButton() {
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (millis() - lastButtonPress > DEBOUNCE_DELAY) {
      lastButtonPress = millis();
      sendButtonPress();
    }
  }
}

// ============ SENSOR MONITORING ============
unsigned long lastSensorCheck = 0;
const unsigned long SENSOR_INTERVAL = 10000;  // Check every 10 seconds
const int SENSOR_THRESHOLD = 3000;
bool alertSent = false;

void checkSensor() {
  if (millis() - lastSensorCheck >= SENSOR_INTERVAL) {
    lastSensorCheck = millis();
    
    int sensorValue = analogRead(SENSOR_PIN);
    Serial.println("📊 Sensor: " + String(sensorValue));
    
    // Send alert if threshold exceeded
    if (sensorValue > SENSOR_THRESHOLD && !alertSent) {
      sendSensorAlert(sensorValue);
      alertSent = true;
    } else if (sensorValue < SENSOR_THRESHOLD) {
      alertSent = false;  // Reset alert
    }
  }
}

// ============ SERIAL COMMANDS ============
void handleSerialCommands() {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    
    if (command == "button") {
      sendButtonPress();
      
    } else if (command == "alert") {
      sendSensorAlert(analogRead(SENSOR_PIN));
      
    } else if (command == "report") {
      sendDailyReport();
      
    } else if (command == "email") {
      sendEmailNotification("ESP32 Test", "This is a test email from ESP32");
      
    } else if (command == "sheets") {
      logToGoogleSheets("Test data: " + String(random(100, 999)));
      
    } else if (command == "tweet") {
      sendTweet("Hello from ESP32! #IoT #Maker");
      
    } else if (command == "discord") {
      sendDiscordMessage("ESP32 is online! 🚀");
      
    } else if (command == "lights") {
      triggerSmartHome("lights", "toggle");
      
    } else if (command == "help") {
      Serial.println("\n📋 Available commands:");
      Serial.println("  button  - Trigger button press event");
      Serial.println("  alert   - Send sensor alert");
      Serial.println("  report  - Send daily report");
      Serial.println("  email   - Send test email");
      Serial.println("  sheets  - Log to Google Sheets");
      Serial.println("  tweet   - Send test tweet");
      Serial.println("  discord - Send Discord message");
      Serial.println("  lights  - Toggle smart lights");
      Serial.println("  help    - Show this message\n");
      
    } else {
      Serial.println("❓ Unknown command. Type 'help' for commands.");
    }
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔗 IFTTT Webhooks Integration");
  Serial.println("==============================\n");
  
  // Setup pins
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(SENSOR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Send startup notification
  Serial.println("\n🚀 Sending startup notification...");
  sendIFTTTEvent("esp32_started", "Device online", WiFi.localIP().toString());
  
  Serial.println("\n✅ Ready!");
  Serial.println("Type 'help' for available commands");
  Serial.println("Press BOOT button to trigger event\n");
}

// ============ LOOP ============
void loop() {
  checkButton();
  checkSensor();
  handleSerialCommands();
}

/*
 * IFTTT SETUP INSTRUCTIONS:
 * 
 * 1. Create IFTTT Account:
 *    - Go to https://ifttt.com
 *    - Sign up for free account
 * 
 * 2. Get Webhooks Key:
 *    - Go to https://ifttt.com/maker_webhooks
 *    - Click "Documentation"
 *    - Copy your key (looks like: abc123xyz...)
 *    - Add it to IFTTT_KEY above
 * 
 * 3. Create Applets:
 *    a) Button Press → Gmail:
 *       - IF: Webhooks "button_pressed"
 *       - THEN: Gmail "Send email"
 *       - Subject: "ESP32 Button Pressed"
 *       - Body: "{{Value1}} at {{OccurredAt}}"
 *    
 *    b) Sensor Alert → Phone Notification:
 *       - IF: Webhooks "sensor_alert"
 *       - THEN: Notifications "Send notification"
 *       - Message: "{{Value1}} - {{Value2}}"
 *    
 *    c) Daily Report → Google Sheets:
 *       - IF: Webhooks "daily_report"
 *       - THEN: Google Sheets "Add row"
 *       - Columns: {{Value1}}, {{Value2}}, {{Value3}}
 * 
 * 4. Test:
 *    - Upload this code
 *    - Open Serial Monitor
 *    - Type "button" or press BOOT button
 *    - Check IFTTT applet triggered
 * 
 * AVAILABLE SERVICES (700+):
 * - Email: Gmail, Outlook
 * - Storage: Google Drive, Dropbox, OneDrive
 * - Sheets: Google Sheets, Excel
 * - Social: Twitter, Instagram, Facebook
 * - Messaging: Discord, Telegram, Slack
 * - Smart Home: Philips Hue, SmartThings
 * - Calendar: Google Calendar
 * - And many more!
 * 
 * TIPS:
 * - Free tier: 2 applets
 * - Pro: Unlimited applets ($5/month)
 * - Use value1, value2, value3 for data
 * - Add {{OccurredAt}} for timestamps
 * - Test with IFTTT mobile app
 */
