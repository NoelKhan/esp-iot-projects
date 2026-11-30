#include <Arduino.h>
// Skeleton for Audio Pass-through with Effect
// Requires INMP441 (I2S In) and MAX98357A (I2S Out)

void setup() {
  Serial.begin(115200);
  Serial.println("Voice Changer Effect (Pitch Shift)");
}

void loop() {
  // 1. Read buffer from I2S In
  // 2. Apply Ring Buffer / Granular synthesis effect
  // 3. Write to I2S Out
  delay(10);
}
