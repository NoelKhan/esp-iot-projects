/**
 * Matter Protocol Device (ESP32)
 * Smart home standard - works with Apple Home, Google, Alexa
 * Requires ESP-IDF or ESP-Matter SDK
 */

#include <Arduino.h>

// Note: Matter requires ESP-IDF framework
// This is a conceptual example showing the structure

#ifdef ESP32

#include <WiFi.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Device info
#define DEVICE_NAME "ESP32 Light"
#define VENDOR_ID 0xFFF1        // Test vendor ID
#define PRODUCT_ID 0x8000       // Test product ID

// Pins
#define LED_PIN 2
#define BUTTON_PIN 0

// ============ DEVICE STATE ============
struct LightState {
  bool on;
  uint8_t brightness;    // 0-254
  uint16_t hue;          // 0-359
  uint8_t saturation;    // 0-254
} light = {false, 254, 0, 0};

// ============ MATTER CALLBACKS (Conceptual) ============
// In actual Matter implementation, these are called by the Matter stack

// Prototypes (Arduino generates these for .ino sketches)
void onOnOffChange(bool newState);
void onBrightnessChange(uint8_t newBrightness);
void onColorChange(uint16_t hue, uint8_t saturation);
void applyLightState();
void checkButton();
void setupMatter();
void printQRCode();

void onOnOffChange(bool newState) {
  Serial.printf("💡 On/Off: %s\n", newState ? "ON" : "OFF");
  light.on = newState;
  applyLightState();
}

void onBrightnessChange(uint8_t newBrightness) {
  Serial.printf("🔆 Brightness: %d\n", newBrightness);
  light.brightness = newBrightness;
  applyLightState();
}

void onColorChange(uint16_t hue, uint8_t saturation) {
  Serial.printf("🎨 Color: H=%d S=%d\n", hue, saturation);
  light.hue = hue;
  light.saturation = saturation;
  applyLightState();
}

// ============ LED CONTROL ============
void applyLightState() {
  if (!light.on) {
    // LED off (the pin is driven by LEDC, so digitalWrite() would do nothing)
    ledcWrite(0, 0);
    return;
  }
  
  // For simple LED, just use brightness
  int pwmValue = map(light.brightness, 0, 254, 0, 255);
  
  ledcWrite(0, pwmValue);
  
  Serial.printf("   Applied: On=%d Bright=%d Hue=%d Sat=%d\n",
                light.on, light.brightness, light.hue, light.saturation);
}

// ============ BUTTON HANDLING ============
void checkButton() {
  static bool lastState = HIGH;
  static unsigned long lastPress = 0;
  
  bool currentState = digitalRead(BUTTON_PIN);
  
  if (currentState == LOW && lastState == HIGH && millis() - lastPress > 200) {
    lastPress = millis();
    
    // Toggle light
    light.on = !light.on;
    Serial.printf("🔘 Button pressed - Light %s\n", light.on ? "ON" : "OFF");
    
    // In Matter, this would notify the controller:
    // matter_notify_attribute_change(endpoint, OnOff::Id, OnOff::Attributes::OnOff::Id);
    
    applyLightState();
  }
  
  lastState = currentState;
}

// ============ SIMULATED MATTER SETUP ============
void setupMatter() {
  Serial.println("\n📱 Matter Device Setup");
  Serial.println("======================\n");
  
  Serial.println("Device Info:");
  Serial.printf("   Name: %s\n", DEVICE_NAME);
  Serial.printf("   Vendor ID: 0x%04X\n", VENDOR_ID);
  Serial.printf("   Product ID: 0x%04X\n", PRODUCT_ID);
  
  Serial.println("\nSupported Clusters:");
  Serial.println("   - On/Off (0x0006)");
  Serial.println("   - Level Control (0x0008)");
  Serial.println("   - Color Control (0x0300)");
  
  Serial.println("\n⚠️ Note: This is a conceptual example.");
  Serial.println("   For real Matter support, use:");
  Serial.println("   - ESP-IDF with ESP-Matter SDK");
  Serial.println("   - Or connectedhomeip SDK\n");
}

void printQRCode() {
  // Matter uses QR codes for commissioning
  // Format: MT:Y.K9042C00KA0648G00
  
  Serial.println("📲 Commissioning:");
  Serial.println("   Manual Code: 34970112332");
  Serial.println("   QR Code: [Would display setup QR]");
  Serial.println("\n   Scan with Apple Home, Google Home,");
  Serial.println("   Amazon Alexa, or SmartThings\n");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  #ifdef ESP32
    // Setup PWM for LED
    ledcSetup(0, 5000, 8);
    ledcAttachPin(LED_PIN, 0);
  #endif
  
  // Connect WiFi (Matter requires network)
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup Matter
  setupMatter();
  printQRCode();
  
  Serial.println("✅ Ready!");
  Serial.println("   Press button to toggle light");
  Serial.println("   Or send commands via Serial:\n");
  Serial.println("   on    - Turn on");
  Serial.println("   off   - Turn off");
  Serial.println("   b:N   - Set brightness (0-254)");
  Serial.println("   h:N   - Set hue (0-359)");
  Serial.println("   s:N   - Set saturation (0-254)\n");
}

// ============ LOOP ============
void loop() {
  // Check physical button
  checkButton();
  
  // Handle serial commands (simulate Matter commands)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "on") {
      onOnOffChange(true);
    }
    else if (cmd == "off") {
      onOnOffChange(false);
    }
    else if (cmd.startsWith("b:")) {
      int brightness = cmd.substring(2).toInt();
      onBrightnessChange(constrain(brightness, 0, 254));
    }
    else if (cmd.startsWith("h:")) {
      int hue = cmd.substring(2).toInt();
      onColorChange(constrain(hue, 0, 359), light.saturation);
    }
    else if (cmd.startsWith("s:")) {
      int sat = cmd.substring(2).toInt();
      onColorChange(light.hue, constrain(sat, 0, 254));
    }
    else if (cmd == "status") {
      Serial.printf("\nStatus: On=%d Bright=%d Hue=%d Sat=%d\n\n",
                    light.on, light.brightness, light.hue, light.saturation);
    }
  }
  
  delay(10);
}

#else
  #error "This example requires ESP32"
#endif

/*
 * ACTUAL MATTER IMPLEMENTATION:
 * 
 * 1. Use ESP-IDF (not Arduino)
 * 2. Install ESP-Matter SDK:
 *    https://github.com/espressif/esp-matter
 * 
 * 3. Basic ESP-Matter light example structure:
 *
 *    #include <esp_matter.h>
 *    #include <app/server/Server.h>
 *    
 *    using namespace chip::app::Clusters;
 *    using namespace esp_matter;
 *    
 *    // Create device
 *    node::config_t node_config;
 *    node_t *node = node::create(&node_config, NULL, NULL);
 *    
 *    // Add light endpoint
 *    extended_color_light::config_t light_config;
 *    endpoint_t *endpoint = extended_color_light::create(node, &light_config, ENDPOINT_FLAG_NONE, NULL);
 *    
 *    // Start Matter
 *    esp_matter::start(on_attribute_update);
 *    
 * 4. For Arduino-like experience, check:
 *    https://github.com/espressif/arduino-esp32 (Matter support in progress)
 */
