#include <Arduino.h>
// BACnet MS/TP over RS485
// Requires a BACnet stack library (e.g., bacnet-stack) ported to Arduino

void setup() {
  Serial.begin(115200);
  Serial.println("BACnet MS/TP Device");
  
  // RS485 init (UART)
  Serial2.begin(38400); 
}

void loop() {
  // Handle BACnet PDU
}
