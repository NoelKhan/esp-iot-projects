#include <Arduino.h>
#include <ESP32Servo.h>

// BLDC Motor control via ESC (Electronic Speed Controller)
// Treated like a Servo

Servo esc;

void setup() {
  esc.attach(13, 1000, 2000); // 1000us - 2000us pulse
  
  // Arming sequence (Typical)
  esc.writeMicroseconds(1000);
  delay(2000); 
}

void loop() {
  // Ramp up
  for (int pwm = 1100; pwm < 1500; pwm += 10) {
      esc.writeMicroseconds(pwm);
      delay(50);
  }
  
  delay(1000);
  
  // Stop
  esc.writeMicroseconds(1000);
  delay(2000);
}
