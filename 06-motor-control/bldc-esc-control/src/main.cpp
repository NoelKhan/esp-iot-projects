#include <Arduino.h>
#include <ESP32Servo.h>

// Basic ESC control using Servo library (50Hz PWM, 1000-2000us)
Servo esc;
const int ESC_PIN = 18;
const int POT_PIN = 34; // Potentiometer for speed

void setup() {
  Serial.begin(115200);
  
  // Attach to pin
  esc.attach(ESC_PIN, 1000, 2000);
  
  // Calibration sequence can be added here (Max -> Min)
  // For now we arm at min
  Serial.println("Arming ESC...");
  esc.writeMicroseconds(1000); 
  delay(5000); // Wait for arm
  Serial.println("ESC Armed. Use Potentiometer to control speed.");
}

void loop() {
  int val = analogRead(POT_PIN);
  int throttle = map(val, 0, 4095, 1000, 2000);
  
  esc.writeMicroseconds(throttle);
  
  // Safety: Don't flood serial
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 500) {
      Serial.print("Throttle: "); Serial.println(throttle);
      lastPrint = millis();
  }
}
