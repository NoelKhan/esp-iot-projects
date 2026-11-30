#include <Wire.h>
#include "Adafruit_DRV2605.h"

Adafruit_DRV2605 drv;

void setup() {
  Serial.begin(9600);
  Serial.println("DRV2605 Haptic Motor Test");
  drv.begin();
  
  drv.selectLibrary(1); // Real Time Playback or Preset
  
  // I2C trigger by default
  drv.setMode(DRV2605_MODE_INTTRIG); 
}

void loop() {
  Serial.println("Effect #1");
  drv.setWaveform(0, 1);  // play effect 
  drv.setWaveform(1, 0);       // end waveform
  drv.go(); // fire
  delay(1000);

  Serial.println("Effect #14");
  drv.setWaveform(0, 14);  // play effect 
  drv.setWaveform(1, 0);       // end waveform
  drv.go();
  delay(1000);
}
