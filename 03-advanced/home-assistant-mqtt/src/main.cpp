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

// true for a relay module that switches on when its input is LOW. With the wrong value the relay is on
// whenever Home Assistant shows OFF, so check it before you connect a load (see README.md)
#ifndef RELAY_ACTIVE_LOW
#define RELAY_ACTIVE_LOW false
#endif

// ============ SAFETY ============
#define RELAY_OFF_AFTER_MS (5 * 60 * 1000UL)  // Relay goes off after this long without the broker
#define IGNORE_ON_MS 2000       // After connecting, ON is ignored for this long: it could be an old command
#define RETRY_MS 5000           // Pause between two attempts to reach the broker
#define BROKER_TIMEOUT_S 5      // How long to wait for the broker's answer. loop() stands still meanwhile
#define PUBLISH_MS 30000        // Sensor values, and the switch states again in case one got lost

// ============ GLOBALS ============
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

bool ledState = false;
bool relayState = false;

bool settled = false;             // connected, and old commands can no longer arrive
unsigned long connectedAt = 0;
unsigned long lastSettled = 0;    // last moment with a settled connection
unsigned long lastAttempt = 0;    // end of the last attempt to reach the broker

String topicFor(const char* name) {
  return "esp/" + String(DEVICE_ID) + "/" + name;
}

// ============ OUTPUTS ============
int relayLevel(bool on) {
  return on != RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void publishSwitch(const char* name, bool on) {
  mqtt.publish(topicFor(name).c_str(), on ? "ON" : "OFF", true);
}

// The pin first, publishing can take a while on a bad network
void setRelay(bool on) {
  relayState = on;
  digitalWrite(RELAY_PIN, relayLevel(on));
  publishSwitch("relay/state", on);
}

void setLed(bool on) {
  ledState = on;
  digitalWrite(LED_PIN, on);
  publishSwitch("led/state", on);
}

// What the outputs really do, and that the board is there
void publishStates() {
  publishSwitch("relay/state", relayState);
  publishSwitch("led/state", ledState);
  mqtt.publish(topicFor("availability").c_str(), "online", true);
}

// Without the broker nobody can switch the relay off, so it goes off by itself
void relayOffIfLost() {
  if (relayState && !settled && millis() - lastSettled >= RELAY_OFF_AFTER_MS) {
    Serial.println("⏱️ Too long without the broker, relay off");
    setRelay(false);
  }
}

// ============ HA DISCOVERY ============
void publishConfig(const String& topic, JsonDocument& doc) {
  // Home Assistant shows the entity as unavailable while this topic says "offline"
  doc["availability_topic"] = topicFor("availability");
  
  String payload;
  serializeJson(doc, payload);
  if (!mqtt.publish(topic.c_str(), payload.c_str(), true)) {
    Serial.printf("❌ Not published (%u bytes): %s\n", (unsigned)payload.length(), topic.c_str());
  }
}

void publishDiscovery() {
  Serial.println("📢 Publishing Home Assistant discovery configs...");
  
  String baseTopic = "homeassistant";
  
  // ---- Temperature Sensor ----
  {
    String topic = baseTopic + "/sensor/" + DEVICE_ID + "_temp/config";
    JsonDocument doc;
    doc["name"] = "Temperature";
    doc["unique_id"] = String(DEVICE_ID) + "_temperature";
    doc["state_topic"] = topicFor("state");
    doc["value_template"] = "{{ value_json.temperature }}";
    doc["unit_of_measurement"] = "°C";
    doc["device_class"] = "temperature";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    doc["device"]["model"] = "ESP32 MultiSensor";
    doc["device"]["manufacturer"] = "DIY";
    
    publishConfig(topic, doc);
  }
  
  // ---- Humidity Sensor ----
  {
    String topic = baseTopic + "/sensor/" + DEVICE_ID + "_hum/config";
    JsonDocument doc;
    doc["name"] = "Humidity";
    doc["unique_id"] = String(DEVICE_ID) + "_humidity";
    doc["state_topic"] = topicFor("state");
    doc["value_template"] = "{{ value_json.humidity }}";
    doc["unit_of_measurement"] = "%";
    doc["device_class"] = "humidity";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    publishConfig(topic, doc);
  }
  
  // ---- LED Switch ----
  {
    String topic = baseTopic + "/switch/" + DEVICE_ID + "_led/config";
    JsonDocument doc;
    doc["name"] = "LED";
    doc["unique_id"] = String(DEVICE_ID) + "_led";
    doc["state_topic"] = topicFor("led/state");
    doc["command_topic"] = topicFor("led/set");
    doc["payload_on"] = "ON";
    doc["payload_off"] = "OFF";
    doc["icon"] = "mdi:led-on";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    publishConfig(topic, doc);
  }
  
  // ---- Relay Switch ----
  {
    String topic = baseTopic + "/switch/" + DEVICE_ID + "_relay/config";
    JsonDocument doc;
    doc["name"] = "Relay";
    doc["unique_id"] = String(DEVICE_ID) + "_relay";
    doc["state_topic"] = topicFor("relay/state");
    doc["command_topic"] = topicFor("relay/set");
    doc["payload_on"] = "ON";
    doc["payload_off"] = "OFF";
    doc["icon"] = "mdi:electric-switch";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    publishConfig(topic, doc);
  }
  
  // ---- WiFi Signal Sensor ----
  {
    String topic = baseTopic + "/sensor/" + DEVICE_ID + "_rssi/config";
    JsonDocument doc;
    doc["name"] = "WiFi Signal";
    doc["unique_id"] = String(DEVICE_ID) + "_rssi";
    doc["state_topic"] = topicFor("state");
    doc["value_template"] = "{{ value_json.rssi }}";
    doc["unit_of_measurement"] = "dBm";
    doc["device_class"] = "signal_strength";
    doc["entity_category"] = "diagnostic";
    doc["device"]["identifiers"][0] = DEVICE_ID;
    doc["device"]["name"] = DEVICE_NAME;
    
    publishConfig(topic, doc);
  }
}

// ============ MQTT CALLBACK ============
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.printf("📩 %s: %s\n", topic, message.c_str());
  
  bool forRelay = topicFor("relay/set") == topic;
  bool forLed = topicFor("led/set") == topic;
  if (!forRelay && !forLed) return;
  
  // The length too, because the comparison stops at a zero byte
  bool on = length == 2 && message == "ON";
  bool off = length == 3 && message == "OFF";
  if (!on && !off) {
    Serial.println("❓ Ignored, only ON and OFF count");
    return;
  }
  if (on && !settled) {
    Serial.println("⏳ Ignored, an ON right after connecting could be an old one");
    return;
  }
  
  if (forRelay) setRelay(on);
  else setLed(on);
}

