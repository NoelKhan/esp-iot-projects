#include <Arduino.h>
#include <AccelStepper.h>

// Stepper Motor with Acceleration
// Uses A4988 / DRV8825 driver
#define DIR_PIN 26
#define STEP_PIN 25

AccelStepper stepper(AccelStepper::DRIVER, STEP_PIN, DIR_PIN);

void setup() {
  // Max Speed (steps/sec)
  stepper.setMaxSpeed(1000);
  // Acceleration (steps/sec^2)
  stepper.setAcceleration(500);
  
  // Target position
  stepper.moveTo(2000);
}

void loop() {
  if (stepper.distanceToGo() == 0) {
      stepper.moveTo(-stepper.currentPosition()); // Move back
  }
  stepper.run(); // Must call as often as possible to generate pulses
}
