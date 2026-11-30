#include <Arduino.h>
#include <Preferences.h>

// Preferences: Non-Volatile Storage (NVS) replacement for EEPROM
// Key-Value pair storage

Preferences prefs;

void setup() {
  Serial.begin(115200);
  
  // Open namespace "my-app"
  prefs.begin("my-app", false); // false = R/W
  
  // Get counter
  unsigned int counter = prefs.getUInt("counter", 0);
  
  Serial.printf("Current Counter: %u\n", counter);
  
  // Increment and save
  counter++;
  prefs.putUInt("counter", counter);
  
  prefs.end();
}

void loop() {}
