#include <Arduino.h>
#include <TinyGPSPlus.h>

// Geofencing Logic
// Calculate distance to target

TinyGPSPlus gps;

// Target: Eiffel Tower
const double TARGET_LAT = 48.8584;
const double TARGET_LNG = 2.2945;
const double RADIUS_METERS = 100.0;

void setup() {
  Serial.begin(115200);
}

void loop() {
  // Simulate reading logic (usually from Serial)
  
  // Calculate distance
  // Only valid if we had a fix. Simulating a fix near the tower:
  double currentLat = 48.8585; 
  double currentLng = 2.2946;
  
  double distance = gps.distanceBetween(currentLat, currentLng, TARGET_LAT, TARGET_LNG);
  
  Serial.print("Distance to Target: ");
  Serial.print(distance);
  Serial.println(" meters");
  
  if (distance < RADIUS_METERS) {
      Serial.println("STATUS: INSIDE ZONE");
  } else {
      Serial.println("STATUS: OUTSIDE ZONE");
  }
  
  delay(2000);
}
