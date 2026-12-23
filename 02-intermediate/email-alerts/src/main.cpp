/**
 * Email Alerts (SMTP)
 * Send emails directly from ESP32/ESP8266
 * Gmail, Outlook, custom SMTP servers
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <ESP_Mail_Client.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP_Mail_Client.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// SMTP Configuration (Gmail example)
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465  // SSL port (or 587 for TLS)

// Email credentials
#define SENDER_EMAIL "your_email@gmail.com"
#define SENDER_PASSWORD "your_app_password"  // Use App Password for Gmail
#define RECIPIENT_EMAIL "recipient@example.com"

// Sensor pins
#define SENSOR_PIN 34
#define BUTTON_PIN 0

// ============ GLOBALS ============
SMTPSession smtp;
Session_Config config;

// ============ EMAIL FUNCTIONS ============
void setupSMTP() {
  smtp.debug(1);  // Enable debug output
  
  // Set session config
  config.server.host_name = SMTP_HOST;
  config.server.port = SMTP_PORT;
  config.login.email = SENDER_EMAIL;
  config.login.password = SENDER_PASSWORD;
  config.login.user_domain = "";
  
  // Set secure mode
  config.secure.mode = esp_mail_secure_mode_ssl_tls;
  
  // Set time
  config.time.ntp_server = F("pool.ntp.org,time.nist.gov");
  config.time.gmt_offset = 0;
  config.time.day_light_offset = 0;
}

bool sendEmail(String subject, String body, bool isHTML = false) {
  Serial.println("\n📧 Sending email...");
  
  // Create message
  SMTP_Message message;
  
  message.sender.name = "ESP32 Alert System";
  message.sender.email = SENDER_EMAIL;
  message.subject = subject;
  
  message.addRecipient("Recipient", RECIPIENT_EMAIL);
  
  if (isHTML) {
    message.html.content = body.c_str();
    message.html.charSet = "utf-8";
    message.html.transfer_encoding = Content_Transfer_Encoding::enc_7bit;
  } else {
    message.text.content = body.c_str();
    message.text.charSet = "utf-8";
    message.text.transfer_encoding = Content_Transfer_Encoding::enc_7bit;
  }
  
  message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_normal;
  
  // Connect and send
  if (!smtp.connect(&config)) {
    Serial.println("❌ SMTP Connection failed");
    return false;
  }
  
  if (!MailClient.sendMail(&smtp, &message)) {
    Serial.println("❌ Error sending email: " + smtp.errorReason());
    return false;
  }
  
  Serial.println("✅ Email sent successfully!");
  return true;
}

void sendAlertEmail(String alertType, String message) {
  String subject = "🚨 ESP32 Alert: " + alertType;
  
  String body = "<!DOCTYPE html><html><body style='font-family: Arial, sans-serif;'>";
  body += "<div style='background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; color: white;'>";
  body += "<h1>🚨 IoT Alert Notification</h1>";
  body += "</div>";
  body += "<div style='padding: 20px;'>";
  body += "<h2>Alert Type: " + alertType + "</h2>";
  body += "<p><strong>Message:</strong> " + message + "</p>";
  body += "<p><strong>Device:</strong> ESP32</p>";
  body += "<p><strong>Time:</strong> " + String(millis() / 1000) + " seconds since boot</p>";
  body += "<p><strong>IP Address:</strong> " + WiFi.localIP().toString() + "</p>";
  body += "<p><strong>Signal Strength:</strong> " + String(WiFi.RSSI()) + " dBm</p>";
  body += "</div>";
  body += "<div style='background: #f0f0f0; padding: 10px; text-align: center; color: #666;'>";
  body += "<small>Sent from ESP32 IoT Device</small>";
  body += "</div>";
  body += "</body></html>";
  
  sendEmail(subject, body, true);
}

void sendDailyReport() {
  Serial.println("\n📊 Generating daily report...");
  
  String subject = "📊 ESP32 Daily Report";
  
  String body = "<!DOCTYPE html><html><body style='font-family: Arial, sans-serif;'>";
  body += "<div style='background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; color: white;'>";
  body += "<h1>📊 Daily Status Report</h1>";
  body += "</div>";
  body += "<div style='padding: 20px;'>";
  body += "<h2>System Information</h2>";
  body += "<table style='width: 100%; border-collapse: collapse;'>";
  body += "<tr style='border-bottom: 1px solid #ddd;'><td style='padding: 10px;'><strong>Uptime</strong></td><td>" + String(millis() / 3600000) + " hours</td></tr>";
  body += "<tr style='border-bottom: 1px solid #ddd;'><td style='padding: 10px;'><strong>Free Heap</strong></td><td>" + String(ESP.getFreeHeap() / 1024) + " KB</td></tr>";
  body += "<tr style='border-bottom: 1px solid #ddd;'><td style='padding: 10px;'><strong>WiFi Signal</strong></td><td>" + String(WiFi.RSSI()) + " dBm</td></tr>";
  body += "<tr style='border-bottom: 1px solid #ddd;'><td style='padding: 10px;'><strong>IP Address</strong></td><td>" + WiFi.localIP().toString() + "</td></tr>";
  
  #ifdef ESP32
    body += "<tr style='border-bottom: 1px solid #ddd;'><td style='padding: 10px;'><strong>CPU Temp</strong></td><td>" + String(temperatureRead(), 1) + " °C</td></tr>";
  #endif
  
  body += "</table>";
  body += "<h2>Sensor Readings</h2>";
  body += "<p>Current sensor value: " + String(analogRead(SENSOR_PIN)) + "</p>";
  body += "</div>";
  body += "<div style='background: #f0f0f0; padding: 10px; text-align: center; color: #666;'>";
  body += "<small>Generated automatically by ESP32</small>";
  body += "</div>";
  body += "</body></html>";
  
  sendEmail(subject, body, true);
}

void sendStartupNotification() {
  String subject = "🚀 ESP32 Started";
  
  String body = "ESP32 device has started successfully!\n\n";
  body += "IP Address: " + WiFi.localIP().toString() + "\n";
  body += "MAC Address: " + WiFi.macAddress() + "\n";
  body += "Signal Strength: " + String(WiFi.RSSI()) + " dBm\n";
  
  sendEmail(subject, body, false);
}

// ============ SENSOR MONITORING ============
unsigned long lastCheck = 0;
const unsigned long CHECK_INTERVAL = 10000;
const int THRESHOLD = 3000;
bool alertSent = false;

void checkSensorAndAlert() {
  if (millis() - lastCheck >= CHECK_INTERVAL) {
    lastCheck = millis();
    
    int sensorValue = analogRead(SENSOR_PIN);
    Serial.println("📊 Sensor: " + String(sensorValue));
    
    if (sensorValue > THRESHOLD && !alertSent) {
      String msg = "Sensor threshold exceeded! Current value: " + String(sensorValue);
      sendAlertEmail("High Sensor Reading", msg);
      alertSent = true;
    } else if (sensorValue < THRESHOLD) {
      alertSent = false;
    }
  }
}

// ============ BUTTON HANDLING ============
unsigned long lastButtonPress = 0;
const unsigned long DEBOUNCE = 500;

void checkButton() {
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (millis() - lastButtonPress > DEBOUNCE) {
      lastButtonPress = millis();
      Serial.println("🔘 Button pressed - sending email...");
      sendAlertEmail("Button Press", "Boot button was pressed on the device.");
    }
  }
}

// ============ SERIAL COMMANDS ============
void handleSerialCommands() {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    
    if (command == "test") {
      sendAlertEmail("Test Alert", "This is a test email from ESP32");
      
    } else if (command == "report") {
      sendDailyReport();
      
    } else if (command == "startup") {
      sendStartupNotification();
      
    } else if (command == "help") {
      Serial.println("\n📋 Available commands:");
      Serial.println("  test    - Send test alert");
      Serial.println("  report  - Send daily report");
      Serial.println("  startup - Send startup notification");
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
  
  Serial.println("\n📧 Email Alert System (SMTP)");
  Serial.println("=============================\n");
  
  // Setup pins
  pinMode(SENSOR_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup SMTP
  setupSMTP();
  
  // Send startup notification
  Serial.println("\n🚀 Sending startup notification...");
  sendStartupNotification();
  
  Serial.println("\n✅ Ready!");
  Serial.println("Type 'help' for available commands");
  Serial.println("Press BOOT button to send test email\n");
}

// ============ LOOP ============
void loop() {
  checkButton();
  checkSensorAndAlert();
  handleSerialCommands();
}

/*
 * GMAIL SETUP:
 * 
 * 1. Enable 2-Factor Authentication:
 *    - Go to Google Account settings
 *    - Security → 2-Step Verification → Turn On
 * 
 * 2. Create App Password:
 *    - Security → 2-Step Verification
 *    - Scroll to "App passwords"
 *    - Select "Mail" and your device
 *    - Copy the 16-character password
 *    - Use this as SENDER_PASSWORD
 * 
 * 3. Configure code:
 *    - SENDER_EMAIL: your Gmail address
 *    - SENDER_PASSWORD: the app password (no spaces)
 *    - RECIPIENT_EMAIL: where to send alerts
 * 
 * OTHER EMAIL PROVIDERS:
 * 
 * Outlook/Hotmail:
 *   SMTP_HOST: smtp-mail.outlook.com
 *   SMTP_PORT: 587
 * 
 * Yahoo:
 *   SMTP_HOST: smtp.mail.yahoo.com
 *   SMTP_PORT: 587
 * 
 * Custom SMTP:
 *   Contact your email provider for settings
 * 
 * TROUBLESHOOTING:
 * - Check app password (16 chars, no spaces)
 * - Verify 2FA is enabled for Gmail
 * - Check firewall allows port 465/587
 * - Enable "Less secure apps" if needed
 * - Check spam folder for test emails
 * 
 * FEATURES:
 * - HTML formatted emails
 * - Sensor threshold alerts
 * - Daily reports
 * - Button triggered notifications
 * - Startup notifications
 * - Professional email templates
 * 
 * APPLICATIONS:
 * - Security alerts
 * - Sensor monitoring
 * - System health reports
 * - Critical notifications
 * - Remote diagnostics
 * 
 * BEST PRACTICES:
 * - Use app passwords (never main password)
 * - Rate limit emails (avoid spam)
 * - Include device info in emails
 * - Test thoroughly before deployment
 * - Consider email quotas (Gmail: 500/day)
 */
