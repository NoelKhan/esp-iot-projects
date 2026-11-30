#include <Arduino.h>
#include <BLEMidi.h>

void setup() {
  Serial.begin(115200);
  BLEMidiServer.begin("ESP32 MIDI");
}

void loop() {
  if (BLEMidiServer.isConnected()) {
    // Note On channel 1, Note 60 (C4), velocity 127
    BLEMidiServer.noteOn(0, 60, 127);
    delay(500);
    // Note Off
    BLEMidiServer.noteOff(0, 60, 127);
    delay(500);
  }
}