// ============ CONNECT FUNCTIONS ============
// Subscribes, but first removes a command the broker may have kept: it would switch the output on
// after every restart and reconnect
bool subscribeFresh(const char* name) {
  String topic = topicFor(name);
  mqtt.publish(topic.c_str(), "", true);
  return mqtt.subscribe(topic.c_str());
}

// One attempt. It can block for some seconds, loop() pauses before the next one
void connectMQTT() {
  Serial.print("Connecting to MQTT...");
  String clientId = "ESP-" + String(DEVICE_ID);
  settled = false;
  
  // The broker publishes the last will, "offline", when the board disappears.
  // Without more arguments the session is clean: commands sent meanwhile are not delivered later
  bool connected = mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD,
                                topicFor("availability").c_str(), 0, true, "offline");
  lastAttempt = millis();
  
  // Before the state is published, because the attempt may have taken long
  relayOffIfLost();
  
  if (!connected) {
    Serial.printf("failed (rc=%d), retrying in %ds...\n", mqtt.state(), RETRY_MS / 1000);
    return;
  }
  Serial.println("connected!");
  
  publishDiscovery();
  if (!subscribeFresh("led/set") || !subscribeFresh("relay/set")) {
    Serial.println("❌ Could not subscribe, trying again");  // without it no OFF would arrive
    wifiClient.stop();
    return;
  }
  publishStates();
  connectedAt = millis();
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
  
  mqtt.publish(topicFor("state").c_str(), payload.c_str());
  Serial.println("📤 State: " + payload);
}

// ============ SETUP & LOOP ============
void setup() {
  // Relay first. The level is set before the pin becomes an output, or an active-low relay would click on here
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🏠 Home Assistant MQTT Integration");
  Serial.println("===================================\n");
  
  // Not waiting for it, loop() connects to the broker when Wi-Fi is there
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setSocketTimeout(BROKER_TIMEOUT_S);
  if (!mqtt.setBufferSize(1024)) {  // For large discovery payloads
    Serial.println("❌ No memory for the MQTT buffer");
  }
  lastAttempt = millis() - RETRY_MS;  // the first attempt needs no pause
}

void loop() {
  static bool online = false;
  if (online != (WiFi.status() == WL_CONNECTED)) {
    online = !online;
    if (online) Serial.println("✅ WiFi connected: " + WiFi.localIP().toString());
    else Serial.println("❌ WiFi lost");
  }
  
  if (!online) {
    // Drop the connection, or commands from before the gap could still arrive after it
    if (mqtt.connected()) wifiClient.stop();
  } else if (!mqtt.connected() && millis() - lastAttempt >= RETRY_MS) {
    connectMQTT();
  }
  mqtt.loop();
  
  if (!mqtt.connected()) {
    settled = false;
  } else if (!settled && millis() - connectedAt >= IGNORE_ON_MS && !wifiClient.available()) {
    settled = true;
  }
  if (settled) lastSettled = millis();
  relayOffIfLost();
  
  // Publish sensor state every 30 seconds
  static unsigned long lastPublish = 0;
  if (mqtt.connected() && millis() - lastPublish > PUBLISH_MS) {
    lastPublish = millis();
    publishState();
    publishStates();
  }
}
