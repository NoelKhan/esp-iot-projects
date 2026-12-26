#include <Arduino.h>
#include <ESP32Encoder.h>

// Use ESP32Encoder library for hardware PCNT support
ESP32Encoder encoder;

// Motor Driver Pins (L298N)
const int IN1 = 18;
const int IN2 = 19;
const int ENABLE = 21;

const long TARGET = 5000;                 // Encoder counts, then the motor stops
const unsigned long STALL_TIME = 500;     // ms without movement: the motor is stuck or the encoder is not connected
const unsigned long MAX_RUN_TIME = 30000; // ms, the motor never runs longer than this

bool running = false;
long lastCount = 0;             // Count at the last real movement
unsigned long lastMovement = 0;
unsigned long startTime = 0;

void stopMotor(const char* why) {
  analogWrite(ENABLE, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  running = false;
  Serial.print("Motor stopped: ");
  Serial.println(why);
}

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
  
  running = true;
  lastCount = 0;
  startTime = lastMovement = millis();
}

void loop() {
  long count = encoder.getCount();
  Serial.print("Encoder: ");
  Serial.println(count);
  
  if (running) {
    // A few counts back and forth are only vibration
    if (abs(count - lastCount) >= 5) {
      lastCount = count;
      lastMovement = millis();
    }
    
    if (abs(count) > TARGET) stopMotor("target reached");
    else if (millis() - lastMovement > STALL_TIME) stopMotor("no movement. Is the encoder connected, or the motor stuck?");
    else if (millis() - startTime > MAX_RUN_TIME) stopMotor("time limit");
  }
  delay(100);
}
