/**
 * Node-RED Integration
 * MQTT-based communication with Node-RED flows
 * Supports input/output topics and JSON payloads
 */

#include <Arduino.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

#ifndef LED_BUILTIN
#define LED_BUILTIN 2  // on-board LED of most ESP32 dev boards
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Node-RED/MQTT Broker
const char* MQTT_BROKER = "192.168.1.100";  // Your Node-RED server IP
const int MQTT_PORT = 1883;
const char* MQTT_USER = "";     // Leave empty if no auth
const char* MQTT_PASS = "";

// Topic structure (customize for your flow)
const char* TOPIC_PREFIX = "esp32";
// Input topics (ESP32 publishes, Node-RED subscribes)
// esp32/sensors - sensor data
// esp32/status  - device status
// esp32/events  - button presses, alerts

// Output topics (Node-RED publishes, ESP32 subscribes)
// esp32/commands - control commands
// esp32/config   - configuration updates

// ============ GLOBALS ============
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

String deviceId;
unsigned long lastPublish = 0;

// Device state
struct DeviceState {
  bool ledOn;
  bool relayOn;
  int brightness;
} state = {false, false, 128};

void publishStatus();

// ============ MQTT CALLBACK ============
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  // Convert payload to string
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.printf("📩 [%s]: %s\n", topic, message.c_str());
  
  // Parse JSON
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, message);
  
  if (error) {
    Serial.println("⚠️ JSON parse error");
    return;
  }
  
  String topicStr = String(topic);
  
  // Handle commands
  if (topicStr.endsWith("/commands")) {
    String action = doc["action"];
    
    if (action == "led") {
      state.ledOn = doc["state"];
      digitalWrite(LED_BUILTIN, state.ledOn);
      Serial.printf("💡 LED: %s\n", state.ledOn ? "ON" : "OFF");
      publishStatus();
    }
    else if (action == "relay") {
      state.relayOn = doc["state"];
      // digitalWrite(RELAY_PIN, state.relayOn);
      Serial.printf("⚡ Relay: %s\n", state.relayOn ? "ON" : "OFF");
      publishStatus();
    }
    else if (action == "brightness") {
      state.brightness = doc["value"];
      Serial.printf("🔆 Brightness: %d\n", state.brightness);
      publishStatus();
    }
    else if (action == "reboot") {
      Serial.println("🔄 Rebooting...");
      delay(1000);
      ESP.restart();
    }
  }
  
  // Handle config updates
  else if (topicStr.endsWith("/config")) {
    // Process configuration changes
    if (doc.containsKey("publishInterval")) {
      int interval = doc["publishInterval"];
      Serial.printf("⚙️ Publish interval: %d ms\n", interval);
    }
  }
}

// ============ PUBLISHING ============
void publishSensors() {
  // Read sensors (simulated)
  float temperature = 22.0 + random(-20, 20) / 10.0;
  float humidity = 55.0 + random(-100, 100) / 10.0;
  int light = analogRead(34);  // or use random for simulation
  
  JsonDocument doc;
  doc["device"] = deviceId;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["light"] = light;
  doc["uptime"] = millis() / 1000;
  doc["rssi"] = WiFi.RSSI();
  doc["heap"] = ESP.getFreeHeap();
  
  String payload;
  serializeJson(doc, payload);
  
  String topic = String(TOPIC_PREFIX) + "/sensors";
  mqtt.publish(topic.c_str(), payload.c_str());
  
  Serial.printf("📤 Published sensors: %.1f°C, %.0f%%\n", temperature, humidity);
}

void publishStatus() {
  JsonDocument doc;
  doc["device"] = deviceId;
  doc["ledOn"] = state.ledOn;
  doc["relayOn"] = state.relayOn;
  doc["brightness"] = state.brightness;
  doc["ip"] = WiFi.localIP().toString();
  doc["uptime"] = millis() / 1000;
  
  String payload;
  serializeJson(doc, payload);
  
  String topic = String(TOPIC_PREFIX) + "/status";
  mqtt.publish(topic.c_str(), payload.c_str());
  
  Serial.println("📤 Published status");
}

