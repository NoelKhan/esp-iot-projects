#include <Arduino.h>
#include <ESP32Encoder.h>

// Use ESP32Encoder library for hardware PCNT support
ESP32Encoder encoder;

// Motor Driver Pins (L298N)
const int IN1 = 18;
const int IN2 = 19;
const int ENABLE = 21;

void setup() {
  Serial.begin(115200);
  
  // Encoder A, B pins
  encoder.attachHalfQuad(32, 33);
  encoder.setCount(0);
  
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENABLE, OUTPUT);
  
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENABLE, 150); // PWM speed
}

void loop() {
  long count = encoder.getCount();
  Serial.print("Encoder: ");
  Serial.println(count);
  
  // Simple check: stop after 5000 ticks
  if (abs(count) > 5000) {
    analogWrite(ENABLE, 0); 
  }
  delay(100);
}
