#include <Arduino.h>
// OUTLINE ONLY: no sensor is read and nothing is detected. Edge Impulse requires downloading a trained model library.
// See: https://docs.edgeimpulse.com/docs/development-platforms/officially-supported-mcu-targets/espressif-esp32

void setup() {
  Serial.begin(115200);
  Serial.println("Edge Impulse vibration: outline only, nothing is detected");
}

void loop() {
  Serial.println("Outline only: no sensor, no model");
  // 1. Read raw data (accelerometer / microphone)
  // 2. run_classifier(&signal, &result, debug_mode)
  // 3. Print predictions
  
  delay(2000);
}
