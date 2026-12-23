/**
 * Line Follower Robot
 * IR sensors, motor control, PID algorithm
 * Autonomous navigation
 */

#include <Arduino.h>

// IR sensors (digital, LOW = line detected)
#define IR_LEFT   32
#define IR_CENTER 33
#define IR_RIGHT  34

// L298N motor driver
#define ENA 25  // Left motor PWM
#define IN1 26  // Left forward
#define IN2 27  // Left reverse
#define ENB 14  // Right motor PWM
#define IN3 12  // Right forward
#define IN4 13  // Right reverse

// Push button from this pin to GND
#define START_BUTTON 15

#define LINE_LOST_MS 500      // Stop after this long without a line
#define DEBOUNCE_MS 50        // The button has to be steady for this long
#define RESTART_WAIT_MS 1000  // After a stop the button does nothing for this long
#define INTEGRAL_LIMIT 200    // With Ki 0.1 the integral changes the speeds by 20 at most

// PID constants
float Kp = 40;   // Proportional
float Ki = 0.1;  // Integral
float Kd = 20;   // Derivative

int baseSpeed = 150;  // Base motor speed (0-255)
float error = 0, lastError = 0;
float integral = 0, derivative = 0;

bool driving = false;          // Only startDriving() makes this true
unsigned long lineSeenAt = 0;
unsigned long stoppedAt = 0;

bool buttonDown = true;        // After debouncing. A button held at power-on has to be let go first
bool buttonReading = true;     // The last reading
unsigned long buttonChanged = 0;

void setMotors(int leftSpeed, int rightSpeed) {
  // Left motor
  if (leftSpeed >= 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    ledcWrite(0, leftSpeed);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    ledcWrite(0, -leftSpeed);
  }
  
  // Right motor
  if (rightSpeed >= 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    ledcWrite(1, rightSpeed);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    ledcWrite(1, -rightSpeed);
  }
}

// Both motors turn freely
void stopMotors() {
  ledcWrite(0, 0);
  ledcWrite(1, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void readSensors(bool &left, bool &center, bool &right) {
  left = digitalRead(IR_LEFT) == LOW;
  center = digitalRead(IR_CENTER) == LOW;
  right = digitalRead(IR_RIGHT) == LOW;
}

// A line is under one sensor, or under the centre and one side. All three together is a crossing, or no floor at
// all: with a black line, a lifted robot and the edge of a table look the same as the line
bool isLine(bool left, bool center, bool right) {
  return (left || center || right) && !(left && right);
}

void startDriving() {
  if (driving) return;  // Already on its way
  
  bool left, center, right;
  readSensors(left, center, right);
  if (!isLine(left, center, right)) {
    Serial.printf("❌ No line under the sensors (L:%d C:%d R:%d), not starting\n", left, center, right);
    return;
  }
  error = lastError = 0;
  integral = derivative = 0;
  lineSeenAt = millis();
  driving = true;
  Serial.println("▶️ Driving");
}

void stopDriving(const char* reason) {
  stopMotors();
  stoppedAt = millis();
  driving = false;
  Serial.printf("🛑 Stopped: %s\n", reason);
}

void followLine() {
  bool left, center, right;
  readSensors(left, center, right);
  
  bool lineSeen = isLine(left, center, right);
  if (lineSeen) {
    lineSeenAt = millis();
  } else if (millis() - lineSeenAt >= LINE_LOST_MS) {
    stopDriving("no line");
    return;
  }
  
  // Calculate error
  if (left && center && right) {
    error = 0;  // Crossing, straight on
  } else if (left && center) {
    error = -0.5;  // Slight left
  } else if (right && center) {
    error = 0.5;  // Slight right
  } else if (center) {
    error = 0;  // On line
  } else if (left && !right) {
    error = -1;  // Line on left, turn left
  } else if (right && !left) {
    error = 1;  // Line on right, turn right
  } else {
    // Lost line - use last error direction
    error = lastError;
  }
  
  // PID calculation
  if (lineSeen && error == 0) {
    integral = 0;
  } else if (lineSeen) {
    integral = constrain(integral + error, -INTEGRAL_LIMIT, INTEGRAL_LIMIT);
  }  // Without a line it stays as it is
  derivative = error - lastError;
  float correction = (Kp * error) + (Ki * integral) + (Kd * derivative);
  
  // Apply correction to motors, within the possible speeds
  int leftSpeed = constrain(baseSpeed + correction, -255, 255);
  int rightSpeed = constrain(baseSpeed - correction, -255, 255);
  
  setMotors(leftSpeed, rightSpeed);
  
  lastError = error;
  
  // Debug, not in every round, so the serial monitor stays readable
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 200) {
    lastPrint = millis();
    Serial.printf("L:%d C:%d R:%d | Error:%.2f | Motors: L=%d R=%d\n",
      left, center, right, error, leftSpeed, rightSpeed);
  }
}

// A press starts the robot, or stops it while it drives
void readButton() {
  bool down = digitalRead(START_BUTTON) == LOW;
  if (down != buttonReading) {
    buttonReading = down;
    buttonChanged = millis();
  }
  if (driving && down && !buttonDown) {
    // The first touch stops. Only a start has to wait for a steady button
    buttonDown = true;
    stopDriving("button");
    return;
  }
  if (down == buttonDown || millis() - buttonChanged < DEBOUNCE_MS) return;
  
  buttonDown = down;
  if (!down) return;
  if (millis() - stoppedAt < RESTART_WAIT_MS) {
    // Most likely meant as a stop too
    Serial.println("⏳ Only just stopped, press again to start");
  } else {
    startDriving();
  }
}

void runLine(String line) {
  line.trim();
  line.toLowerCase();
  if (line.length() == 0) return;
  
  if (line.indexOf("stop") >= 0) stopDriving("serial");  // Also with stray characters around it
  else if (line == "start") startDriving();
  else Serial.println("❓ Not understood. Commands: start, stop");
}

// Collects a line until Enter, however slowly it is typed
void readSerial() {
  static String line;
  // Only what is there now, so that endless input cannot keep loop() from watching the line
  for (int waiting = Serial.available(); waiting > 0; waiting--) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      runLine(line);
      line = "";
    } else if (c >= ' ' && c <= '~') {
      if (line.length() >= 80) line = line.substring(1);  // Keep the end, it may be a stop
      line += c;
    }
  }
}

