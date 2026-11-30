#include <Arduino.h>
#include "PCF8574.h"

// PCF8574 I2C I/O Expander
// Address 0x20 is typical

PCF8574 pcf(0x20);

void setup() {
  Serial.begin(115200);
  Wire.begin();
  
  if (!pcf.begin()) {
    Serial.println("could not initialize...");
    while(1);
  }
  
  if (!pcf.isConnected()) {
    Serial.println("=> not connected");
    while(1);
  }
}

void loop() {
  // Blink all pins on expander
  pcf.write8(0x00); // ALL LOW
  delay(500);
  pcf.write8(0xFF); // ALL HIGH
  delay(500);
}
