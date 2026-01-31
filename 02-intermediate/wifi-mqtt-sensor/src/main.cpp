/**
 * WiFi MQTT Sensor Project
 * Connects to WiFi, reads DHT sensor, publishes to MQTT
 * Works on ESP32, ESP32-S3, and ESP8266
 */

#include <Arduino.h>
#include <ArduinoJson.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

#include <PubSubClient.h>
#include <DHT.h>

// ============ CONFIGURATION ============
// WiFi credentials
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// MQTT Broker (use local Mosquitto or cloud broker)
const char* MQTT_SERVER = "test.mosquitto.org";  // Free test broker
const int MQTT_PORT = 1883;
const char* MQTT_USER = "";  // Leave empty for anonymous
const char* MQTT_PASSWORD = "";

// Topics
const char* TOPIC_SENSOR = "esp/sensor/data";
const char* TOPIC_STATUS = "esp/status";

// DHT Sensor
#define DHTPIN 4  // GPIO4
#define DHTTYPE DHT22  // DHT11 or DHT22

// ============ GLOBALS ============
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastPublish = 0;
const long publishInterval = 5000;  // 5 seconds

String deviceId;

// ============ FUNCTIONS ============
void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message received on topic: ");
  Serial.println(topic);
  
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println("Payload: " + message);
  
  // Handle commands here
}

void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to MQTT...");
    
    String clientId = "ESP-" + deviceId;
    
    if (mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("connected!");
      
      // Publish online status
      mqtt.publish(TOPIC_STATUS, "online");
      
      // Subscribe to command topic
      mqtt.subscribe("esp/command");
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqtt.state());
      Serial.println(" - retrying in 5 seconds");
      delay(5000);
    }
  }
}

void publishSensorData() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }
  
  // Create JSON payload
  JsonDocument doc;
  doc["device_id"] = deviceId;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["timestamp"] = millis();
  doc["rssi"] = WiFi.RSSI();
  
  String payload;
  serializeJson(doc, payload);
  
  // Publish to MQTT
  if (mqtt.publish(TOPIC_SENSOR, payload.c_str())) {
    Serial.println("Published: " + payload);
  } else {
    Serial.println("Failed to publish!");
  }
}

// ============ SETUP & LOOP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== WiFi MQTT Sensor Project ===");
  
  // Generate device ID from MAC
  #ifdef ESP32
    uint64_t mac = ESP.getEfuseMac();
    deviceId = String((uint32_t)mac, HEX);
  #elif defined(ESP8266)
    deviceId = String(ESP.getChipId(), HEX);
  #endif
  
  Serial.println("Device ID: " + deviceId);
  
  // Initialize DHT sensor
  dht.begin();
  
  // Connect to WiFi
  connectWiFi();
  
  // Setup MQTT
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
}

void loop() {
  // Ensure WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  
  // Ensure MQTT connection
  if (!mqtt.connected()) {
    connectMQTT();
  }
  mqtt.loop();
  
  // Publish sensor data periodically
  unsigned long now = millis();
  if (now - lastPublish >= publishInterval) {
    lastPublish = now;
    publishSensorData();
  }
}
