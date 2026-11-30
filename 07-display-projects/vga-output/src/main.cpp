#include <Arduino.h>
// VGA output requires specific high-speed libraries often not in standard registry.
// Recommend: https://github.com/bitluni/ESP32Lib for VGA/Composite

void setup() {
  Serial.begin(115200);
  Serial.println("VGA Output requires bitluni's ESP32Lib");
  Serial.println("See: https://github.com/bitluni/ESP32Lib");
}

void loop() {
}