void publishEvent(const char* event, const char* data = "") {
  JsonDocument doc;
  doc["device"] = deviceId;
  doc["event"] = event;
  doc["data"] = data;
  doc["timestamp"] = millis();
  
  String payload;
  serializeJson(doc, payload);
  
  String topic = String(TOPIC_PREFIX) + "/events";
  mqtt.publish(topic.c_str(), payload.c_str());
  
  Serial.printf("📤 Event: %s\n", event);
}

// ============ MQTT CONNECTION ============
void connectMqtt() {
  while (!mqtt.connected()) {
    Serial.print("🔗 Connecting to MQTT...");
    
    String clientId = "ESP32-" + String(random(0xffff), HEX);
    
    // Last Will and Testament
    String willTopic = String(TOPIC_PREFIX) + "/status";
    String willMessage = "{\"device\":\"" + deviceId + "\",\"online\":false}";
    
    bool connected;
    if (strlen(MQTT_USER) > 0) {
      connected = mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASS,
                               willTopic.c_str(), 0, true, willMessage.c_str());
    } else {
      connected = mqtt.connect(clientId.c_str(),
                               willTopic.c_str(), 0, true, willMessage.c_str());
    }
    
    if (connected) {
      Serial.println(" OK!");
      
      // Subscribe to command topics
      String cmdTopic = String(TOPIC_PREFIX) + "/commands";
      String cfgTopic = String(TOPIC_PREFIX) + "/config";
      
      mqtt.subscribe(cmdTopic.c_str());
      mqtt.subscribe(cfgTopic.c_str());
      
      Serial.println("📥 Subscribed to: " + cmdTopic);
      Serial.println("📥 Subscribed to: " + cfgTopic);
      
      // Publish online status
      publishEvent("online");
      publishStatus();
      
    } else {
      Serial.printf(" FAILED (rc=%d)\n", mqtt.state());
      delay(5000);
    }
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔴 Node-RED Integration");
  Serial.println("=======================\n");
  
  // Generate device ID
  #ifdef ESP32
    deviceId = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  #elif defined(ESP8266)
    deviceId = "esp8266-" + String(ESP.getChipId(), HEX);
  #endif
  
  Serial.println("Device ID: " + deviceId);
  
  // Initialize pins
  pinMode(LED_BUILTIN, OUTPUT);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup MQTT
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(512);
  
  // Connect to MQTT
  connectMqtt();
  
  Serial.println("\n✅ Ready!\n");
  Serial.println("📋 Node-RED Flow Example:");
  Serial.println("   [mqtt in] → topic: esp32/sensors");
  Serial.println("   [mqtt out] → topic: esp32/commands");
  Serial.println("   Payload: {\"action\":\"led\",\"state\":true}\n");
}

// ============ LOOP ============
void loop() {
  // Maintain MQTT connection
  if (!mqtt.connected()) {
    connectMqtt();
  }
  mqtt.loop();
  
  // Publish sensors periodically
  if (millis() - lastPublish >= 10000) {
    lastPublish = millis();
    publishSensors();
  }
  
  // Check for button press (example)
  // if (digitalRead(BUTTON_PIN) == LOW) {
  //   publishEvent("button_pressed", "button1");
  //   delay(300);  // debounce
  // }
}

/*
 * NODE-RED FLOW EXAMPLE:
 * 
 * 1. MQTT In node:
 *    - Topic: esp32/sensors
 *    - Output: parsed JSON
 *    
 * 2. Dashboard nodes:
 *    - Gauge for temperature
 *    - Gauge for humidity
 *    - Chart for history
 *    
 * 3. MQTT Out node:
 *    - Topic: esp32/commands
 *    - Send: {"action":"led","state":true}
 *    
 * 4. Function node for processing:
 *    msg.payload = {
 *      action: "led",
 *      state: msg.payload === "on"
 *    };
 *    return msg;
 */
