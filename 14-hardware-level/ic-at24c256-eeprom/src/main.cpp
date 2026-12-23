#include <Arduino.h>
#include <Wire.h>
#include "I2C_eeprom.h"

// AT24C256 I2C EEPROM
// Address 0x50

I2C_eeprom eeprom(0x50, I2C_DEVICESIZE_24LC256);

void setup() {
  Serial.begin(115200);
  Wire.begin();
  eeprom.begin();
  
  // Write
  Serial.println("Writing to EEPROM...");
  eeprom.writeByte(0, 100);
  eeprom.writeByte(1, 200);
  delay(5);
  
  // Read
  Serial.println("Reading from EEPROM...");
  uint8_t val1 = eeprom.readByte(0);
  uint8_t val2 = eeprom.readByte(1);
  
  Serial.printf("Addr 0: %d\n", val1);
  Serial.printf("Addr 1: %d\n", val2);
}

void loop() {
    delay(1000);
}
