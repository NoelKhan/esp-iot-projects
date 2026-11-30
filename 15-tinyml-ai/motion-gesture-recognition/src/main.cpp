#include <Arduino.h>
// Simplified structure for Motion Classification
// Usually involves collecting accelerometer data (x,y,z) over a time window

void setup() {
  Serial.begin(115200);
  Serial.println("Motion Classifier Initialized");
}

void loop() {
  // 1. Collect Data (Windowing)
  float features[10]; // e.g., RMS, Mean, StdDev of Accel X/Y/Z
  
  // Simulating feature extraction
  for(int i=0; i<10; i++) features[i] = random(0, 100) / 10.0;

  // 2. Inference (Simple Decision Tree Hardcoded logic for demo)
  // In real TinyML, this would be `interpreter->Invoke()`
  
  float result = 0.0;
  // Simulated "Model"
  if (features[0] > 5.0 && features[2] < 2.0) {
      Serial.println("Gesture: WAVE");
  } else if (features[0] < 2.0) {
      Serial.println("Gesture: IDLE");
  } else {
      Serial.println("Gesture: UNKNOWN");
  }
  
  delay(500);
}
