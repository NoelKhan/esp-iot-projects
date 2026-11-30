#include <Arduino.h>
#include "Adafruit_seesaw.h"

// Adafruit STEMMA Soil Sensor (Capacitive Moisture)
// Uses I2C

Adafruit_seesaw ss;

void setup() {
  Serial.begin(115200);

  if (!ss.begin(0x36)) {
    Serial.println("ERROR! seesaw not found");
    while(1) delay(1);
  } else {
    Serial.print("seesaw started! version: ");
    Serial.println(ss.getVersion(), HEX);
  }
}

void loop() {
  float tempC = ss.getTemp();
  uint16_t capread = ss.touchRead(0);

  Serial.print("Temperature: "); Serial.print(tempC); Serial.println("*C");
  Serial.print("Capacitive: "); Serial.println(capread);
  
  if (capread < 500) {
      Serial.println("Warning: Soil is dry!");
  }
  
  delay(1000);
}
