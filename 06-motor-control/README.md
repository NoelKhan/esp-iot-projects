# 🔧 ESP32 Motor Control Projects

**Control DC motors, servo motors, and stepper motors with ESP32**

Build robots, CNC machines, camera sliders, and automated systems!

---

## 📋 Project Overview

### What You'll Learn

- **DC motors** - Speed control with PWM and H-bridge
- **Servo motors** - Precise angle control (0-180°)
- **Stepper motors** - Accurate positioning (3D printers, CNC)
- **Motor drivers** - L298N, TB6612, DRV8825, A4988
- **Control methods** - Buttons, potentiometer, WiFi, Bluetooth
- **PID control** - Smooth, responsive motor control

### Projects

1. **DC motor speed control** - PWM + H-bridge
2. **Servo motor control** - Pan-tilt camera mount
3. **Stepper motor control** - Rotating platform
4. **Robot car** - 4WD with obstacle avoidance
5. **Camera slider** - Motorized timelapse slider
6. **Drawing machine** - 2-axis plotter

---

## 🛠️ Hardware Components

### Motors

| Motor Type | Voltage | Torque | Speed | Use Case | Price |
|------------|---------|--------|-------|----------|-------|
| **DC Motor** (TT) | 3-6V | Low | 200 RPM | Wheels, fans | $2 |
| **Servo Motor** (SG90) | 5V | 1.8 kg·cm | 60°/0.1s | Joints, gimbal | $2 |
| **Stepper Motor** (28BYJ-48) | 5V | 34 N·cm | 15 RPM | Positioning | $3 |
| **Stepper Motor** (NEMA 17) | 12V | 40 N·cm | 300 RPM | CNC, 3D printer | $12 |

---

### Motor Drivers

| Driver | Motors | Current | Voltage | Logic | Price |
|--------|--------|---------|---------|-------|-------|
| **L298N** | 2x DC or 1x Stepper | 2A | 5-35V | 5V TTL | $3 |
| **TB6612FNG** | 2x DC | 1.2A | 4.5-13.5V | 3.3V/5V | $2 |
| **DRV8825** | 1x Stepper | 2.2A | 8-45V | 3.3V/5V | $2 |
| **A4988** | 1x Stepper | 2A | 8-35V | 3.3V/5V | $2 |
| **ULN2003** | 1x Stepper (28BYJ-48) | 500mA | 5V | 5V TTL | $1 |

---

### Power Supply

**⚠️ CRITICAL: Motors need separate power supply!**

- **ESP32**: 3.3V logic (cannot drive motors directly)
- **Motors**: 5-12V, high current (1-2A)
- **Solution**: Use motor driver with separate power

**Recommended**:
- 2S LiPo battery (7.4V, 2200mAh) - $15
- OR 6x AA batteries (9V) - $10
- OR 12V wall adapter - $8

---

## 🎯 Project 1: DC Motor Speed Control

### Hardware Setup

**Components**:
- ESP32
- L298N motor driver
- DC motor (TT motor)
- Power supply (9V battery)
- Potentiometer (10kΩ)

**Wiring**:

```
L298N Motor Driver:
- VCC → 9V battery +
- GND → Battery - AND ESP32 GND (common ground!)
- ENA → ESP32 GPIO 25 (PWM for speed control)
- IN1 → ESP32 GPIO 26 (direction)
- IN2 → ESP32 GPIO 27 (direction)
- OUT1 → Motor wire 1
- OUT2 → Motor wire 2

Potentiometer:
- VCC → ESP32 3.3V
- GND → ESP32 GND
- Signal → ESP32 GPIO 34 (ADC)
```

---

### Code

**File**: `dc_motor_control.ino`

