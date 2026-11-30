/**
 * ESP32 Unit Testing Framework
 * This project uses PlatformIO's Unity test framework
 * Tests are located in the test/ folder
 * 
 * Run tests with: pio test
 */

#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 Unit Testing Framework");
  Serial.println("Run 'pio test' to execute tests");
}

void loop() {
  delay(1000);
}
