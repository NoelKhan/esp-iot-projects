/**
 * Smoke & Gas Detector (MQ-2/MQ-135)
 * Fire/gas detection with alarms
 * MQTT alerts and logging
 */

#include <Arduino.h>
#include <PubSubClient.h>
#include <atomic>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// MQTT (optional)
const char* MQTT_BROKER = "192.168.1.100";
const int MQTT_PORT = 1883;
const char* MQTT_TOPIC = "home/smoke";

// Sensor pins
#define MQ_ANALOG_PIN 34      // Analog output
#define MQ_DIGITAL_PIN 35     // Digital output (threshold)

// Alert outputs
#define BUZZER_PIN 25
#define LED_PIN 2

// Thresholds (calibrate for your environment)
#define SMOKE_THRESHOLD 2000      // ADC value for smoke alert
#define GAS_THRESHOLD 2500        // ADC value for gas alert
#define CLEAR_THRESHOLD 1000      // ADC value for clear air

// Alert settings
#define ALERT_INTERVAL 5000       // Time between alerts (ms)
#define RECONNECT_INTERVAL 30000  // Time between tries to reach the MQTT broker (ms)
#define WARMUP_TIME 60000         // Sensor warmup time (ms)

// ============ GLOBALS ============
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

int rawValue = 0;
std::atomic<int> smoothedValue(0);
std::atomic<int> baselineValue(0);

enum AlertLevel {
  LEVEL_CLEAR,
  LEVEL_WARNING,
  LEVEL_DANGER
};
std::atomic<AlertLevel> currentAlert(LEVEL_CLEAR);

std::atomic<bool> sensorReady(false);
unsigned long lastAlert = 0;
std::atomic<unsigned long> alertCount(0);

// ============ SENSOR READING ============
// Prototypes (Arduino generates these for .ino sketches)
int readSensor();
void calibrateBaseline();
void soundAlarm(bool continuous);
void stopAlarm();
void setLED(AlertLevel level);
AlertLevel checkAlertLevel(int value);
void handleAlert(AlertLevel level);
bool publishMQTT(AlertLevel level);
void updateNetwork();

int readSensor() {
  // Take average of multiple readings
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(MQ_ANALOG_PIN);
    delay(5);
  }
  rawValue = sum / 10;
  
  // Exponential smoothing. Kept as a float, so it does not stop short of the reading
  static float smoothed = -1;
  if (smoothed < 0) smoothed = rawValue;
  smoothed = smoothed * 0.9 + rawValue * 0.1;
  smoothedValue = (int)(smoothed + 0.5);
  
  return smoothedValue;
}

void calibrateBaseline() {
  Serial.println("📊 Calibrating baseline...");
  
  long sum = 0;
  for (int i = 0; i < 50; i++) {
    sum += analogRead(MQ_ANALOG_PIN);
    delay(100);
  }
  
  baselineValue = sum / 50;
  Serial.printf("   Baseline: %d\n", baselineValue.load());
}

// ============ ALERT SYSTEM ============
void soundAlarm(bool continuous) {
  if (continuous) {
    // Continuous alarm for danger
    tone(BUZZER_PIN, 2000);
  } else {
    // Beeping for warning
    tone(BUZZER_PIN, 1500, 200);
  }
}

void stopAlarm() {
  noTone(BUZZER_PIN);
}

void setLED(AlertLevel level) {
  switch (level) {
    case LEVEL_CLEAR:
      digitalWrite(LED_PIN, LOW);
      break;
    case LEVEL_WARNING:
      // Blink for warning
      digitalWrite(LED_PIN, (millis() / 500) % 2);
      break;
    case LEVEL_DANGER:
      // Fast blink for danger
      digitalWrite(LED_PIN, (millis() / 100) % 2);
      break;
  }
}

AlertLevel checkAlertLevel(int value) {
  if (value > GAS_THRESHOLD) {
    return LEVEL_DANGER;
  } else if (value > SMOKE_THRESHOLD) {
    return LEVEL_WARNING;
  }
  return LEVEL_CLEAR;
}

void handleAlert(AlertLevel level) {
  // State changed
  if (level != currentAlert) {
    currentAlert = level;  // updateNetwork() sends it
    stopAlarm();           // The steady tone of the level before must not go on
    lastAlert = millis() - ALERT_INTERVAL - 1;
    
    switch (level) {
      case LEVEL_CLEAR:
        Serial.println("✅ Air quality: CLEAR");
        break;
        
      case LEVEL_WARNING:
        Serial.println("⚠️ WARNING: Smoke detected!");
        alertCount++;
        break;
        
      case LEVEL_DANGER:
        Serial.println("🚨 DANGER: High gas/smoke level!");
        alertCount++;
        break;
    }
  }
  
  // Handle ongoing alerts
  setLED(level);
  
  if (level == LEVEL_DANGER) {
    soundAlarm(true);
  } else if (level == LEVEL_WARNING) {
    if (millis() - lastAlert > ALERT_INTERVAL) {
      soundAlarm(false);
      lastAlert = millis();
    }
  } else {
    stopAlarm();
  }
}

