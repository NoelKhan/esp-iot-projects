#include <Arduino.h>
#include <ServoEasing.hpp>

// Smooth Servo Movement
// Prevents "jerk" motion in robotics

ServoEasing servo1;

void setup() {
  Serial.begin(115200);
  servo1.attach(14);
}

void loop() {
  // Move to 180 degrees in 2000 ms using Cubic Ease In/Out
  servo1.startEaseTo(180, 2000, DO_NOT_WAIT);
  
  while(servo1.isMoving()) {
      // Do other stuff
      delay(20);
  }
  
  delay(1000);
  
  // Move back
  servo1.startEaseTo(0, 2000);
  delay(1000);
}