```cpp
// Motor driver pins
#define ENA 25  // PWM pin for speed control
#define IN1 26  // Direction pin 1
#define IN2 27  // Direction pin 2

// Potentiometer pin
#define POT_PIN 34  // ADC pin

// PWM settings
const int freq = 5000;      // 5 kHz
const int pwmChannel = 0;
const int resolution = 8;   // 8-bit (0-255)

void setup() {
  Serial.begin(115200);
  
  // Configure motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  
  // Setup PWM
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(ENA, pwmChannel);
  
  Serial.println("DC Motor Control Ready!");
}

void loop() {
  // Read potentiometer (0-4095)
  int potValue = analogRead(POT_PIN);
  
  // Map to PWM range (0-255)
  int speed = map(potValue, 0, 4095, 0, 255);
  
  // Set motor direction (forward)
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  
  // Set motor speed
  ledcWrite(pwmChannel, speed);
  
  // Print to serial
  Serial.print("Pot: ");
  Serial.print(potValue);
  Serial.print(" | Speed: ");
  Serial.println(speed);
  
  delay(100);
}

// Helper functions

void motorForward(int speed) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  ledcWrite(pwmChannel, speed);
}

void motorBackward(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  ledcWrite(pwmChannel, speed);
}

void motorStop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  ledcWrite(pwmChannel, 0);
}

void motorBrake() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
  ledcWrite(pwmChannel, 0);
}
```

**Test**:
- Turn potentiometer → Motor speed changes
- 0% → Motor stopped
- 100% → Motor full speed

---

## 🎯 Project 2: Servo Motor Control

### Hardware Setup

**Components**:
- ESP32
- SG90 servo motor (or similar)
- Power supply (5V, 1A minimum)

**Wiring**:

```
Servo Motor:
- Orange/Yellow → ESP32 GPIO 18 (PWM signal)
- Red → 5V (external power, NOT ESP32!)
- Brown/Black → GND (common with ESP32)
```

⚠️ **WARNING**: Servos draw 500mA-1A under load. DO NOT power from ESP32 3.3V/5V pins! Use external 5V supply.

---

### Code

**File**: `servo_control.ino`

```cpp
#include <ESP32Servo.h>

Servo myServo;

#define SERVO_PIN 18

void setup() {
  Serial.begin(115200);
  
  // Attach servo to pin
  myServo.attach(SERVO_PIN);
  
  Serial.println("Servo Control Ready!");
}

void loop() {
  // Sweep from 0° to 180°
  for (int angle = 0; angle <= 180; angle += 5) {
    myServo.write(angle);
    Serial.print("Angle: ");
    Serial.println(angle);
    delay(50);
  }
  
  delay(1000);
  
  // Sweep from 180° to 0°
  for (int angle = 180; angle >= 0; angle -= 5) {
    myServo.write(angle);
    Serial.print("Angle: ");
    Serial.println(angle);
    delay(50);
  }
  
  delay(1000);
}
```

**Install Library**:

```
Arduino IDE → Tools → Manage Libraries → Search "ESP32Servo" → Install
```

---

### Pan-Tilt Camera Mount

**Hardware**:
- 2x SG90 servos
- Pan-tilt bracket ($5 on Amazon)
- ESP32-CAM or smartphone holder

**Wiring**:

```
Servo 1 (Pan - horizontal):
- Signal → GPIO 18
- VCC → 5V
- GND → GND

Servo 2 (Tilt - vertical):
- Signal → GPIO 19
- VCC → 5V
- GND → GND
```

**Code**:

```cpp
#include <ESP32Servo.h>

Servo panServo;   // Horizontal
Servo tiltServo;  // Vertical

#define PAN_PIN 18
#define TILT_PIN 19

int panAngle = 90;   // Center
int tiltAngle = 90;  // Center

void setup() {
  Serial.begin(115200);
  
  panServo.attach(PAN_PIN);
  tiltServo.attach(TILT_PIN);
  
  // Center servos
  panServo.write(panAngle);
  tiltServo.write(tiltAngle);
  
  Serial.println("Pan-Tilt Mount Ready!");
}

void loop() {
  // Example: Sweep pattern
  
  // Pan left to right
  for (int angle = 0; angle <= 180; angle += 10) {
    panServo.write(angle);
    delay(100);
  }
  
  // Tilt up
  tiltServo.write(45);
  delay(500);
  
  // Pan right to left
  for (int angle = 180; angle >= 0; angle -= 10) {
    panServo.write(angle);
    delay(100);
  }
  
  // Tilt down
  tiltServo.write(135);
  delay(500);
}
```

**Control via WiFi** (bonus):

