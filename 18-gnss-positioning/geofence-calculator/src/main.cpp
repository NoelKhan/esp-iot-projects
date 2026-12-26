#include <Arduino.h>
#include <TinyGPSPlus.h>

// CALCULATION EXAMPLE ONLY: it uses a fixed position. No GPS module is read, so it always reports "inside"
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
  
  // Calculate distance
  // Fixed example position near the tower. With a GPS module: gps.location.lat() and gps.location.lng(), and only
  // while gps.location.isValid() and gps.location.age() is small
  double currentLat = 48.8585; 
  double currentLng = 2.2946;
  
  double distance = gps.distanceBetween(currentLat, currentLng, TARGET_LAT, TARGET_LNG);
  
  Serial.print("Example position, no GPS. Distance to target: ");
  Serial.print(distance);
  Serial.println(" meters");
  
  if (distance < RADIUS_METERS) {
      Serial.println("EXAMPLE STATUS: INSIDE ZONE");
  } else {
      Serial.println("EXAMPLE STATUS: OUTSIDE ZONE");
  }
  
  delay(2000);
}
