/**
 * WiFiManager - Easy Network Configuration
 * Creates a captive portal when WiFi isn't configured
 * No need to hardcode WiFi credentials!
 */

#include <Arduino.h>
#include <WiFiManager.h>  // https://github.com/tzapu/WiFiManager

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
#define AP_NAME "ESP-Setup"      // Access point name for config
#define AP_PASSWORD "configure"  // Password (min 8 chars, or empty for open)
#define CONFIG_PORTAL_TIMEOUT 180  // Seconds before portal times out

// Reset pin - hold LOW during boot to reset WiFi settings
#define RESET_PIN 0  // Usually BOOT button on ESP32

// ============ CUSTOM PARAMETERS ============
// Add your own config parameters
char mqtt_server[40] = "mqtt.example.com";
char mqtt_port[6] = "1883";
char device_name[32] = "esp-device";

// ============ GLOBALS ============
WiFiManager wifiManager;
bool shouldSaveConfig = false;

// ============ CALLBACKS ============
void saveConfigCallback() {
  Serial.println("Configuration changed - will save");
  shouldSaveConfig = true;
}

void configModeCallback(WiFiManager *myWiFiManager) {
  Serial.println("\n📱 Entered configuration mode!");
  Serial.println("Connect to WiFi network:");
  Serial.printf("   SSID: %s\n", myWiFiManager->getConfigPortalSSID().c_str());
  Serial.printf("   Password: %s\n", AP_PASSWORD);
  Serial.printf("   IP: %s\n", WiFi.softAPIP().toString().c_str());
  Serial.println("Then open http://192.168.4.1 in your browser");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔧 WiFiManager Configuration Portal");
  Serial.println("====================================\n");
  
  pinMode(RESET_PIN, INPUT_PULLUP);
  
  // Check if reset is requested (hold button during boot)
  if (digitalRead(RESET_PIN) == LOW) {
    Serial.println("⚠️  Reset button held - clearing WiFi settings!");
    delay(3000);
    if (digitalRead(RESET_PIN) == LOW) {
      wifiManager.resetSettings();
      Serial.println("✅ WiFi settings cleared. Restarting...");
      delay(1000);
      ESP.restart();
    }
  }
  
  // Set callbacks
  wifiManager.setSaveConfigCallback(saveConfigCallback);
  wifiManager.setAPCallback(configModeCallback);
  
  // Add custom parameters
  WiFiManagerParameter custom_mqtt_server("server", "MQTT Server", mqtt_server, 40);
  WiFiManagerParameter custom_mqtt_port("port", "MQTT Port", mqtt_port, 6);
  WiFiManagerParameter custom_device_name("device", "Device Name", device_name, 32);
  
  wifiManager.addParameter(&custom_mqtt_server);
  wifiManager.addParameter(&custom_mqtt_port);
  wifiManager.addParameter(&custom_device_name);
  
  // Optional: Set dark theme
  wifiManager.setClass("invert");
  
  // Set timeout for config portal
  wifiManager.setConfigPortalTimeout(CONFIG_PORTAL_TIMEOUT);
  
  // Set minimum signal quality (optional)
  wifiManager.setMinimumSignalQuality(20);
  
  // Try to connect, or start config portal
  Serial.println("Attempting WiFi connection...");
  
  if (!wifiManager.autoConnect(AP_NAME, AP_PASSWORD)) {
    Serial.println("❌ Failed to connect and portal timed out");
    Serial.println("Restarting in 3 seconds...");
    delay(3000);
    ESP.restart();
  }
  
  // Connected successfully!
  Serial.println("\n✅ WiFi Connected!");
  Serial.printf("   SSID: %s\n", WiFi.SSID().c_str());
  Serial.printf("   IP: %s\n", WiFi.localIP().toString().c_str());
  Serial.printf("   RSSI: %d dBm\n", WiFi.RSSI());
  
  // Read custom parameters
  strcpy(mqtt_server, custom_mqtt_server.getValue());
  strcpy(mqtt_port, custom_mqtt_port.getValue());
  strcpy(device_name, custom_device_name.getValue());
  
  Serial.println("\n📋 Custom Parameters:");
  Serial.printf("   MQTT Server: %s\n", mqtt_server);
  Serial.printf("   MQTT Port: %s\n", mqtt_port);
  Serial.printf("   Device Name: %s\n", device_name);
  
  // Save config if needed (to SPIFFS/LittleFS)
  if (shouldSaveConfig) {
    Serial.println("\n💾 Saving configuration...");
    // Save to file system here
    // See: https://github.com/tzapu/WiFiManager#custom-parameters
  }
  
  Serial.println("\n🚀 Setup complete! Starting main program...\n");
}

// ============ LOOP ============
void loop() {
  // Your main application code here
  
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 10000) {
    lastPrint = millis();
    
    Serial.printf("📡 WiFi Status: %s | IP: %s | RSSI: %d dBm\n",
                  WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected",
                  WiFi.localIP().toString().c_str(),
                  WiFi.RSSI());
  }
  
  // Check for WiFi disconnect
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️  WiFi disconnected! Attempting reconnect...");
    WiFi.reconnect();
    delay(5000);
  }
}