```cpp
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);

void handleRoot() {
  String html = "<html><body>";
  html += "<h1>Pan-Tilt Control</h1>";
  html += "<button onclick='fetch(\"/pan/0\")'>Pan Left</button>";
  html += "<button onclick='fetch(\"/pan/90\")'>Pan Center</button>";
  html += "<button onclick='fetch(\"/pan/180\")'>Pan Right</button><br>";
  html += "<button onclick='fetch(\"/tilt/0\")'>Tilt Up</button>";
  html += "<button onclick='fetch(\"/tilt/90\")'>Tilt Center</button>";
  html += "<button onclick='fetch(\"/tilt/180\")'>Tilt Down</button>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handlePan() {
  int angle = server.arg("angle").toInt();
  panServo.write(angle);
  server.send(200, "text/plain", "OK");
}

void handleTilt() {
  int angle = server.arg("angle").toInt();
  tiltServo.write(angle);
  server.send(200, "text/plain", "OK");
}

void setup() {
  // ... servo setup ...
  
  WiFi.begin("YOUR_SSID", "YOUR_PASSWORD");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  server.on("/", handleRoot);
  server.on("/pan/{}", handlePan);
  server.on("/tilt/{}", handleTilt);
  server.begin();
  
  Serial.print("Server: http://");
  Serial.println(WiFi.localIP());
}

void loop() {
  server.handleClient();
}
```

---

## 🎯 Project 3: Stepper Motor Control

### Hardware Setup (28BYJ-48 + ULN2003)

**Components**:
- ESP32
- 28BYJ-48 stepper motor (5V)
- ULN2003 driver board
- 5V power supply (1A)

**Wiring**:

```
ULN2003 Driver:
- VCC → 5V power supply
- GND → Power supply GND AND ESP32 GND
- IN1 → ESP32 GPIO 19
- IN2 → ESP32 GPIO 18
- IN3 → ESP32 GPIO 5
- IN4 → ESP32 GPIO 17

Motor connector → ULN2003 motor port (5-pin connector)
```

---

### Code

**File**: `stepper_control.ino`

```cpp
#include <Stepper.h>

// Steps per revolution (28BYJ-48 with gearbox)
const int stepsPerRevolution = 2048;  // 64 steps * 32 gear ratio

// Initialize stepper library
Stepper myStepper(stepsPerRevolution, 19, 18, 5, 17);

void setup() {
  Serial.begin(115200);
  
  // Set speed (RPM)
  myStepper.setSpeed(10);  // 10 RPM
  
  Serial.println("Stepper Motor Ready!");
}

void loop() {
  Serial.println("Rotating clockwise...");
  myStepper.step(stepsPerRevolution);  // One full rotation
  delay(1000);
  
  Serial.println("Rotating counter-clockwise...");
  myStepper.step(-stepsPerRevolution);  // Reverse rotation
  delay(1000);
}
```

---

### Advanced: Accurate Positioning

```cpp
#include <AccelStepper.h>

// Initialize with pins in order: IN1, IN3, IN2, IN4
AccelStepper stepper(AccelStepper::HALF4WIRE, 19, 5, 18, 17);

void setup() {
  Serial.begin(115200);
  
  // Set max speed and acceleration
  stepper.setMaxSpeed(1000);      // Steps per second
  stepper.setAcceleration(500);   // Steps per second^2
  
  Serial.println("AccelStepper Ready!");
}

void loop() {
  // Move to position (in steps)
  stepper.moveTo(2048);   // 360 degrees
  
  // Run until target reached
  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }
  
  delay(1000);
  
  // Move back to 0
  stepper.moveTo(0);
  
  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }
  
  delay(1000);
}
```

**Install Library**:

```
Arduino IDE → Tools → Manage Libraries → Search "AccelStepper" → Install
```

---

## 🎯 Project 4: Robot Car (4WD)

### Hardware Setup

**Components**:
- ESP32
- L298N motor driver (2x for 4 motors)
- 4x TT DC motors with wheels
- 2S LiPo battery (7.4V, 2200mAh)
- HC-SR04 ultrasonic sensor (obstacle avoidance)
- Robot chassis kit ($20 on Amazon)

