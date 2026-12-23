/**
 * Telegram Bot Integration
 * Control ESP32 via Telegram messages
 * Receive alerts and sensor data
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <time.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* BOT_TOKEN = "YOUR_BOT_TOKEN";  // Get from @BotFather

// Authorized users (Telegram user IDs)
String authorizedUsers[] = {"123456789"};  // Add your Telegram ID
const int numAuthorizedUsers = 1;

// Control pins
#define LED_PIN 2
#define RELAY_PIN 25
#define SENSOR_PIN 34

// Many relay modules switch on when the pin is LOW. Set this to true for such a module.
#define RELAY_ACTIVE_LOW false

// Telegram keeps messages for up to a day while the board is offline. An older /relay_on is not obeyed.
const long MAX_COMMAND_AGE_S = 60;

// ============ GLOBALS ============
WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

unsigned long botLastTime = 0;
const unsigned long botDelay = 1000;

bool ledState = false;
bool relayState = false;
bool notificationsEnabled = true;

// ============ AUTHORIZATION ============
bool isAuthorized(String userId) {
  for (int i = 0; i < numAuthorizedUsers; i++) {
    if (userId == authorizedUsers[i]) {
      return true;
    }
  }
  return false;
}

// ============ RELAY ============
int relayLevel(bool on) {
  return on != RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void setRelay(bool on) {
  relayState = on;
  digitalWrite(RELAY_PIN, relayLevel(on));
}

// Returns an empty text if a message sent at this time may switch the relay on, otherwise the reason why not.
String whyTooOld(const String& messageDate) {
  long now = (long)time(nullptr);
  if (now < 1700000000L) return "the board's clock is not set yet. Try again in a moment.";
  long sent = messageDate.toInt();
  long age = now - sent;
  if (sent <= 0 || age > MAX_COMMAND_AGE_S || age < -MAX_COMMAND_AGE_S) {
    return "that message is too old. Send /relay_on again if you still want it.";
  }
  return "";
}

// ============ BOT COMMANDS ============
void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    String user_id = String(bot.messages[i].from_id);
    String text = bot.messages[i].text;
    String from_name = bot.messages[i].from_name;
    
    Serial.printf("📬 Message from %s: %s\n", from_name.c_str(), text.c_str());
    
    // Check authorization
    if (!isAuthorized(user_id)) {
      bot.sendMessage(chat_id, "⛔ Unauthorized. Contact admin.", "");
      Serial.println("⛔ Unauthorized user: " + user_id);
      continue;
    }
    
    // Process commands
    if (text == "/start") {
      String welcome = "👋 Welcome to ESP32 Bot!\n\n";
      welcome += "Available commands:\n";
      welcome += "/status - Get system status\n";
      welcome += "/led_on - Turn LED on\n";
      welcome += "/led_off - Turn LED off\n";
      welcome += "/relay_on - Turn relay on\n";
      welcome += "/relay_off - Turn relay off\n";
      welcome += "/sensor - Read sensor\n";
      welcome += "/temp - Get temperature\n";
      welcome += "/notify_on - Enable notifications\n";
      welcome += "/notify_off - Disable notifications\n";
      welcome += "/help - Show this message";
      
      bot.sendMessage(chat_id, welcome, "");
      
    } else if (text == "/help") {
      bot.sendMessage(chat_id, "Use /start to see all commands", "");
      
    } else if (text == "/status") {
      String status = "📊 System Status\n\n";
      status += "LED: " + String(ledState ? "ON 💡" : "OFF") + "\n";
      status += "Relay: " + String(relayState ? "ON ⚡" : "OFF") + "\n";
      status += "WiFi: " + String(WiFi.RSSI()) + " dBm\n";
      status += "Uptime: " + String(millis() / 1000) + " seconds\n";
      status += "Free heap: " + String(ESP.getFreeHeap()) + " bytes";
      
      bot.sendMessage(chat_id, status, "");
      
    } else if (text == "/led_on") {
      ledState = true;
      digitalWrite(LED_PIN, HIGH);
      bot.sendMessage(chat_id, "💡 LED turned ON", "");
      
    } else if (text == "/led_off") {
      ledState = false;
      digitalWrite(LED_PIN, LOW);
      bot.sendMessage(chat_id, "LED turned OFF", "");
      
    } else if (text == "/relay_on") {
      String problem = whyTooOld(bot.messages[i].date);
      if (problem.length() > 0) {
        bot.sendMessage(chat_id, "⚠️ Relay not turned on: " + problem, "");
      } else {
        setRelay(true);
        bot.sendMessage(chat_id, "⚡ Relay turned ON", "");
      }
      
    } else if (text == "/relay_off") {
      setRelay(false);  // Always obeyed, however old the message is
      bot.sendMessage(chat_id, "Relay turned OFF", "");
      
    } else if (text == "/sensor") {
      int sensorValue = analogRead(SENSOR_PIN);
      String msg = "📈 Sensor reading: " + String(sensorValue);
      bot.sendMessage(chat_id, msg, "");
      
    } else if (text == "/temp") {
      #ifdef ESP32
        float temp = temperatureRead();
        String msg = "🌡️ Temperature: " + String(temp, 1) + "°C";
        bot.sendMessage(chat_id, msg, "");
      #else
        bot.sendMessage(chat_id, "⚠️ Temperature sensor not available", "");
      #endif
      
    } else if (text == "/notify_on") {
      notificationsEnabled = true;
      bot.sendMessage(chat_id, "🔔 Notifications enabled", "");
      
    } else if (text == "/notify_off") {
      notificationsEnabled = false;
      bot.sendMessage(chat_id, "🔕 Notifications disabled", "");
      
    } else {
      bot.sendMessage(chat_id, "❓ Unknown command. Use /help", "");
    }
  }
}

// ============ NOTIFICATIONS ============
void sendAlert(String message) {
  if (!notificationsEnabled) return;
  
  for (int i = 0; i < numAuthorizedUsers; i++) {
    bot.sendMessage(authorizedUsers[i], "🚨 ALERT: " + message, "");
  }
  
  Serial.println("📤 Alert sent: " + message);
}

void sendNotification(String message) {
  if (!notificationsEnabled) return;
  
  for (int i = 0; i < numAuthorizedUsers; i++) {
    bot.sendMessage(authorizedUsers[i], message, "");
  }
  
  Serial.println("📤 Notification sent: " + message);
}

// ============ LONG MESSAGES ============
// The library cannot read a very long message, and then never gets past it. Everything behind it would wait too,
// even /relay_off. If the same message is still unread on 5 checks, it is skipped. Fewer could be a bad connection.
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
  if (id > 0 && timesSeen >= 5) {
    bot.last_message_received = id;
    Serial.println("⚠️ Skipped a message that is too long to read");
    
    // It may have been a /relay_off, for example sent as a reply to a long message. So switch off and say so.
    // The sender comes before the text, so it is in the part that was read.
    int from = answer.indexOf("\"from\":{\"id\":");
    String userId = from < 0 ? String("") : answer.substring(from + 13, answer.indexOf(",", from));
    if (isAuthorized(userId)) {
      setRelay(false);
      bot.sendMessage(userId, "⚠️ Your message was too long to read, so the relay is now OFF. "
                              "Send commands as a new message, not as a reply.", "");
    }
  }
  waitingId = id;
  return true;
}

// ============ SETUP ============
void setup() {
  // Relay off first. The level is set before the pin becomes an output, so the relay does not click on.
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🤖 Telegram Bot Integration");
  Serial.println("===========================\n");
  
  // Setup pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(SENSOR_PIN, INPUT);
  
  digitalWrite(LED_PIN, LOW);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Set the clock, so the age of a message can be checked
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  
#ifdef ESP32
  bot.maxMessageLength = 4000;  // The default of 1500 is too short for a command sent as a reply to a longer message
#endif
  
  // Secure connection for Telegram
  client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  
  // Test bot
  Serial.println("\n🤖 Testing bot connection...");
  String botName = bot.getMe() ? bot.userName : String("");
  
  if (botName.length() > 0) {
    Serial.println("✅ Bot: " + botName);
    Serial.println("\n📱 Ready! Send /start to your bot");
    
    // Send startup notification
    sendNotification("🚀 ESP32 is online!");
  } else {
    Serial.println("❌ Bot connection failed!");
    Serial.println("Check your BOT_TOKEN");
  }
}

// ============ LOOP ============
void loop() {
  // Check for new messages
  if (millis() - botLastTime > botDelay) {
    static int emptyPolls = 0;
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    
    if (numNewMessages) {
      emptyPolls = 0;
    } else if (++emptyPolls >= 10) {
      // While something is waiting, check again after the next poll
      emptyPolls = skipUnreadableMessage() ? 9 : 0;
    }
    
    while (numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    
    botLastTime = millis();
  }
  
  // Example: Send alert on sensor threshold
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 60000) {  // Check every minute
    int sensorValue = analogRead(SENSOR_PIN);
    
    if (sensorValue > 3000) {
      sendAlert("Sensor value high: " + String(sensorValue));
    }
    
    lastCheck = millis();
  }
}

/*
 * SETUP INSTRUCTIONS:
 * 
 * 1. Create Telegram Bot:
 *    - Open Telegram and search for @BotFather
 *    - Send /newbot
 *    - Follow instructions to create bot
 *    - Copy the bot token (looks like: 123456789:ABCdefGHIjklMNOpqrsTUVwxyz)
 * 
 * 2. Get Your Telegram User ID:
 *    - Search for @userinfobot in Telegram
 *    - Send /start to get your user ID
 *    - Add it to authorizedUsers array
 * 
 * 3. Configure:
 *    - Replace BOT_TOKEN with your token
 *    - Replace authorizedUsers with your ID
 * 
 * 4. Upload and test:
 *    - Open Telegram
 *    - Search for your bot name
 *    - Send /start
 * 
 * FEATURES:
 * - Secure (only authorized users)
 * - Remote control via chat
 * - Push notifications
 * - Sensor monitoring
 * - Status updates
 * 
 * APPLICATIONS:
 * - Home automation control
 * - Security alerts
 * - Sensor monitoring
 * - Remote diagnostics
 * - IoT device management
 * 
 * NOTES:
 * - Telegram API is free
 * - No port forwarding needed
 * - Works from anywhere
 * - Supports rich messages (photos, files)
 * - Can create custom keyboards
 */
