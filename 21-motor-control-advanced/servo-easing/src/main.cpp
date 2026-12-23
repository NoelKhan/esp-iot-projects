#include <Arduino.h>
#include <ServoEasing.hpp>

// Smooth Servo Movement
// Prevents "jerk" motion in robotics

ServoEasing servo1;

void setup() {
  Serial.begin(115200);
  servo1.attach(14);
  servo1.setEasingType(EASE_CUBIC_IN_OUT);
}

void loop() {
  // Move to 180 degrees in 2000 ms using Cubic Ease In/Out
  servo1.startEaseToD(180, 2000);  // returns at once, a timer interrupt moves the servo
  
  while(servo1.isMoving()) {
      // Do other stuff
      delay(20);
  }
  
  delay(1000);
  
  // Move back
  servo1.startEaseToD(0, 2000);
  while(servo1.isMoving()) {
      delay(20);
  }
  
  delay(1000);
}
