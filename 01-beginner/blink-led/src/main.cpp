/**
 * Blink LED - Starter Project
 * Works on ESP32, ESP32-S3, and ESP8266
 */

#include <Arduino.h>

// LED pins vary by board
#ifdef ESP32
  #define LED_PIN 2  // Built-in LED on most ESP32 boards
#elif defined(ESP8266)
  #define LED_PIN LED_BUILTIN  // Usually GPIO2
#endif

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  
  Serial.println("\n=== Blink LED Project ===");
  
  #ifdef ESP32
    Serial.printf("Chip Model: %s\n", ESP.getChipModel());
    Serial.printf("Chip Cores: %d\n", ESP.getChipCores());
    Serial.printf("Flash Size: %d MB\n", ESP.getFlashChipSize() / 1024 / 1024);
  #elif defined(ESP8266)
    Serial.printf("Chip ID: %08X\n", ESP.getChipId());
    Serial.printf("Flash Size: %d KB\n", ESP.getFlashChipRealSize() / 1024);
  #endif
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  Serial.println("LED ON");
  delay(1000);
  
  digitalWrite(LED_PIN, LOW);
  Serial.println("LED OFF");
  delay(1000);
}
