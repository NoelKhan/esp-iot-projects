#include <Arduino.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>

// GPS Module (NEO-6M)
// TX -> GPIO 16, RX -> GPIO 17

TinyGPSPlus gps;
SoftwareSerial ss(16, 17); // RX, TX

void setup() {
  Serial.begin(115200);
  ss.begin(9600);
  Serial.println("GPS Data Logger Start");
}

void loop() {
  while (ss.available() > 0) {
    if (gps.encode(ss.read())) {
      if (gps.location.isValid()) {
        Serial.print("Lat: "); Serial.print(gps.location.lat(), 6);
        Serial.print(" Lng: "); Serial.print(gps.location.lng(), 6);
        Serial.print(" Alt: "); Serial.println(gps.altitude.meters());
      } else {
        Serial.println("GPS Fix Pending...");
      }
    }
  }
}
