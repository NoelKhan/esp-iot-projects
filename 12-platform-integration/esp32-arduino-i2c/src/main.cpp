#include <Arduino.h>
#include <Wire.h>

// ESP32 <-> Arduino I2C
// ESP32 is Master, Arduino is Slave (Address 0x08)
// SDA -> SDA, SCL -> SCL, GND -> GND (Logic Level Converter recommended if Arduino is 5V)

#define SLAVE_ADDR 0x08

void setup() {
  Serial.begin(115200);
  Wire.begin(); // Join bus as master
  Serial.println("I2C Master Initialized");
}

void loop() {
  Serial.println("Sending data to Arduino...");
  
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write("ESP32"); 
  Wire.write(random(0, 255));
  Wire.endTransmission();

  delay(100);

  Serial.println("Requesting data from Arduino...");
  Wire.requestFrom(SLAVE_ADDR, 6); // Request 6 bytes
  
  while (Wire.available()) {
    char c = Wire.read();
    Serial.print(c);
  }
  Serial.println();

  delay(2000);
}
