/**
 * Stepper Motor Controller (A4988/DRV8825)
 * Position control with acceleration, homing, a few G-code commands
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
#define AXIS_LENGTH_MM 200.0     // Usable travel, measured from the endstop. Set this to your axis

// Endstop at position 0, the negative end of the axis
#define USE_ENDSTOP true
#define ENDSTOP_PIN 15
#define ENDSTOP_PRESSED LOW      // Safer: a normally closed switch and HIGH. A broken wire then counts as pressed
#define BACKOFF_MM 2.0           // How far to move off the endstop, more than the switch needs to open

// ============ GLOBALS ============
AccelStepper stepper(AccelStepper::DRIVER, STEP_PIN, DIR_PIN);

const float stepsPerMM = (STEPS_PER_REV * MICROSTEPS) / MM_PER_REV;
bool enabled = false;
bool positionKnown = false;      // after homing or G92, lost whenever the driver is switched off
bool relativeMode = false;
float moveSpeed = MAX_SPEED;     // set by F

// What the motor is doing. loop() takes one small step of it at a time, so serial commands always get through
enum State { IDLE, MOVING, HOME_FAST, HOME_BACKOFF, HOME_SLOW, DEMO };
State state = IDLE;
unsigned long homeStart = 0;
int demoStep = 0;
bool demoPausing = false;
unsigned long demoPauseStart = 0;

// ============ MOTOR CONTROL ============
void enableMotor() {
  enabled = true;
  digitalWrite(ENABLE_PIN, LOW);  // Active LOW
  Serial.println("Motor ENABLED");
}

// Stops at once, cancels whatever was running and switches the driver off
void disableMotor() {
  digitalWrite(ENABLE_PIN, HIGH);
  enabled = false;
  positionKnown = false;  // the axis can be moved by hand now
  state = IDLE;
  stepper.setCurrentPosition(stepper.currentPosition());  // also clears the target and the speed
  Serial.println("Motor DISABLED");
}

void fail(const char* reason) {
  Serial.printf("❌ %s\n", reason);
  disableMotor();
}

bool endstopPressed() {
  return USE_ENDSTOP && digitalRead(ENDSTOP_PIN) == ENDSTOP_PRESSED;
}

void setSpeedRPM(float rpm) {
  moveSpeed = (rpm * STEPS_PER_REV * MICROSTEPS) / 60.0;
  if (moveSpeed > MAX_SPEED) moveSpeed = MAX_SPEED;
  Serial.printf("Speed set to %.0f steps/s\n", moveSpeed);
}

// False, and no move, when the target is off the axis
bool moveToMM(float mm) {
  if (mm < 0 || mm > AXIS_LENGTH_MM) {
    Serial.printf("❌ %.2f mm is outside 0 to %.0f mm, not moving\n", mm, AXIS_LENGTH_MM);
    return false;
  }
  Serial.printf("Moving to %.2f mm...\n", mm);
  stepper.setMaxSpeed(moveSpeed);
  stepper.moveTo(lroundf(mm * stepsPerMM));
  return true;
}

// ============ HOMING ============
void startHoming() {
  if (!USE_ENDSTOP) {
    Serial.println("❌ No endstop configured. Move the axis to its start by hand, then send G92 X0");
    return;
  }
  Serial.println("🏠 Homing...");
  enableMotor();
  positionKnown = false;
  state = HOME_FAST;
  homeStart = millis();
  stepper.setCurrentPosition(0);
  stepper.setMaxSpeed(MAX_SPEED);
  stepper.setSpeed(-HOME_SPEED);
}

void runHoming() {
  // The endstop must appear within one axis length, and the whole thing within the time that takes
  const long maxSteps = (AXIS_LENGTH_MM * 1.1 + BACKOFF_MM) * stepsPerMM;
  const unsigned long maxMs = maxSteps * 1000.0 / HOME_SPEED + 30000;
  if (millis() - homeStart > maxMs) {
    fail("Homing took too long");
    return;
  }
  
  if (state == HOME_FAST) {
    if (endstopPressed()) {
      stepper.setCurrentPosition(0);
      stepper.moveTo(BACKOFF_MM * stepsPerMM);
      state = HOME_BACKOFF;
    } else if (stepper.currentPosition() < -maxSteps) {
      fail("Endstop not found. Check its wiring");
    } else {
      stepper.runSpeed();
    }
  } else if (state == HOME_BACKOFF) {
    if (stepper.run()) return;
    if (endstopPressed()) {
      fail("Endstop stays pressed. Check the switch and its wiring");
      return;
    }
    stepper.setSpeed(-HOME_SPEED / 4);
    state = HOME_SLOW;
  } else {  // HOME_SLOW
    if (endstopPressed()) {
      stepper.setCurrentPosition(0);
      positionKnown = true;
      state = IDLE;
      Serial.println("✅ Homed successfully");
    } else if (stepper.currentPosition() < -BACKOFF_MM * stepsPerMM) {
      fail("Endstop lost during the slow approach");
    } else {
      stepper.runSpeed();
    }
  }
}

// ============ NORMAL MOVES ============
// One step of a move. False when it is finished or was stopped
bool runMove() {
  // At 0 the endstop is expected. Further out it means the motor has lost steps.
  // After a new move the other way, the motor still brakes towards the endstop for a while: speed() shows that
  bool towardsEndstop = stepper.distanceToGo() < 0 || stepper.speed() < 0;
  if (towardsEndstop && stepper.currentPosition() > stepsPerMM && endstopPressed()) {
    fail("Hit the endstop during a move: the position was wrong. Home again");
    return false;
  }
  return stepper.run();
}

bool readyToMove() {
  if (!enabled) Serial.println("❌ Motor is off, send M17 first");
  else if (!positionKnown) Serial.println("❌ Position unknown, home with G28 or set it with G92 first");
  else return true;
  return false;
}

// Out to 50 mm and back, three times
void runDemo() {
  if (demoPausing) {
    if (millis() - demoPauseStart < 500) return;
    demoPausing = false;
    if (++demoStep == 6) {
      state = IDLE;
      Serial.println("✅ Demo complete");
      return;
    }
    if (!moveToMM(demoStep % 2 == 0 ? 50 : 0)) state = IDLE;
    return;
  }
  if (!runMove() && state == DEMO) {
    demoPausing = true;
    demoPauseStart = millis();
  }
}

// ============ G-CODE PARSER ============
// True when the line holds M18, M84 or M112 anywhere before a comment, whatever else is on it. Spaces and noise
// inside the command are skipped. A digit right after it makes it another command, such as M180
bool hasStop(const String& line) {
  for (const char* start = line.c_str(); *start && *start != ';'; start++) {
    for (const char* stop : {"M18", "M84", "M112"}) {
      const char* p = start;
      while (*stop && *p) {
        if (toupper(*p) == *stop) stop++;
        else if (*p > ' ' && *p < 127) break;
        p++;
      }
      if (!*stop && !isdigit(*p)) return true;
    }
  }
  return false;
}

// Perhaps it was meant as a stop, so a running motor stops
void notUnderstood(const char* reason) {
  if (state == IDLE) {
    Serial.printf("❓ %s, nothing changed\n", reason);
    return;
  }
  Serial.printf("❓ %s, stopping to be safe\n", reason);
  disableMotor();
}

struct Command {
  char letter = 0;
  int code = -1;
  float x = NAN, f = NAN;
};

// Reads "G1 X10 F30". False when anything in the line is not understood, so a typing error moves nothing
bool parseCommand(const char* p, Command& cmd) {
  while (*p) {
    if (*p == ' ') {
      p++;
      continue;
    }
    char letter = *p++;
    const char* digits = p;
    while (*p && strchr("+-.0123456789", *p)) p++;
    char* end;
    float value = strtof(digits, &end);
    if (end == digits || end != p) return false;
    
    if (cmd.letter == 0 && (letter == 'G' || letter == 'M') && value >= 0 && value == (int)value) {
      cmd.letter = letter;
      cmd.code = value;
    } else if (cmd.letter != 0 && letter == 'X' && isnan(cmd.x)) {
      cmd.x = value;
    } else if (cmd.letter != 0 && letter == 'F' && isnan(cmd.f) && value > 0) {
      cmd.f = value;
    } else {
      return false;
    }
  }
  return cmd.letter != 0;
}

void processGCode(const String& line) {
  Command cmd;
  if (!parseCommand(line.c_str(), cmd)) {
    notUnderstood("Not understood");
    return;
  }
  bool hasX = !isnan(cmd.x), hasF = !isnan(cmd.f);
  
  // These work at any time, also during homing and the demo
  if (cmd.letter == 'M') {
    switch (cmd.code) {
      case 17: // Enable motor
        if (!enabled) enableMotor();
        return;
      case 18: // Stop and disable motor
      case 84:
      case 112:
        disableMotor();
        return;
      case 114: // Get position
        Serial.printf("Position: %.2f mm (%ld steps)%s\n", stepper.currentPosition() / stepsPerMM,
                      stepper.currentPosition(), positionKnown ? "" : " - not homed");
        return;
      case 119: // Endstop status
        Serial.printf("Endstop: %s\n", endstopPressed() ? "TRIGGERED" : "open");
        return;
    }
  }
  
  if (state != IDLE && state != MOVING) {
    Serial.println("❌ Busy, send M18 to stop");
    return;
  }
  if (cmd.letter == 'G') {
    switch (cmd.code) {
      case 0:  // Move
      case 1:
        if (!readyToMove()) return;
        if (hasF) setSpeedRPM(cmd.f);
        if (hasX && moveToMM(relativeMode ? stepper.targetPosition() / stepsPerMM + cmd.x : cmd.x)) state = MOVING;
        return;
      case 28: // Home
        startHoming();
        return;
      case 90: // Absolute positioning
        relativeMode = false;
        Serial.println("Absolute mode");
        return;
      case 91: // Relative positioning
        relativeMode = true;
        Serial.println("Relative mode");
        return;
      case 92: // Set position
        if (!enabled || state != IDLE || !hasX || cmd.x < 0 || cmd.x > AXIS_LENGTH_MM) {
          Serial.printf("❌ G92 needs the motor on and still, and X from 0 to %.0f\n", AXIS_LENGTH_MM);
          return;
        }
        stepper.setCurrentPosition(lroundf(cmd.x * stepsPerMM));
        positionKnown = true;
        Serial.printf("Position set to %.2f mm\n", cmd.x);
        return;
    }
  }
  Serial.println("❓ Unknown command, nothing changed");
}

// ============ SERIAL ============
void runLine(String line) {
  int comment = line.indexOf(';');
  if (comment >= 0) line.remove(comment);
  line.trim();
  line.toUpperCase();
  if (line.length() == 0) return;
  
  if (line != "DEMO") {
    processGCode(line);
  } else if (state != IDLE) {
    Serial.println("❌ Busy, send M18 to stop");
  } else if (readyToMove() && moveToMM(50)) {
    Serial.println("🎬 Running demo sequence...");
    demoStep = 0;
    demoPausing = false;
    state = DEMO;
  }
}

// Collects a line until Enter, however slowly it is typed. Half a line is never used
void readSerial() {
  static String line;
  static bool tooLong = false, stop = false;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (stop || hasStop(line)) disableMotor();
      else if (tooLong) notUnderstood("Line too long");
      else runLine(line);
      line = "";
      tooLong = stop = false;
    } else if (c == '\b' || c == 127) {  // backspace
      if (line.length() > 0) line.remove(line.length() - 1);
    } else {
      if (line.length() >= 80) {  // keep only the end, but don't miss a stop command
        tooLong = true;
        if (hasStop(line)) stop = true;
        line = line.substring(70);
      }
      line += c;
    }
  }
}

// ============ SETUP ============
void setup() {
  // Driver off. The level is set first, or the driver would be on for a moment
  digitalWrite(ENABLE_PIN, HIGH);
  pinMode(ENABLE_PIN, OUTPUT);
  digitalWrite(ENABLE_PIN, HIGH);
  if (USE_ENDSTOP) pinMode(ENDSTOP_PIN, INPUT_PULLUP);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚙️ Stepper Motor Controller");
  Serial.println("===========================\n");
  Serial.printf("Steps per mm: %.2f\n", stepsPerMM);
  
  stepper.setMaxSpeed(MAX_SPEED);
  stepper.setAcceleration(MAX_ACCEL);
  
  Serial.println("\n📋 Commands:");
  Serial.println("   M18 (M84, M112)    - STOP at once and switch the motor off");
  Serial.println("   M17                - Switch the motor on");
  Serial.println("   G28                - Home axis");
  Serial.println("   G92 X<mm>          - Set position by hand instead of homing");
  Serial.println("   G0/G1 X<mm> F<rpm> - Move to position");
  Serial.println("   G90 / G91          - X is absolute / relative");
  Serial.println("   M114               - Get position");
  Serial.println("   M119               - Endstop status");
  Serial.println("   demo               - Run demo\n");
}

// ============ LOOP ============
void loop() {
  readSerial();
  
  if (state == MOVING) {
    if (!runMove() && state == MOVING) state = IDLE;
  } else if (state == DEMO) {
    runDemo();
  } else if (state != IDLE) {
    runHoming();
  }
}
