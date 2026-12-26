#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// I2C Address usually 0x40
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

// Pulse length in microseconds at the two ends. 1000 to 2000 is safe for common servos. Many can go further, up to about
// 600 to 2400, but a servo pushed past its end stop hums, gets hot and breaks. Widen the range in small steps
#define SERVO_MIN_US 1000
#define SERVO_MAX_US 2000
#define SERVO_FREQ 50 // Analog servos run at ~50 Hz updates

void setup() {
  Serial.begin(115200);
  Serial.println("16 channel Servo test!");

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);  // Analog servos run at ~50 Hz updates
  
  delay(10);
}

void loop() {
  // Drive each servo one at a time, so they do not all draw their starting current at once
  for (uint8_t servo = 0; servo < 16; servo++) {
    pwm.writeMicroseconds(servo, SERVO_MIN_US);
    delay(500);
    pwm.writeMicroseconds(servo, SERVO_MAX_US);
    delay(500);
  }
}
