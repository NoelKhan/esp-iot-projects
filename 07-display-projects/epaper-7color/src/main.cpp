#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <GxEPD2_7C.h> // If available in version, otherwise uses generic

// Example for a Waveshare 5.65" 7-Color Display (Logic only)

void setup() {
  Serial.begin(115200);
  Serial.println("ePaper 7-Color Demo");
  // Requires correct GxEPD2 class init mostly dependent on exact panel model.
}

void loop() {
}
