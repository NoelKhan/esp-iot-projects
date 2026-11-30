#include <Arduino.h>

// Dynamic Frequency Scaling (DFS)
// Reduce CPU frequency to save power when high processing isn't needed

void setup() {
  Serial.begin(115200);
  
  // Get current
  int freqMHz = getCpuFrequencyMhz();
  Serial.print("Startup Frequency: "); Serial.print(freqMHz); Serial.println(" Mhz");
}

void loop() {
  // High Performance Mode
  setCpuFrequencyMhz(240);
  Serial.println("Performance Mode: 240MHz. Calculating...");
  unsigned long start = micros();
  for(volatile int i=0; i<1000000; i++); // Busy work
  Serial.print("Time taken: "); Serial.println(micros() - start);
  delay(1000);

  // Low Power Mode
  setCpuFrequencyMhz(80);
  // Need to update Serial baud rate matching usually, but ESP32 Arduino core handles it well usually
  Serial.println("Power Saver Mode: 80MHz. Calculating...");
  start = micros();
  for(volatile int i=0; i<1000000; i++); 
  Serial.print("Time taken: "); Serial.println(micros() - start);
  delay(1000);
}