**Wiring**:

```
Motor Driver 1 (Left motors):
- ENA → GPIO 25
- IN1 → GPIO 26
- IN2 → GPIO 27
- OUT1/OUT2 → Left front motor
- ENB → GPIO 32
- IN3 → GPIO 33
- IN4 → GPIO 14
- OUT3/OUT4 → Left rear motor

Motor Driver 2 (Right motors):
- ENA → GPIO 12
- IN1 → GPIO 13
- IN2 → GPIO 15
- OUT1/OUT2 → Right front motor
- ENB → GPIO 4
- IN3 → GPIO 16
- IN4 → GPIO 17
- OUT3/OUT4 → Right rear motor

Ultrasonic Sensor:
- VCC → 5V
- GND → GND
- Trig → GPIO 23
- Echo → GPIO 22
```

---

### Code

**File**: `robot_car.ino`

```cpp
// Left motors
#define ENA_L 25
#define IN1_L 26
#define IN2_L 27
#define ENB_L 32
#define IN3_L 33
#define IN4_L 14

// Right motors
#define ENA_R 12
#define IN1_R 13
#define IN2_R 15
#define ENB_R 4
#define IN3_R 16
#define IN4_R 17

// Ultrasonic sensor
#define TRIG_PIN 23
#define ECHO_PIN 22

// PWM channels
const int pwmFreq = 5000;
const int pwmResolution = 8;

void setup() {
  Serial.begin(115200);
  
  // Configure motor pins
  pinMode(IN1_L, OUTPUT);
  pinMode(IN2_L, OUTPUT);
  pinMode(IN3_L, OUTPUT);
  pinMode(IN4_L, OUTPUT);
  pinMode(IN1_R, OUTPUT);
  pinMode(IN2_R, OUTPUT);
  pinMode(IN3_R, OUTPUT);
  pinMode(IN4_R, OUTPUT);
  
  // Setup PWM for speed control
  ledcSetup(0, pwmFreq, pwmResolution);
  ledcAttachPin(ENA_L, 0);
  ledcSetup(1, pwmFreq, pwmResolution);
  ledcAttachPin(ENB_L, 1);
  ledcSetup(2, pwmFreq, pwmResolution);
  ledcAttachPin(ENA_R, 2);
  ledcSetup(3, pwmFreq, pwmResolution);
  ledcAttachPin(ENB_R, 3);
  
  // Ultrasonic sensor
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  Serial.println("Robot Car Ready!");
}

void loop() {
  // Read distance from ultrasonic sensor
  long distance = getDistance();
  
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
  
  if (distance > 30) {
    // Clear path, move forward
    moveForward(200);  // Speed 0-255
  } else if (distance > 15) {
    // Obstacle close, slow down
    moveForward(100);
  } else {
    // Obstacle too close, stop and turn
    stopMotors();
    delay(500);
    turnRight(150);
    delay(1000);
  }
  
  delay(100);
}

// Motor control functions

void moveForward(int speed) {
  // Left motors forward
  digitalWrite(IN1_L, HIGH);
  digitalWrite(IN2_L, LOW);
  digitalWrite(IN3_L, HIGH);
  digitalWrite(IN4_L, LOW);
  ledcWrite(0, speed);
  ledcWrite(1, speed);
  
  // Right motors forward
  digitalWrite(IN1_R, HIGH);
  digitalWrite(IN2_R, LOW);
  digitalWrite(IN3_R, HIGH);
  digitalWrite(IN4_R, LOW);
  ledcWrite(2, speed);
  ledcWrite(3, speed);
}

void moveBackward(int speed) {
  // Left motors backward
  digitalWrite(IN1_L, LOW);
  digitalWrite(IN2_L, HIGH);
  digitalWrite(IN3_L, LOW);
  digitalWrite(IN4_L, HIGH);
  ledcWrite(0, speed);
  ledcWrite(1, speed);
  
  // Right motors backward
  digitalWrite(IN1_R, LOW);
  digitalWrite(IN2_R, HIGH);
  digitalWrite(IN3_R, LOW);
  digitalWrite(IN4_R, HIGH);
  ledcWrite(2, speed);
  ledcWrite(3, speed);
}

void turnLeft(int speed) {
  // Left motors backward
  digitalWrite(IN1_L, LOW);
  digitalWrite(IN2_L, HIGH);
  digitalWrite(IN3_L, LOW);
  digitalWrite(IN4_L, HIGH);
  ledcWrite(0, speed);
  ledcWrite(1, speed);
  
  // Right motors forward
  digitalWrite(IN1_R, HIGH);
  digitalWrite(IN2_R, LOW);
  digitalWrite(IN3_R, HIGH);
  digitalWrite(IN4_R, LOW);
  ledcWrite(2, speed);
  ledcWrite(3, speed);
}

void turnRight(int speed) {
  // Left motors forward
  digitalWrite(IN1_L, HIGH);
  digitalWrite(IN2_L, LOW);
  digitalWrite(IN3_L, HIGH);
  digitalWrite(IN4_L, LOW);
  ledcWrite(0, speed);
  ledcWrite(1, speed);
  
  // Right motors backward
  digitalWrite(IN1_R, LOW);
  digitalWrite(IN2_R, HIGH);
  digitalWrite(IN3_R, LOW);
  digitalWrite(IN4_R, HIGH);
  ledcWrite(2, speed);
  ledcWrite(3, speed);
}

void stopMotors() {
  digitalWrite(IN1_L, LOW);
  digitalWrite(IN2_L, LOW);
  digitalWrite(IN3_L, LOW);
  digitalWrite(IN4_L, LOW);
  digitalWrite(IN1_R, LOW);
  digitalWrite(IN2_R, LOW);
  digitalWrite(IN3_R, LOW);
  digitalWrite(IN4_R, LOW);
  ledcWrite(0, 0);
  ledcWrite(1, 0);
  ledcWrite(2, 0);
  ledcWrite(3, 0);
}

long getDistance() {
  // Trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  // Read echo pulse
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);  // Timeout 30ms
  
  // Calculate distance (cm)
  long distance = duration * 0.034 / 2;
  
  return distance;
}
```

