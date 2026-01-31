/**
 * AWS IoT Core Integration
 * Secure MQTT with TLS/SSL certificates
 * ESP32 and ESP32-S3 only (SSL requires more memory)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// AWS IoT Core endpoint (from AWS Console)
const char* AWS_IOT_ENDPOINT = "xxxxx.iot.us-east-1.amazonaws.com";
const int AWS_IOT_PORT = 8883;

// Device name (Thing Name in AWS)
const char* THING_NAME = "esp32-sensor";

// Topics
const char* TOPIC_PUBLISH = "esp32/sensor/data";
const char* TOPIC_SUBSCRIBE = "esp32/commands";
const char* TOPIC_SHADOW_UPDATE = "$aws/things/esp32-sensor/shadow/update";

// ============ CERTIFICATES ============
// Get these from AWS IoT Core when you create a Thing

// Amazon Root CA 1
const char AWS_CERT_CA[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
... (paste your certificate here)
-----END CERTIFICATE-----
)EOF";

// Device Certificate
const char AWS_CERT_CRT[] PROGMEM = R"KEY(
-----BEGIN CERTIFICATE-----
... (paste your device certificate here)
-----END CERTIFICATE-----
)KEY";

// Device Private Key
const char AWS_CERT_PRIVATE[] PROGMEM = R"KEY(
-----BEGIN RSA PRIVATE KEY-----
... (paste your private key here)
-----END RSA PRIVATE KEY-----
)KEY";

// ============ GLOBALS ============
WiFiClientSecure wifiClient;
PubSubClient mqtt(wifiClient);

unsigned long lastPublish = 0;
const long publishInterval = 30000;  // 30 seconds

// ============ FUNCTIONS ============
void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message on topic: ");
  Serial.println(topic);
  
  JsonDocument doc;
  deserializeJson(doc, payload, length);
  
  // Handle commands from AWS
  if (doc.containsKey("command")) {
    String command = doc["command"];
    Serial.println("Command received: " + command);
    
    // Process commands here
    if (command == "restart") {
      ESP.restart();
    }
  }
}

void connectAWS() {
  // Configure SSL certificates
  wifiClient.setCACert(AWS_CERT_CA);
  wifiClient.setCertificate(AWS_CERT_CRT);
  wifiClient.setPrivateKey(AWS_CERT_PRIVATE);
  
  mqtt.setServer(AWS_IOT_ENDPOINT, AWS_IOT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(1024);
  
  Serial.print("Connecting to AWS IoT");
  
  while (!mqtt.connected()) {
    if (mqtt.connect(THING_NAME)) {
      Serial.println("\nConnected to AWS IoT!");
      
      // Subscribe to command topic
      mqtt.subscribe(TOPIC_SUBSCRIBE);
      Serial.println("Subscribed to: " + String(TOPIC_SUBSCRIBE));
    } else {
      Serial.print(".");
      delay(1000);
    }
  }
}

void publishTelemetry() {
  JsonDocument doc;
  
  // Device info
  doc["device_id"] = THING_NAME;
  doc["timestamp"] = millis();
  
  // Sensor readings (replace with actual sensor data)
  doc["temperature"] = random(20, 30) + random(0, 100) / 100.0;
  doc["humidity"] = random(40, 80) + random(0, 100) / 100.0;
  doc["pressure"] = random(1000, 1020);
  
  // System stats
  doc["free_heap"] = ESP.getFreeHeap();
  doc["wifi_rssi"] = WiFi.RSSI();
  doc["uptime"] = millis() / 1000;
  
  String payload;
  serializeJson(doc, payload);
  
  if (mqtt.publish(TOPIC_PUBLISH, payload.c_str())) {
    Serial.println("Published to AWS: " + payload);
  } else {
    Serial.println("Publish failed!");
  }
}

void updateShadow(bool ledState) {
  JsonDocument doc;
  doc["state"]["reported"]["led"] = ledState;
  doc["state"]["reported"]["wifi_rssi"] = WiFi.RSSI();
  doc["state"]["reported"]["uptime"] = millis() / 1000;
  
  String payload;
  serializeJson(doc, payload);
  
  mqtt.publish(TOPIC_SHADOW_UPDATE, payload.c_str());
  Serial.println("Shadow updated");
}

// ============ SETUP & LOOP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== AWS IoT Core Integration ===");
  Serial.printf("ESP32 Chip: %s\n", ESP.getChipModel());
  Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
  
  connectWiFi();
  connectAWS();
}

void loop() {
  if (!mqtt.connected()) {
    connectAWS();
  }
  mqtt.loop();
  
  // Publish telemetry periodically
  if (millis() - lastPublish >= publishInterval) {
    lastPublish = millis();
    publishTelemetry();
  }
}
