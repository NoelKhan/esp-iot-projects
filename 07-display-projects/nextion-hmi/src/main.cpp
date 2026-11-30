#include <Arduino.h>
// Note: Official Nextion library is complex. This is a minimal example sending commands via UART.

#define NEX_SERIAL Serial2

void setup() {
  Serial.begin(115200);
  NEX_SERIAL.begin(9600, SERIAL_8N1, 16, 17); // Rx, Tx
  
  // Reset
  NEX_SERIAL.print("rest");
  NEX_SERIAL.write(0xff);
  NEX_SERIAL.write(0xff);
  NEX_SERIAL.write(0xff);
  delay(100);
  
  // Set Text
  // t0.txt="Hello"
  NEX_SERIAL.print("t0.txt=\"Hello ESP32\"");
  NEX_SERIAL.write(0xff);
  NEX_SERIAL.write(0xff);
  NEX_SERIAL.write(0xff);
}

void loop() {
  // Listen for touch events from Nextion
  if (NEX_SERIAL.available()) {
    byte b = NEX_SERIAL.read();
    Serial.print("Nextion: ");
    Serial.println(b, HEX);
  }
}
