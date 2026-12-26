#include <Arduino.h>
// OUTLINE ONLY: it does not read, change or play any sound yet
// Requires INMP441 (I2S In) and MAX98357A (I2S Out)

void setup() {
  Serial.begin(115200);
  Serial.println("Voice changer: outline only, no sound is processed yet");
}

void loop() {
  // 1. Read buffer from I2S In
  // 2. Apply Ring Buffer / Granular synthesis effect
  // 3. Write to I2S Out
  delay(10);
}