---

## 💡 Advanced Topics

### 1. PID Control

**Problem**: Simple on/off control causes oscillation and overshoot.

**Solution**: PID (Proportional-Integral-Derivative) controller for smooth, accurate control.

```cpp
#include <PID_v1.h>

// PID variables
double setpoint, input, output;
double Kp = 2.0, Ki = 5.0, Kd = 1.0;

PID myPID(&input, &output, &setpoint, Kp, Ki, Kd, DIRECT);

void setup() {
  setpoint = 100;  // Target position
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(-255, 255);  // Motor speed range
}

void loop() {
  input = getCurrentPosition();  // Read encoder or sensor
  myPID.Compute();
  
  if (output > 0) {
    motorForward(abs(output));
  } else {
    motorBackward(abs(output));
  }
}
```

---

### 2. Encoder Feedback

**Add rotary encoder for closed-loop control**:

```cpp
#define ENCODER_A 34
#define ENCODER_B 35

volatile long encoderCount = 0;

void IRAM_ATTR encoderISR() {
  if (digitalRead(ENCODER_A) == digitalRead(ENCODER_B)) {
    encoderCount++;
  } else {
    encoderCount--;
  }
}

void setup() {
  pinMode(ENCODER_A, INPUT_PULLUP);
  pinMode(ENCODER_B, INPUT_PULLUP);
  attachInterrupt(ENCODER_A, encoderISR, CHANGE);
}
```

---

## 🎯 Project Ideas

1. **Line follower robot** - IR sensors, follow black line
2. **Robotic arm** - 4-6 servos, pick and place
3. **Camera slider** - Motorized timelapse slider
4. **Drawing machine** - 2-axis plotter with pen
5. **Automated curtains** - Stepper motor + timing
6. **Pan-tilt security camera** - ESP32-CAM + servos
7. **RC car** - WiFi/Bluetooth control from phone
8. **Maze solver** - Autonomous navigation
9. **Bipedal walker** - 8-12 servos, walking robot
10. **CNC mini mill** - 3-axis stepper control

---

**🔧 Control motors. Build robots. Automate everything!** 🤖
