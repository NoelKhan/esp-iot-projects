/**
 * Cellular IoT Gateway (SIM800L/SIM7000)
 * Send data via 2G/4G/LTE when WiFi unavailable
 * SMS alerts and HTTP/MQTT over cellular
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// SIM800L/SIM7000 (UART)
#define SIM_RX 16
#define SIM_TX 17
#define SIM_BAUD 9600

// APN settings (carrier specific)
const char* APN = "internet";           // e.g., "internet", "hologram"
const char* APN_USER = "";
const char* APN_PASS = "";

// SMS alert number
const char* ALERT_NUMBER = "+1234567890";

// HTTP endpoint
const char* HTTP_SERVER = "api.thingspeak.com";
const char* HTTP_API_KEY = "YOUR_API_KEY";

// ============ GLOBALS ============
HardwareSerial simSerial(1);

bool cellularConnected = false;
bool wifiConnected = false;
int signalStrength = 0;

// ============ AT COMMAND FUNCTIONS ============
String sendATCommand(String command, unsigned long timeout = 1000) {
  simSerial.println(command);
  
  unsigned long start = millis();
  String response = "";
  
  while (millis() - start < timeout) {
    while (simSerial.available()) {
      char c = simSerial.read();
      response += c;
    }
    
    if (response.indexOf("OK") >= 0 || 
        response.indexOf("ERROR") >= 0 ||
        response.indexOf(">") >= 0) {
      break;
    }
  }
  
  Serial.print("AT: " + command);
  Serial.println(" → " + response);
  
  return response;
}

bool waitForResponse(String expected, unsigned long timeout = 10000) {
  unsigned long start = millis();
  String response = "";
  
  while (millis() - start < timeout) {
    while (simSerial.available()) {
      response += (char)simSerial.read();
    }
    
    if (response.indexOf(expected) >= 0) {
      return true;
    }
  }
  
  return false;
}

// ============ CELLULAR SETUP ============
bool initCellular() {
  Serial.println("\n📡 Initializing cellular module...");
  
  // Test communication
  for (int i = 0; i < 3; i++) {
    String resp = sendATCommand("AT");
    if (resp.indexOf("OK") >= 0) {
      Serial.println("✅ Module responding");
      break;
    }
    delay(1000);
  }
  
  // Check SIM card
  String resp = sendATCommand("AT+CPIN?");
  if (resp.indexOf("READY") < 0) {
    Serial.println("❌ No SIM card or PIN required");
    return false;
  }
  Serial.println("✅ SIM card ready");
  
  // Check network registration
  Serial.print("📶 Waiting for network");
  for (int i = 0; i < 30; i++) {
    resp = sendATCommand("AT+CREG?");
    if (resp.indexOf(",1") >= 0 || resp.indexOf(",5") >= 0) {
      Serial.println(" ✅");
      break;
    }
    Serial.print(".");
    delay(1000);
  }
  
  // Get signal strength
  resp = sendATCommand("AT+CSQ");
  int csqStart = resp.indexOf("+CSQ: ") + 6;
  if (csqStart >= 6) {
    signalStrength = resp.substring(csqStart, resp.indexOf(",", csqStart)).toInt();
    Serial.printf("📶 Signal: %d/31 (%d%%)\n", signalStrength, signalStrength * 100 / 31);
  }
  
  // Configure GPRS
  Serial.println("🌐 Configuring GPRS...");
  sendATCommand("AT+SAPBR=3,1,\"CONTYPE\",\"GPRS\"");
  sendATCommand("AT+SAPBR=3,1,\"APN\",\"" + String(APN) + "\"");
  
  if (strlen(APN_USER) > 0) {
    sendATCommand("AT+SAPBR=3,1,\"USER\",\"" + String(APN_USER) + "\"");
    sendATCommand("AT+SAPBR=3,1,\"PWD\",\"" + String(APN_PASS) + "\"");
  }
  
  // Open GPRS context
  resp = sendATCommand("AT+SAPBR=1,1", 10000);
  if (resp.indexOf("OK") >= 0) {
    Serial.println("✅ GPRS connected");
    cellularConnected = true;
    return true;
  }
  
  Serial.println("❌ GPRS connection failed");
  return false;
}

// ============ SMS FUNCTIONS ============
bool sendSMS(const char* number, String message) {
  Serial.printf("📤 Sending SMS to %s...\n", number);
  
  sendATCommand("AT+CMGF=1");  // Text mode
  delay(100);
  
  String cmd = "AT+CMGS=\"" + String(number) + "\"";
  String resp = sendATCommand(cmd);
  
  if (resp.indexOf(">") >= 0) {
    simSerial.print(message);
    simSerial.write(26);  // Ctrl+Z
    
    if (waitForResponse("OK", 10000)) {
      Serial.println("✅ SMS sent");
      return true;
    }
  }
  
  Serial.println("❌ SMS failed");
  return false;
}

void checkIncomingSMS() {
  String resp = sendATCommand("AT+CMGL=\"ALL\"");
  
  if (resp.indexOf("+CMGL:") >= 0) {
    Serial.println("📬 New SMS:");
    Serial.println(resp);
    
    // Parse and handle SMS commands
    if (resp.indexOf("STATUS") >= 0) {
      String status = "ESP32 Status:\n";
      status += "WiFi: " + String(wifiConnected ? "ON" : "OFF") + "\n";
      status += "Cellular: " + String(cellularConnected ? "ON" : "OFF") + "\n";
      status += "Signal: " + String(signalStrength) + "/31";
      
      sendSMS(ALERT_NUMBER, status);
    }
    
    // Delete read messages
    sendATCommand("AT+CMGD=1,4");  // Delete all
  }
}

// ============ HTTP FUNCTIONS ============
bool sendHTTPData(String data) {
  Serial.println("🌐 Sending HTTP data...");
  
  // Initialize HTTP
  sendATCommand("AT+HTTPINIT");
  sendATCommand("AT+HTTPPARA=\"CID\",1");
  
  String url = "http://" + String(HTTP_SERVER) + "/update?api_key=" + 
               String(HTTP_API_KEY) + "&field1=" + data;
  
  sendATCommand("AT+HTTPPARA=\"URL\",\"" + url + "\"");
  
  String resp = sendATCommand("AT+HTTPACTION=0", 10000);  // GET request
  
  if (waitForResponse("+HTTPACTION:", 10000)) {
    sendATCommand("AT+HTTPREAD");
    sendATCommand("AT+HTTPTERM");
    Serial.println("✅ HTTP data sent");
    return true;
  }
  
  sendATCommand("AT+HTTPTERM");
  Serial.println("❌ HTTP failed");
  return false;
}

// ============ DATA TRANSMISSION ============
void sendData(float temperature, float humidity) {
  bool sent = false;
  
  // Try WiFi first
  if (wifiConnected) {
    Serial.println("📡 Sending via WiFi...");
    // Use WiFiClient for HTTP request
    // sent = sendViaWiFi(temperature, humidity);
  }
  
  // Fallback to cellular
  if (!sent && cellularConnected) {
    Serial.println("📡 Sending via cellular...");
    String data = String(temperature) + "&field2=" + String(humidity);
    sent = sendHTTPData(data);
  }
  
  if (!sent) {
    Serial.println("⚠️ No connectivity - data queued");
    // Store in SPIFFS/SD card for later
  }
}

void sendAlert(String message) {
  if (cellularConnected) {
    sendSMS(ALERT_NUMBER, message);
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n📱 Cellular IoT Gateway");
  Serial.println("========================\n");
  
  // Initialize cellular module
  simSerial.begin(SIM_BAUD, SERIAL_8N1, SIM_RX, SIM_TX);
  delay(3000);  // Wait for module to boot
  
  if (initCellular()) {
    sendSMS(ALERT_NUMBER, "ESP32 Online - Cellular Ready");
  }
  
  // Try WiFi (optional)
  Serial.print("\nTrying WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  for (int i = 0; i < 20; i++) {
    if (WiFi.status() == WL_CONNECTED) {
      wifiConnected = true;
      Serial.println("\n✅ WiFi connected: " + WiFi.localIP().toString());
      break;
    }
    Serial.print(".");
    delay(500);
  }
  
  if (!wifiConnected) {
    Serial.println("\n⚠️ WiFi unavailable - using cellular only");
  }
  
  Serial.println("\n✅ System ready");
  Serial.println("   Primary: " + String(wifiConnected ? "WiFi" : "Cellular"));
  Serial.println("   Fallback: " + String(cellularConnected ? "Cellular" : "None"));
}

// ============ LOOP ============
void loop() {
  static unsigned long lastSend = 0;
  static unsigned long lastSMSCheck = 0;
  
  // Check for incoming SMS every 30 seconds
  if (millis() - lastSMSCheck > 30000) {
    checkIncomingSMS();
    lastSMSCheck = millis();
  }
  
  // Send sensor data every 5 minutes
  if (millis() - lastSend > 300000) {
    // Read sensors (example)
    float temp = random(200, 300) / 10.0;
    float humid = random(400, 600) / 10.0;
    
    sendData(temp, humid);
    
    lastSend = millis();
  }
  
  // Check connectivity
  if (wifiConnected && WiFi.status() != WL_CONNECTED) {
    wifiConnected = false;
    Serial.println("⚠️ WiFi lost - switching to cellular");
    sendAlert("WiFi lost - using cellular");
  }
  
  delay(1000);
}

/*
 * WIRING:
 *   SIM800L   ESP32
 *   -------   -----
 *   VCC    ── 3.7-4.2V (LiPo)
 *   GND    ── GND
 *   TXD    ── GPIO16 (RX)
 *   RXD    ── GPIO17 (TX)
 *   RST    ── (optional)
 * 
 * IMPORTANT - POWER:
 * - SIM800L draws 2A during transmission!
 * - ESP32's 3.3V cannot provide enough current
 * - Use dedicated LiPo battery (3.7V)
 * - Or use boost converter from 5V
 * - Add 1000µF capacitor near module
 * 
 * MODULE TYPES:
 * - SIM800L: 2G/GSM (being phased out)
 * - SIM7000: 4G LTE-M/NB-IoT (modern)
 * - SIM7600: 4G LTE CAT-1 (high speed)
 * 
 * SIM CARD:
 * - Use IoT SIM with data plan
 * - Hologram, Twilio, Soracom, etc.
 * - Some carriers disable 2G
 * - Check APN settings with carrier
 * 
 * APPLICATIONS:
 * - Remote sensor monitoring
 * - Asset tracking (no WiFi)
 * - Agriculture IoT
 * - Backup connectivity
 * - SMS-based control
 * - Emergency alerts
 * 
 * OPTIMIZATIONS:
 * - Sleep between transmissions
 * - Batch data to reduce transmissions
 * - Use MQTT for efficiency
 * - Monitor signal strength
 * - Implement retry logic
 * 
 * COSTS:
 * - IoT SIM cards: $2-10/month
 * - Data: ~$0.01-0.10 per MB
 * - SMS: $0.01-0.05 per message
 * - Plan for cellular in budget!
 */
