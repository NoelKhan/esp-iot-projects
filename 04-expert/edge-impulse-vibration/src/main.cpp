#include <Arduino.h>
// Note: This is a skeleton. Edge Impulse requires downloading a trained model library.
// See: https://docs.edgeimpulse.com/docs/development-platforms/officially-supported-mcu-targets/espressif-esp32

void setup() {
  Serial.begin(115200);
  Serial.println("Edge Impulse Inferencing Demo");
}

void loop() {
  Serial.println("Simulating inference...");
  // 1. Read raw data (accelerometer / microphone)
  // 2. run_classifier(&signal, &result, debug_mode)
  // 3. Print predictions
  
  delay(2000);
}
