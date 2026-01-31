/**
 * Home Assistant MQTT Auto-Discovery
 * Automatically registers as a device in Home Assistant
 * No manual configuration required!
 */

#include <Arduino.h>
#include <ArduinoJson.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

#include <PubSubClient.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// MQTT Broker (Home Assistant with Mosquitto add-on)
const char* MQTT_SERVER = "homeassistant.local";  // or IP address
const int MQTT_PORT = 1883;
const char* MQTT_USER = "mqtt_user";
const char* MQTT_PASSWORD = "mqtt_password";

// Device info
const char* DEVICE_NAME = "esp32_multisensor";
const char* DEVICE_ID = "esp32_001";

// ============ PINS ============
#define LED_PIN 2
#define RELAY_PIN 5

// ============ GLOBALS ============
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

String deviceId;
bool ledState = false;
bool relayState = false;

// ============ HA DISCOVERY ============
void publishDiscovery() {
  Serial.println("📢 Publishing Home Assistant discovery configs...");
  
  String baseTopic = "homeassistant";
  
  // ---- Temperature Sensor ----
  {
    String topic = baseTopic + "/sensor/" + DEVICE_ID + "_temp/config";
    JsonDocument doc;
    doc["name"] = "Temperature";
    doc["unique_id"] = String(DEVICE_ID) + "_temperature";
    doc["state_topic"] = "esp/" + String(DEVICE_ID) + "/state";
    doc["value_template"] = "{{ value_json.temperature }}";
    doc["unit_of_measurement"] = "°C";
    doc["device_class"] = "temperature";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    doc["device"]["model"] = "ESP32 MultiSensor";
    doc["device"]["manufacturer"] = "DIY";
    
    String payload;
    serializeJson(doc, payload);
    mqtt.publish(topic.c_str(), payload.c_str(), true);
  }
  
  // ---- Humidity Sensor ----
  {
    String topic = baseTopic + "/sensor/" + DEVICE_ID + "_hum/config";
    JsonDocument doc;
    doc["name"] = "Humidity";
    doc["unique_id"] = String(DEVICE_ID) + "_humidity";
    doc["state_topic"] = "esp/" + String(DEVICE_ID) + "/state";
    doc["value_template"] = "{{ value_json.humidity }}";
    doc["unit_of_measurement"] = "%";
    doc["device_class"] = "humidity";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    String payload;
    serializeJson(doc, payload);
    mqtt.publish(topic.c_str(), payload.c_str(), true);
  }
  
  // ---- LED Switch ----
  {
    String topic = baseTopic + "/switch/" + DEVICE_ID + "_led/config";
    JsonDocument doc;
    doc["name"] = "LED";
    doc["unique_id"] = String(DEVICE_ID) + "_led";
    doc["state_topic"] = "esp/" + String(DEVICE_ID) + "/led/state";
    doc["command_topic"] = "esp/" + String(DEVICE_ID) + "/led/set";
    doc["payload_on"] = "ON";
    doc["payload_off"] = "OFF";
    doc["icon"] = "mdi:led-on";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    String payload;
    serializeJson(doc, payload);
    mqtt.publish(topic.c_str(), payload.c_str(), true);
  }
  
  // ---- Relay Switch ----
  {
    String topic = baseTopic + "/switch/" + DEVICE_ID + "_relay/config";
    JsonDocument doc;
    doc["name"] = "Relay";
    doc["unique_id"] = String(DEVICE_ID) + "_relay";
    doc["state_topic"] = "esp/" + String(DEVICE_ID) + "/relay/state";
    doc["command_topic"] = "esp/" + String(DEVICE_ID) + "/relay/set";
    doc["payload_on"] = "ON";
    doc["payload_off"] = "OFF";
    doc["icon"] = "mdi:electric-switch";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    String payload;
    serializeJson(doc, payload);
    mqtt.publish(topic.c_str(), payload.c_str(), true);
  }
  
  // ---- WiFi Signal Sensor ----
  {
    String topic = baseTopic + "/sensor/" + DEVICE_ID + "_rssi/config";
    JsonDocument doc;
    doc["name"] = "WiFi Signal";
    doc["unique_id"] = String(DEVICE_ID) + "_rssi";
    doc["state_topic"] = "esp/" + String(DEVICE_ID) + "/state";
    doc["value_template"] = "{{ value_json.rssi }}";
    doc["unit_of_measurement"] = "dBm";
    doc["device_class"] = "signal_strength";
    doc["entity_category"] = "diagnostic";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    String payload;
    serializeJson(doc, payload);
    mqtt.publish(topic.c_str(), payload.c_str(), true);
  }
  
  Serial.println("✅ Discovery configs published!");
}

// ============ MQTT CALLBACK ============
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.printf("📩 %s: %s\n", topic, message.c_str());
  
  String topicStr = String(topic);
  
  // Handle LED commands
  if (topicStr.endsWith("/led/set")) {
    ledState = (message == "ON");
    digitalWrite(LED_PIN, ledState);
    mqtt.publish(("esp/" + String(DEVICE_ID) + "/led/state").c_str(), 
                 ledState ? "ON" : "OFF", true);
  }
  
  // Handle Relay commands
  if (topicStr.endsWith("/relay/set")) {
    relayState = (message == "ON");
    digitalWrite(RELAY_PIN, relayState);
    mqtt.publish(("esp/" + String(DEVICE_ID) + "/relay/state").c_str(), 
                 relayState ? "ON" : "OFF", true);
  }
}

// ============ CONNECT FUNCTIONS ============
void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected: " + WiFi.localIP().toString());
}

void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to MQTT...");
    String clientId = "ESP-" + String(DEVICE_ID);
    
    if (mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("connected!");
      
      // Subscribe to command topics
      mqtt.subscribe(("esp/" + String(DEVICE_ID) + "/led/set").c_str());
      mqtt.subscribe(("esp/" + String(DEVICE_ID) + "/relay/set").c_str());
      
      // Publish discovery configs
      publishDiscovery();
      
      // Publish initial states
      mqtt.publish(("esp/" + String(DEVICE_ID) + "/led/state").c_str(), "OFF", true);
      mqtt.publish(("esp/" + String(DEVICE_ID) + "/relay/state").c_str(), "OFF", true);
      
    } else {
      Serial.printf("failed (rc=%d), retrying in 5s...\n", mqtt.state());
      delay(5000);
    }
  }
}

// ============ PUBLISH STATE ============
void publishState() {
  JsonDocument doc;
  
  // Simulate sensor readings (replace with actual sensors)
  doc["temperature"] = 22.5 + (random(-20, 20) / 10.0);
  doc["humidity"] = 55 + (random(-10, 10) / 10.0);
  doc["rssi"] = WiFi.RSSI();
  doc["uptime"] = millis() / 1000;
  
  String payload;
  serializeJson(doc, payload);
  
  mqtt.publish(("esp/" + String(DEVICE_ID) + "/state").c_str(), payload.c_str());
  Serial.println("📤 State: " + payload);
}

// ============ SETUP & LOOP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🏠 Home Assistant MQTT Integration");
  Serial.println("===================================\n");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  
  connectWiFi();
  
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(1024);  // For large discovery payloads
  
  connectMQTT();
}

void loop() {
  if (!mqtt.connected()) {
    connectMQTT();
  }
  mqtt.loop();
  
  // Publish sensor state every 30 seconds
  static unsigned long lastPublish = 0;
  if (millis() - lastPublish > 30000) {
    lastPublish = millis();
    publishState();
  }
}
