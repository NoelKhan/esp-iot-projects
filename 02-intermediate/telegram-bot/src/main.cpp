/**
 * Telegram Bot for Remote Monitoring & Control
 * Get notifications and control your ESP from anywhere!
 * 
 * Setup:
 * 1. Message @BotFather on Telegram
 * 2. Create new bot with /newbot
 * 3. Copy the token
 * 4. Get your chat ID from @userinfobot
 */

#include <Arduino.h>
#include <WiFiClientSecure.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Telegram Bot Token (from @BotFather)
#define BOT_TOKEN "123456789:ABCdefGHIjklMNOpqrsTUVwxyz"

// Your Telegram User ID (from @userinfobot)
#define CHAT_ID "123456789"

// ============ PINS ============
#define LED_PIN 2
#define RELAY_PIN 5

// ============ GLOBALS ============
WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

unsigned long lastBotCheck = 0;
const long botCheckInterval = 1000;  // Check every second

bool ledState = false;
bool relayState = false;

// ============ HANDLE MESSAGES ============
void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text = bot.messages[i].text;
    String from_name = bot.messages[i].from_name;
    
    Serial.printf("📩 From %s: %s\n", from_name.c_str(), text.c_str());
    
    // Security: Only respond to authorized user
    if (chat_id != CHAT_ID) {
      bot.sendMessage(chat_id, "⛔ Unauthorized user", "");
      continue;
    }
    
    // ---- COMMANDS ----
    if (text == "/start" || text == "/help") {
      String welcome = "🤖 *ESP IoT Bot*\n\n";
      welcome += "Available commands:\n";
      welcome += "/status - Get device status\n";
      welcome += "/led\\_on - Turn LED on\n";
      welcome += "/led\\_off - Turn LED off\n";
      welcome += "/relay\\_on - Turn relay on\n";
      welcome += "/relay\\_off - Turn relay off\n";
      welcome += "/temp - Get temperature\n";
      welcome += "/restart - Restart device\n";
      bot.sendMessage(chat_id, welcome, "Markdown");
    }
    
    else if (text == "/status") {
      String status = "📊 *Device Status*\n\n";
      status += "💡 LED: " + String(ledState ? "ON" : "OFF") + "\n";
      status += "⚡ Relay: " + String(relayState ? "ON" : "OFF") + "\n";
      status += "📶 WiFi: " + String(WiFi.RSSI()) + " dBm\n";
      status += "🔋 Free Heap: " + String(ESP.getFreeHeap()) + " bytes\n";
      status += "⏱️ Uptime: " + String(millis() / 1000) + " seconds\n";
      status += "🌐 IP: " + WiFi.localIP().toString();
      bot.sendMessage(chat_id, status, "Markdown");
    }
    
    else if (text == "/led_on") {
      ledState = true;
      digitalWrite(LED_PIN, HIGH);
      bot.sendMessage(chat_id, "💡 LED turned ON", "");
    }
    
    else if (text == "/led_off") {
      ledState = false;
      digitalWrite(LED_PIN, LOW);
      bot.sendMessage(chat_id, "💡 LED turned OFF", "");
    }
    
    else if (text == "/relay_on") {
      relayState = true;
      digitalWrite(RELAY_PIN, HIGH);
      bot.sendMessage(chat_id, "⚡ Relay turned ON", "");
    }
    
    else if (text == "/relay_off") {
      relayState = false;
      digitalWrite(RELAY_PIN, LOW);
      bot.sendMessage(chat_id, "⚡ Relay turned OFF", "");
    }
    
    else if (text == "/temp") {
      // Simulate temperature (replace with actual sensor)
      float temp = 22.5 + (random(-20, 20) / 10.0);
      float hum = 55.0 + (random(-100, 100) / 10.0);
      String msg = "🌡️ Temperature: " + String(temp, 1) + "°C\n";
      msg += "💧 Humidity: " + String(hum, 1) + "%";
      bot.sendMessage(chat_id, msg, "");
    }
    
    else if (text == "/restart") {
      bot.sendMessage(chat_id, "🔄 Restarting...", "");
      delay(1000);
      ESP.restart();
    }
    
    else {
      bot.sendMessage(chat_id, "❓ Unknown command. Use /help", "");
    }
  }
}

// ============ SEND ALERT ============
void sendAlert(String message) {
  bot.sendMessage(CHAT_ID, "🚨 " + message, "");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🤖 Telegram Bot Controller");
  Serial.println("==========================\n");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Configure SSL (required for Telegram API)
  #ifdef ESP32
    secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  #elif defined(ESP8266)
    secured_client.setInsecure();  // Less secure but works on ESP8266
  #endif
  
  // Send startup notification
  sendAlert("Device started!\nIP: " + WiFi.localIP().toString());
  
  Serial.println("✅ Bot ready! Message your bot on Telegram.");
}

// ============ LOOP ============
void loop() {
  // Check for new messages
  if (millis() - lastBotCheck > botCheckInterval) {
    lastBotCheck = millis();
    
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    
    while (numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
  }
  
  // Example: Send alert on condition
  // if (someCondition) {
  //   sendAlert("Motion detected!");
  // }
}
