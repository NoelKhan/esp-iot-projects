#include <Arduino.h>

// ESP32 <-> STM32 UART Communication
// Pin connections:
// ESP32 RX2 (GPIO16) -> STM32 TX
// ESP32 TX2 (GPIO17) -> STM32 RX
// GND -> GND

#define RXD2 16
#define TXD2 17

void setup() {
  Serial.begin(115200);
  // Initialize UART2
  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2);
  Serial.println("ESP32 Ready to communicate with STM32");
}

void loop() {
  // Read from STM32
  if (Serial2.available()) {
    String received = Serial2.readStringUntil('\n');
    Serial.print("Received from STM32: ");
    Serial.println(received);
  }

  // Send to STM32 every 2 seconds
  static unsigned long lastMsg = 0;
  if (millis() - lastMsg > 2000) {
    lastMsg = millis();
    String msg = "Hello from ESP32: " + String(millis());
    Serial2.println(msg);
    Serial.println("Sent to STM32: " + msg);
  }
}
