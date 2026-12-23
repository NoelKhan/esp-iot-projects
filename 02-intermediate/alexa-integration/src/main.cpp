/**
 * Amazon Alexa Integration
 * Control ESP32 with voice commands via Alexa
 * Uses Sinric Pro for Alexa compatibility
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

#include <SinricPro.h>
#include <SinricProSwitch.h>
#include <SinricProLight.h>
#include <SinricProTemperaturesensor.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* APP_KEY = "YOUR_SINRIC_APP_KEY";
const char* APP_SECRET = "YOUR_SINRIC_APP_SECRET";

// Device IDs from Sinric Pro dashboard
const char* SWITCH_ID = "YOUR_SWITCH_DEVICE_ID";
const char* LIGHT_ID = "YOUR_LIGHT_DEVICE_ID";
const char* TEMP_SENSOR_ID = "YOUR_TEMP_SENSOR_ID";

// Hardware pins
#define RELAY_PIN 25      // Relay for switch
#define LED_PIN 26        // LED for light (PWM capable)
#define TEMP_SENSOR 34    // Temperature sensor pin

// Many relay modules switch on when the pin is LOW. Set this to true for such a module.
#define RELAY_ACTIVE_LOW false

// ============ GLOBALS ============
bool relayState = false;
int lightBrightness = 100;
bool lightState = false;

// ============ OUTPUTS ============
int relayLevel(bool on) {
  return on != RELAY_ACTIVE_LOW ? HIGH : LOW;
}

void setRelay(bool on) {
  relayState = on;
  digitalWrite(RELAY_PIN, relayLevel(on));
}

void updateLight() {
  analogWrite(LED_PIN, lightState ? map(lightBrightness, 0, 100, 0, 255) : 0);
}

// ============ DEVICE CALLBACKS ============

// Switch callback (ON/OFF commands)
bool onPowerState(const String &deviceId, bool &state) {
  Serial.printf("🔌 Switch %s turned %s\n", deviceId.c_str(), state ? "ON" : "OFF");
  
  setRelay(state);
  
  return true;  // Request handled successfully
}

// Light callback (ON/OFF commands)
bool onLightPowerState(const String &deviceId, bool &state) {
  Serial.printf("💡 Light %s turned %s\n", deviceId.c_str(), state ? "ON" : "OFF");
  
  lightState = state;
  
  if (lightState && lightBrightness == 0) lightBrightness = 100;  // "Turn on" has to give light
  updateLight();
  
  return true;
}

// Brightness callback (0-100%)
bool onLightBrightness(const String &deviceId, int &brightness) {
  Serial.printf("🔆 Light brightness set to %d%%\n", brightness);
  
  lightBrightness = constrain(brightness, 0, 100);
  if (lightBrightness > 0) lightState = true;  // "Set the light to 50%" also switches it on
  updateLight();
  
  return true;
}

// Adjustable brightness (increase/decrease by amount)
bool onAdjustBrightness(const String &deviceId, int &brightnessDelta) {
  lightBrightness += brightnessDelta;
  lightBrightness = constrain(lightBrightness, 0, 100);
  
  Serial.printf("🔆 Light brightness adjusted to %d%%\n", lightBrightness);
  
  updateLight();
  
  brightnessDelta = lightBrightness;  // Sinric Pro expects the new brightness here
  return true;
}

// ============ TEMPERATURE SENSOR ============
unsigned long lastTempUpdate = 0;
const unsigned long TEMP_UPDATE_INTERVAL = 60000;  // Update every minute

void updateTemperature() {
  if (millis() - lastTempUpdate >= TEMP_UPDATE_INTERVAL) {
    lastTempUpdate = millis();
    
    // Read temperature (example using analog sensor or DHT)
    // For this example, we'll simulate or use ESP32 internal temp
    float temperature = 0;
    
    #ifdef ESP32
      temperature = temperatureRead();  // Internal temperature sensor
    #else
      // For ESP8266 or external sensor, read from TEMP_SENSOR pin
      int rawValue = analogRead(TEMP_SENSOR);
      temperature = (rawValue / 4095.0) * 100.0;  // Convert to temperature
    #endif
    
    float humidity = 50.0;  // Placeholder - replace with actual sensor
    
    // Send temperature to Sinric Pro
    SinricProTemperaturesensor &tempSensor = SinricPro[TEMP_SENSOR_ID];
    tempSensor.sendTemperatureEvent(temperature, humidity);
    
    Serial.printf("🌡️ Temperature: %.1f°C, Humidity: %.0f%%\n", temperature, humidity);
  }
}

// ============ DEVICE SETUP ============
void setupSinricPro() {
  // Setup callbacks for switch
  SinricProSwitch &mySwitch = SinricPro[SWITCH_ID];
  mySwitch.onPowerState(onPowerState);
  
  // Setup callbacks for light
  SinricProLight &myLight = SinricPro[LIGHT_ID];
  myLight.onPowerState(onLightPowerState);
  myLight.onBrightness(onLightBrightness);
  myLight.onAdjustBrightness(onAdjustBrightness);
  
  // The sensor has to be known before begin(). A device first used later makes the library stop its connection
  // for good, and "turn off" would no longer arrive.
  SinricProTemperaturesensor &tempSensor = SinricPro[TEMP_SENSOR_ID];
  (void)tempSensor;
  
  // Setup Sinric Pro
  SinricPro.onConnected([](){
    Serial.println("✅ Connected to Sinric Pro");
  });
  
  SinricPro.onDisconnected([](){
    Serial.println("⚠️ Disconnected from Sinric Pro");
  });
  
  SinricPro.begin(APP_KEY, APP_SECRET);
}

// ============ SETUP ============
void setup() {
  // Relay off first. The level is set before the pin becomes an output, so the relay does not click on.
  digitalWrite(RELAY_PIN, relayLevel(false));
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🎤 Amazon Alexa Integration");
  Serial.println("============================\n");
  
  // Setup pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(TEMP_SENSOR, INPUT);
  
  analogWrite(LED_PIN, 0);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ WiFi connected: " + WiFi.localIP().toString());
  
  // Setup Sinric Pro
  setupSinricPro();
  
  Serial.println("\n✅ Ready! Try these voice commands:");
  Serial.println("   'Alexa, turn on the switch'");
  Serial.println("   'Alexa, turn off the light'");
  Serial.println("   'Alexa, set light to 50%'");
  Serial.println("   'Alexa, brighten the light'");
  Serial.println("   'Alexa, what's the temperature?'\n");
}

// ============ LOOP ============
void loop() {
  SinricPro.handle();
  updateTemperature();
}

/*
 * SINRIC PRO SETUP:
 * 
 * 1. Create Account:
 *    - Go to https://sinric.pro
 *    - Sign up for free account
 * 
 * 2. Get Credentials:
 *    - Go to "Credentials" page
 *    - Copy App Key and App Secret
 *    - Add them to the code above
 * 
 * 3. Create Devices:
 *    a) Create "Switch" device:
 *       - Name: "My Switch" (or any name)
 *       - Type: Smart Switch
 *       - Copy Device ID
 *    
 *    b) Create "Light" device:
 *       - Name: "My Light"
 *       - Type: Smart Light Bulb
 *       - Enable brightness control
 *       - Copy Device ID
 *    
 *    c) Create "Temperature Sensor":
 *       - Name: "Room Temperature"
 *       - Type: Temperature Sensor
 *       - Copy Device ID
 * 
 * 4. Link Alexa:
 *    - Open Alexa app on phone
 *    - Go to Skills & Games
 *    - Search for "Sinric Pro"
 *    - Enable skill and link account
 *    - Say "Alexa, discover devices"
 *    - Wait 20 seconds
 * 
 * 5. Test:
 *    - Say "Alexa, turn on My Switch"
 *    - Say "Alexa, set My Light to 50%"
 *    - Say "Alexa, what's the temperature?"
 * 
 * VOICE COMMANDS:
 * - "Alexa, turn on/off [device name]"
 * - "Alexa, set [light name] to [0-100]%"
 * - "Alexa, brighten/dim [light name]"
 * - "Alexa, what's the temperature?"
 * - "Alexa, is [switch name] on?"
 * 
 * SUPPORTED DEVICES:
 * - Smart Switch
 * - Smart Light (with brightness)
 * - Temperature Sensor
 * - Motion Sensor
 * - Contact Sensor
 * - Doorbell
 * - Fan
 * - Thermostat
 * - TV
 * - And more...
 * 
 * FREE TIER:
 * - 3 devices
 * - Unlimited commands
 * - Alexa + Google Home
 * 
 * PRO ($5/month):
 * - Unlimited devices
 * - Custom actions
 * - Data logging
 * - Advanced features
 * 
 * WIRING:
 *   Component   ESP32
 *   ---------   -----
 *   Relay    ── GPIO25 (see RELAY_ACTIVE_LOW)
 *   LED      ── GPIO26 (PWM)
 *   Sensor   ── GPIO34
 */
