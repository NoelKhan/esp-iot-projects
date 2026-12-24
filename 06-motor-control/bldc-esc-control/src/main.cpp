#include <Arduino.h>
#include <ESP32Servo.h>

// Basic ESC control using Servo library (50Hz PWM, 1000-2000us)
Servo esc;
const int ESC_PIN = 18;
const int POT_PIN = 34; // Potentiometer for speed

const int THROTTLE_OFF = 1000;
const int POT_ZERO = 100;                  // Readings up to this (of 4095) count as zero
const unsigned long ZERO_TIME_MS = 1000;   // The knob must stay at zero this long before the motor may run

bool unlocked = false;

// The motor follows the knob only after the knob has been at zero. Otherwise it would start at once if the knob
// was left turned up.
void waitForZero(int reading) {
  static bool atZero = false;
  static unsigned long zeroSince = 0;
  
  if (reading > POT_ZERO) {
    atZero = false;
    return;
  }
  if (!atZero) {
    atZero = true;
    zeroSince = millis();
  }
  if (millis() - zeroSince >= ZERO_TIME_MS) {
    unlocked = true;
    Serial.println("Knob is at zero. It now controls the speed.");
  }
}

void setup() {
  Serial.begin(115200);
  
  // Attach to pin
  esc.attach(ESC_PIN, 1000, 2000);
  
  // Calibration sequence can be added here (Max -> Min)
  // For now we arm at min
  Serial.println("Arming ESC...");
  esc.writeMicroseconds(THROTTLE_OFF);
  delay(5000); // Wait for arm
  Serial.println("ESC armed. Turn the knob to zero to unlock the motor.");
}

void loop() {
  int val = analogRead(POT_PIN);
  if (!unlocked) waitForZero(val);
  
  int throttle = unlocked && val > POT_ZERO ? map(val, 0, 4095, 1000, 2000) : THROTTLE_OFF;
  esc.writeMicroseconds(throttle);
  
  // Don't flood serial
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 500) {
      Serial.print(unlocked ? "Throttle: " : "Locked, turn the knob to zero. Throttle: "); Serial.println(throttle);
      lastPrint = millis();
  }
}