// ============ MQTT ============
bool publishMQTT(AlertLevel level) {
  const char* status = level == LEVEL_DANGER ? "danger" : level == LEVEL_WARNING ? "warning" : "clear";
  String payload = "{";
  payload += "\"status\":\"" + String(status) + "\",";
  payload += "\"value\":" + String(smoothedValue.load()) + ",";
  payload += "\"baseline\":" + String(baselineValue.load()) + ",";
  payload += "\"alerts\":" + String(alertCount.load());
  payload += "}";
  
  if (!mqtt.publish(MQTT_TOPIC, payload.c_str())) return false;
  Serial.println("📤 MQTT: " + payload);
  return true;
}

// Keeps the connections up and sends the alert level after each change and each new connection.
// Connecting can take many seconds. On an ESP32 this runs in its own task, so the sensor is still read meanwhile.
void updateNetwork() {
  static bool wasConnected = false;
  static bool tried = false;
  static unsigned long lastTry = 0;
  static int sentLevel = -1;
  
  if (strlen(MQTT_BROKER) == 0) return;
  
  if (!mqtt.connected()) {
    if (wasConnected) Serial.println("⚠️ MQTT connection lost");
    wasConnected = false;
    sentLevel = -1;
    if (WiFi.status() != WL_CONNECTED) return;
    if (tried && millis() - lastTry < RECONNECT_INTERVAL) return;
    tried = true;
    bool ok = mqtt.connect("SmokeDetector");
    lastTry = millis();
    Serial.println(ok ? "🔗 MQTT connected" : "⚠️ MQTT not reachable, trying again later");
    if (!ok) return;
  }
  wasConnected = true;
  mqtt.loop();
  
  AlertLevel level = currentAlert;
  if (sensorReady && level != sentLevel && publishMQTT(level)) sentLevel = level;
}

#ifdef ESP32
void networkTask(void*) {
  for (;;) {
    updateNetwork();
    delay(100);
  }
}
#endif

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔥 Smoke & Gas Detector");
  Serial.println("=======================\n");
  
  // Initialize pins
  pinMode(MQ_ANALOG_PIN, INPUT);
  pinMode(MQ_DIGITAL_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  
  // Wi-Fi and MQTT only pass the alert on. The alarm works without them, so nothing here waits.
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setSocketTimeout(5);
#ifdef ESP32
  xTaskCreate(networkTask, "network", 8192, nullptr, 1, nullptr);
#endif
  
  // Sensor warmup
  Serial.println("\n⏳ Sensor warming up (60 seconds)...");
  Serial.println("   Keep area ventilated during warmup");
  
  unsigned long warmupStart = millis();
  while (millis() - warmupStart < WARMUP_TIME) {
    readSensor();
    
    // Progress indicator
    int progress = (millis() - warmupStart) * 100 / WARMUP_TIME;
    if (progress % 10 == 0) {
      Serial.printf("   %d%% (value: %d)\n", progress, rawValue);
    }
    
    // Blink LED during warmup
    digitalWrite(LED_PIN, (millis() / 1000) % 2);
    
    delay(1000);
  }
  
  // Calibrate baseline
  calibrateBaseline();
  
  sensorReady = true;
  Serial.println("\n✅ Sensor ready! Monitoring...\n");
  
  // Test beep
  soundAlarm(false);
  delay(200);
  stopAlarm();
}

// ============ LOOP ============
void loop() {
#ifndef ESP32
  updateNetwork();  // No second task here: the sensor waits while this connects
#endif
  
  if (!sensorReady) return;
  
  // Read sensor
  static unsigned long lastRead = 0;
  if (millis() - lastRead >= 500) {
    lastRead = millis();
    
    readSensor();
    
    // Check alert level
    AlertLevel level = checkAlertLevel(smoothedValue);
    handleAlert(level);
    
    // Digital pin status (built-in threshold)
    bool digitalTriggered = digitalRead(MQ_DIGITAL_PIN) == LOW;
    
    // Serial output
    const char* levelStr[] = {"CLEAR", "WARNING", "DANGER"};
    Serial.printf("💨 Value: %d (smooth: %d) | Level: %s | Digital: %s\n",
                  rawValue, smoothedValue.load(), levelStr[level],
                  digitalTriggered ? "TRIGGERED" : "ok");
  }
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "calibrate" || cmd == "cal") {
      calibrateBaseline();
    }
    else if (cmd == "test") {
      Serial.println("🔔 Testing alarm...");
      soundAlarm(true);
      delay(1000);
      stopAlarm();
    }
    else if (cmd == "status") {
      Serial.println("\n📊 Status:");
      Serial.printf("   Current: %d\n", smoothedValue.load());
      Serial.printf("   Baseline: %d\n", baselineValue.load());
      Serial.printf("   Alert count: %lu\n\n", alertCount.load());
    }
    else if (cmd == "reset") {
      alertCount = 0;
      Serial.println("✅ Alert count reset");
    }
  }
}

/*
 * SENSOR NOTES:
 * 
 * MQ-2: Detects LPG, propane, methane, alcohol, hydrogen, smoke
 * MQ-135: Detects ammonia, sulfide, benzene, smoke, CO2
 * 
 * Calibration:
 * 1. Let sensor warm up for 2+ minutes
 * 2. Calibrate in clean air
 * 3. Adjust thresholds based on your readings
 * 
 * Wiring:
 *   MQ Sensor    ESP32
 *   ---------    -----
 *   VCC   ────── 5V (some need 5V, check your module)
 *   GND   ────── GND
 *   AO    ────── GPIO34 (ADC)
 *   DO    ────── GPIO35 (optional digital)
 * 
 * The digital output triggers when built-in pot threshold exceeded
 * Analog output gives variable reading for better sensitivity
 */
