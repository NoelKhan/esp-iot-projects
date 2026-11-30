#include <Arduino.h>
#include <AccelStepper.h>

// Define a stepper and the pins it will use
// A4988 / DRV8825: DIR = 2, STEP = 4
AccelStepper stepper(AccelStepper::DRIVER, 4, 2);

void setup() {  
  Serial.begin(115200);

  // Change these to suit your stepper if you want high speed
  stepper.setMaxSpeed(1000);
  stepper.setAcceleration(500);
  
  stepper.moveTo(2000);
}

void loop() {
  if (stepper.distanceToGo() == 0) {
     // Random target
     stepper.moveTo(-stepper.currentPosition());
  }
  stepper.run();
}
