#include <Arduino.h>
// CANopen is complex. 
// Uses "CANopenNode" stack usually.
// This is a placeholder for the structure.

#include "CAN.h"

void setup() {
  Serial.begin(115200);
  Serial.println("CANopen Node (LSS Slave)");
  CAN.begin();
}

void loop() {
  // Stack process
}
