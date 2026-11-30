#include <Arduino.h>
// NES Emulation on ESP32 is usually done via "nofrendo" port
// See: https://github.com/espressif/esp32-nesemu
// This file serves as the project entry point marker.

void setup() {
  Serial.begin(115200);
  Serial.println("Start NES Emulator...");
  // Mount SD, Load ROM, Start Display
}

void loop() {
  // Emulation loop
}