void setup() {
  // Motors first, so they are off before anything else happens.
  // Set the level first, or the pins could be high for a moment
  for (int pin : {ENA, ENB, IN1, IN2, IN3, IN4}) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  
  // PWM setup
  ledcSetup(0, 5000, 8);  // Channel 0 for left motor
  ledcSetup(1, 5000, 8);  // Channel 1 for right motor
  ledcAttachPin(ENA, 0);
  ledcAttachPin(ENB, 1);
  stopMotors();
  driving = false;
  
  Serial.begin(115200);
  Serial.println("\n🤖 Line Follower Robot\n");
  
  // Sensors. With the pull-up a loose wire reads as "no line". GPIO 34 has none inside the chip, see README.md
  pinMode(IR_LEFT, INPUT_PULLUP);
  pinMode(IR_CENTER, INPUT_PULLUP);
  pinMode(IR_RIGHT, INPUT);
  
  pinMode(START_BUTTON, INPUT_PULLUP);
  buttonDown = buttonReading = true;
  buttonChanged = millis();
  
  Serial.println("✅ Robot initialized, motors off");
  Serial.println("Place it on the track, then press the button or type start. Again the button, or stop, stops it\n");
}

void loop() {
  readSerial();
  readButton();
  if (driving) followLine();
  delay(10);
}

/*
 * HARDWARE:
 * - IR sensors: TCRT5000 (3-5 units)
 * - Motor driver: L298N
 * - Motors: DC geared motors
 * - Chassis: 2WD/4WD robot car
 * - Push button from START_BUTTON to GND
 * - Battery: 7.4V LiPo or 9V
 * 
 * SENSOR PLACEMENT:
 * - 3 sensors: Left, Center, Right
 * - 5 sensors: Better accuracy
 * - Analog sensors: More precision
 * 
 * TRACK:
 * - Black line on white surface
 * - Or white line on black surface
 * - Line width: 2-3cm
 * - Smooth curves recommended
 * 
 * PID TUNING:
 * 1. Set Ki and Kd to 0
 * 2. Increase Kp until oscillation
 * 3. Reduce Kp to 60% of that value
 * 4. Add Kd to dampen oscillation
 * 5. Add small Ki to eliminate steady error
 * 
 * IMPROVEMENTS:
 * - Add speed sensor (encoder)
 * - Intersection detection
 * - Color sensor for commands
 * - Ultrasonic for obstacles
 * - Bluetooth control
 * 
 * APPLICATIONS:
 * - Warehouse automation
 * - Educational robotics
 * - Competitions (line following races)
 * - Guided tours
 */
