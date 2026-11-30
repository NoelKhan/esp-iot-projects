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

// PID constants
float Kp = 40;   // Proportional
float Ki = 0.1;  // Integral
float Kd = 20;   // Derivative

int baseSpeed = 150;  // Base motor speed (0-255)
int error = 0, lastError = 0;
float integral = 0, derivative = 0;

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

void readSensors(bool &left, bool &center, bool &right) {
  left = digitalRead(IR_LEFT) == LOW;
  center = digitalRead(IR_CENTER) == LOW;
  right = digitalRead(IR_RIGHT) == LOW;
}

void followLine() {
  bool left, center, right;
  readSensors(left, center, right);
  
  // Calculate error
  if (center) {
    error = 0;  // On line
  } else if (left) {
    error = -1;  // Line on left, turn left
  } else if (right) {
    error = 1;  // Line on right, turn right
  } else if (left && center) {
    error = -0.5;  // Slight left
  } else if (right && center) {
    error = 0.5;  // Slight right
  } else {
    // Lost line - use last error direction
    error = lastError;
  }
  
  // PID calculation
  integral += error;
  derivative = error - lastError;
  float correction = (Kp * error) + (Ki * integral) + (Kd * derivative);
  
  // Apply correction to motors
  int leftSpeed = baseSpeed + correction;
  int rightSpeed = baseSpeed - correction;
  
  // Constrain speeds
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);
  
  setMotors(leftSpeed, rightSpeed);
  
  lastError = error;
  
  // Debug
  Serial.printf("L:%d C:%d R:%d | Error:%.2f | Motors: L=%d R=%d\n",
    left, center, right, error, leftSpeed, rightSpeed);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n🤖 Line Follower Robot\n");
  
  // Sensors
  pinMode(IR_LEFT, INPUT);
  pinMode(IR_CENTER, INPUT);
  pinMode(IR_RIGHT, INPUT);
  
  // Motors
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  // PWM setup
  ledcSetup(0, 5000, 8);  // Channel 0 for left motor
  ledcSetup(1, 5000, 8);  // Channel 1 for right motor
  ledcAttachPin(ENA, 0);
  ledcAttachPin(ENB, 1);
  
  Serial.println("✅ Robot initialized");
  Serial.println("Place on track and robot will follow line!\n");
  
  delay(2000);  // 2 sec before starting
}

void loop() {
  followLine();
  delay(10);
}

/*
 * HARDWARE:
 * - IR sensors: TCRT5000 (3-5 units)
 * - Motor driver: L298N
 * - Motors: DC geared motors
 * - Chassis: 2WD/4WD robot car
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
