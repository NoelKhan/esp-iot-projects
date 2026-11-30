/**
 * Azure IoT Hub Integration
 * Send telemetry and receive commands
 * Device twin support
 */

#include <Arduino.h>
#include <az_core.h>
#include <az_iot.h>
#include <mqtt_client.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <WiFiClientSecure.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <WiFiClientSecure.h>
#endif

// ============ CONFIGURATION ============
// WiFi
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Azure IoT Hub - Get these from Azure Portal
#define IOT_HUB_HOSTNAME "your-hub-name.azure-devices.net"
#define DEVICE_ID "your-device-id"
#define DEVICE_KEY "your-device-primary-key"  // Base64 encoded

// Telemetry interval
#define TELEMETRY_INTERVAL 10000  // 10 seconds

// ============ GLOBALS ============
WiFiClientSecure wifiClient;
// Note: Full Azure IoT SDK requires more setup
// This is a simplified example showing the concept

String sasToken;
unsigned long sasExpiry;

// ============ SAS TOKEN GENERATION ============
// In production, use the Azure IoT SDK or generate tokens properly
String generateSasToken(const char* resourceUri, const char* key, int expirySeconds) {
  // Simplified - in production use proper HMAC-SHA256
  unsigned long expiry = time(nullptr) + expirySeconds;
  
  // This would need proper crypto library for HMAC-SHA256
  // For now, return placeholder
  return "SharedAccessSignature sr=" + String(resourceUri) + 
         "&sig=SIGNATURE&se=" + String(expiry) + "&skn=device";
}

// ============ MQTT TOPICS ============
// Telemetry: devices/{device_id}/messages/events/
// Commands:  devices/{device_id}/messages/devicebound/#
// Twin Get:  $iothub/twin/GET/?$rid={request_id}
// Twin Patch: $iothub/twin/PATCH/properties/reported/?$rid={request_id}

String getTelemetryTopic() {
  return "devices/" + String(DEVICE_ID) + "/messages/events/";
}

String getCommandTopic() {
  return "devices/" + String(DEVICE_ID) + "/messages/devicebound/#";
}

// ============ TELEMETRY ============
String buildTelemetryJson(float temp, float humidity, int battery) {
  String json = "{";
  json += "\"temperature\":" + String(temp, 1) + ",";
  json += "\"humidity\":" + String(humidity, 1) + ",";
  json += "\"battery\":" + String(battery) + ",";
  json += "\"timestamp\":\"" + String(millis() / 1000) + "\"";
  json += "}";
  return json;
}

// ============ SIMULATED AZURE CONNECTION ============
// Note: For actual Azure IoT Hub connection, use:
// - ESP Azure IoT library
// - azure-sdk-for-c
// This example shows the structure

class AzureIoTClient {
public:
  bool connected = false;
  
  bool connect() {
    Serial.println("🔗 Connecting to Azure IoT Hub...");
    Serial.printf("   Hub: %s\n", IOT_HUB_HOSTNAME);
    Serial.printf("   Device: %s\n", DEVICE_ID);
    
    // In production:
    // 1. Generate SAS token with proper HMAC-SHA256
    // 2. Connect to MQTT broker at port 8883 (TLS)
    // 3. Use device ID as client ID
    // 4. Username: {hub}/{device}/?api-version=2021-04-12
    // 5. Password: SAS token
    
    // Simulated connection for demo
    delay(1000);
    connected = true;
    Serial.println("✅ Connected to Azure IoT Hub");
    return true;
  }
  
  bool sendTelemetry(String json) {
    if (!connected) return false;
    
    Serial.println("📤 Sending telemetry:");
    Serial.println("   Topic: " + getTelemetryTopic());
    Serial.println("   Payload: " + json);
    
    // In production: mqttClient.publish(topic, json)
    return true;
  }
  
  bool updateTwin(String reportedProperties) {
    if (!connected) return false;
    
    Serial.println("📝 Updating device twin:");
    Serial.println("   " + reportedProperties);
    
    // In production: publish to $iothub/twin/PATCH/properties/reported/
    return true;
  }
  
  void processCommands() {
    // In production: handle incoming MQTT messages
    // Commands arrive on devices/{device_id}/messages/devicebound/#
  }
};

AzureIoTClient azure;

// ============ SENSOR SIMULATION ============
float readTemperature() {
  return 22.0 + random(-30, 30) / 10.0;
}

float readHumidity() {
  return 55.0 + random(-100, 100) / 10.0;
}

int readBattery() {
  return 75 + random(-10, 10);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n☁️ Azure IoT Hub Client");
  Serial.println("=======================\n");
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Sync time (needed for SAS token)
  configTime(0, 0, "pool.ntp.org");
  Serial.print("⏰ Syncing time");
  while (time(nullptr) < 1000000000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" OK");
  
  // Connect to Azure IoT Hub
  azure.connect();
  
  // Report initial device state
  azure.updateTwin("{\"firmwareVersion\":\"1.0.0\",\"status\":\"online\"}");
  
  Serial.println("\n✅ Ready! Sending telemetry every " + String(TELEMETRY_INTERVAL/1000) + " seconds\n");
}

// ============ LOOP ============
void loop() {
  // Send telemetry
  static unsigned long lastTelemetry = 0;
  if (millis() - lastTelemetry >= TELEMETRY_INTERVAL) {
    lastTelemetry = millis();
    
    float temp = readTemperature();
    float humidity = readHumidity();
    int battery = readBattery();
    
    String telemetry = buildTelemetryJson(temp, humidity, battery);
    azure.sendTelemetry(telemetry);
  }
  
  // Process incoming commands
  azure.processCommands();
  
  delay(100);
}

/*
 * ACTUAL IMPLEMENTATION NOTES:
 * 
 * For real Azure IoT Hub integration, install:
 *   lib_deps = 
 *     azure/azure-sdk-for-c@^1.1.0
 *     256dpi/MQTT@^2.5.0
 * 
 * Or use the ESP Azure IoT Arduino library:
 *   https://github.com/Azure/azure-sdk-for-c-arduino
 * 
 * Steps to set up Azure IoT Hub:
 * 1. Create IoT Hub in Azure Portal
 * 2. Add new device under IoT Devices
 * 3. Copy connection string or device key
 * 4. Use IoT Explorer to monitor messages
 * 
 * Example connection string format:
 * HostName=your-hub.azure-devices.net;DeviceId=device1;SharedAccessKey=xxxxx
 */
