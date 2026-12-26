#include <Arduino.h>

// Matter over WiFi - ESP32-C6 / ESP32-S3 only
// Requires ESP-IDF generally, but Arduino wrappers exist
// OUTLINE ONLY: all Matter calls are commented out, so no app can find this lamp and no LED is switched

bool lightState = false;

void setup() {
  Serial.begin(115200);
  Serial.println("Matter light bulb: outline only, no Matter device is started");
  
  // Matter.begin(); 
  // Matter.addDevice(lightEndpoint);
}

void loop() {
  // Matter.loop();
  
  if (lightState) {
      // Turn Hardware LED ON
  } else {
      // Turn Hardware LED OFF
  }
}
