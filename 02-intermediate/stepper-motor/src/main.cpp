/**
 * Stepper Motor Controller (A4988/DRV8825)
 * Position control, acceleration profiles
 * G-code compatible commands
 */

#include <Arduino.h>
#include <AccelStepper.h>

// ============ CONFIGURATION ============
// Stepper driver pins
#define STEP_PIN 2
#define DIR_PIN 4
#define ENABLE_PIN 5

// Microstepping (set on driver)
#define MICROSTEPS 16

// Motor specs
#define STEPS_PER_REV 200        // 1.8° motor
#define MM_PER_REV 8.0           // Lead screw pitch

// Limits
#define MAX_SPEED 2000           // Steps per second
#define MAX_ACCEL 1000           // Steps per second²
#define HOME_SPEED 500

// Endstop (optional)
#define ENDSTOP_PIN 15
#define USE_ENDSTOP true

// ============ GLOBALS ============
AccelStepper stepper(AccelStepper::DRIVER, STEP_PIN, DIR_PIN);

float stepsPerMM;
long currentPosition = 0;
bool isHomed = false;

// ============ MOTOR CONTROL ============
void enableMotor(bool enable) {
  digitalWrite(ENABLE_PIN, !enable);  // Active LOW
  Serial.printf("Motor %s\n", enable ? "ENABLED" : "DISABLED");
}

void setSpeedRPM(float rpm) {
  float stepsPerSec = (rpm * STEPS_PER_REV * MICROSTEPS) / 60.0;
  stepper.setMaxSpeed(stepsPerSec);
  Serial.printf("Speed set to %.1f RPM (%.0f steps/s)\n", rpm, stepsPerSec);
}

void moveSteps(long steps) {
  Serial.printf("Moving %ld steps...\n", steps);
  stepper.move(steps);
}

void moveToPosition(long position) {
  Serial.printf("Moving to position %ld...\n", position);
  stepper.moveTo(position);
}

void moveMM(float mm) {
  long steps = mm * stepsPerMM;
  Serial.printf("Moving %.2f mm (%ld steps)...\n", mm, steps);
  stepper.move(steps);
}

void moveToMM(float mm) {
  long steps = mm * stepsPerMM;
  Serial.printf("Moving to %.2f mm (position %ld)...\n", mm, steps);
  stepper.moveTo(steps);
}

// ============ HOMING ============
bool homeAxis() {
  if (!USE_ENDSTOP) {
    Serial.println("⚠️ No endstop configured");
    stepper.setCurrentPosition(0);
    isHomed = true;
    return true;
  }
  
  Serial.println("🏠 Homing...");
  enableMotor(true);
  
  stepper.setSpeed(-HOME_SPEED);
  
  // Move towards endstop
  while (digitalRead(ENDSTOP_PIN) == HIGH) {
    stepper.runSpeed();
    yield();
  }
  
  // Back off
  stepper.move(MICROSTEPS * 10);
  while (stepper.distanceToGo() != 0) {
    stepper.run();
    yield();
  }
  
  // Slow approach
  stepper.setSpeed(-HOME_SPEED / 4);
  while (digitalRead(ENDSTOP_PIN) == HIGH) {
    stepper.runSpeed();
    yield();
  }
  
  stepper.setCurrentPosition(0);
  isHomed = true;
  
  Serial.println("✅ Homed successfully");
  return true;
}

// ============ G-CODE PARSER ============
void processGCode(String line) {
  line.trim();
  line.toUpperCase();
  
  if (line.length() == 0 || line.startsWith(";")) return;
  
  char cmd = line.charAt(0);
  int code = line.substring(1).toInt();
  
  // Extract parameters
  float x = NAN, f = NAN;
  int xIdx = line.indexOf('X');
  int fIdx = line.indexOf('F');
  
  if (xIdx >= 0) x = line.substring(xIdx + 1).toFloat();
  if (fIdx >= 0) f = line.substring(fIdx + 1).toFloat();
  
  switch (cmd) {
    case 'G':
      switch (code) {
        case 0:  // Rapid move
        case 1:  // Linear move
          if (!isnan(f)) setSpeedRPM(f);
          if (!isnan(x)) moveToMM(x);
          break;
        case 28: // Home
          homeAxis();
          break;
        case 90: // Absolute positioning
          Serial.println("Absolute mode");
          break;
        case 91: // Relative positioning
          Serial.println("Relative mode");
          break;
        case 92: // Set position
          if (!isnan(x)) {
            stepper.setCurrentPosition(x * stepsPerMM);
            Serial.printf("Position set to %.2f mm\n", x);
          }
          break;
      }
      break;
      
    case 'M':
      switch (code) {
        case 17: // Enable motors
          enableMotor(true);
          break;
        case 18: // Disable motors
        case 84:
          enableMotor(false);
          break;
        case 114: // Get position
          Serial.printf("Position: %.2f mm (%ld steps)\n", 
                        stepper.currentPosition() / stepsPerMM,
                        stepper.currentPosition());
          break;
        case 119: // Endstop status
          Serial.printf("Endstop: %s\n", 
                        digitalRead(ENDSTOP_PIN) == LOW ? "TRIGGERED" : "open");
          break;
      }
      break;
  }
}

// ============ DEMO SEQUENCE ============
void runDemo() {
  Serial.println("\n🎬 Running demo sequence...\n");
  
  enableMotor(true);
  
  // Square wave motion
  for (int i = 0; i < 3; i++) {
    Serial.printf("Cycle %d/3\n", i + 1);
    
    moveToMM(50);
    while (stepper.distanceToGo() != 0) {
      stepper.run();
      yield();
    }
    delay(500);
    
    moveToMM(0);
    while (stepper.distanceToGo() != 0) {
      stepper.run();
      yield();
    }
    delay(500);
  }
  
  Serial.println("\n✅ Demo complete\n");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚙️ Stepper Motor Controller");
  Serial.println("===========================\n");
  
  // Initialize pins
  pinMode(ENABLE_PIN, OUTPUT);
  digitalWrite(ENABLE_PIN, HIGH);  // Disabled
  
  if (USE_ENDSTOP) {
    pinMode(ENDSTOP_PIN, INPUT_PULLUP);
  }
  
  // Calculate steps per mm
  stepsPerMM = (STEPS_PER_REV * MICROSTEPS) / MM_PER_REV;
  Serial.printf("Steps per mm: %.2f\n", stepsPerMM);
  
  // Configure stepper
  stepper.setMaxSpeed(MAX_SPEED);
  stepper.setAcceleration(MAX_ACCEL);
  
  Serial.println("\n📋 Commands:");
  Serial.println("   G0/G1 X<mm> F<rpm> - Move to position");
  Serial.println("   G28                - Home axis");
  Serial.println("   G92 X<mm>          - Set position");
  Serial.println("   M17                - Enable motor");
  Serial.println("   M18/M84            - Disable motor");
  Serial.println("   M114               - Get position");
  Serial.println("   M119               - Endstop status");
  Serial.println("   demo               - Run demo\n");
}

// ============ LOOP ============
void loop() {
  // Run stepper
  stepper.run();
  
  // Handle Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd.equalsIgnoreCase("demo")) {
      runDemo();
    } else {
      processGCode(cmd);
    }
  }
}
