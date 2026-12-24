#include <Arduino.h>
#include <ESP32Servo.h>

// BLDC Motor control via ESC (Electronic Speed Controller)
// Treated like a Servo. The motor runs only after "start" + Enter in the Serial Monitor.

#define ESC_PIN 13

const int THROTTLE_OFF = 1000;           // 1000us - 2000us pulse
const int RAMP_FROM = 1100;
const int RAMP_TO = 1500;
const int RAMP_STEP = 10;
const unsigned long STEP_MS = 50;
const unsigned long HOLD_MS = 1000;      // At the top, before it stops

Servo esc;
bool running = false;
unsigned long startedAt = 0;

void stopMotor(const char* why) {
  esc.writeMicroseconds(THROTTLE_OFF);
  running = false;
  Serial.println(why);
}

void setup() {
  Serial.begin(115200);
  esc.attach(ESC_PIN, 1000, 2000);
  
  // Arming sequence (Typical)
  esc.writeMicroseconds(THROTTLE_OFF);
  delay(2000);
  Serial.println("Armed. Type start + Enter for one ramp. Send any character to stop.");
}

// While the motor runs, any character stops it. Otherwise the line "start" starts one ramp.
void readSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (running) {
      if (c == '\n') continue;  // The rest of the line that started it
      stopMotor("Stopped");
      line = "x";  // So the rest of this line cannot start it again
      continue;
    }
    if (c != '\n') {
      if (line.length() < 20) line += c;
      continue;
    }
    if (line == "start") {
      running = true;
      startedAt = millis();
      Serial.println("Running");
    }
    line = "";
  }
}

void loop() {
  readSerial();
  if (!running) return;
  
  // Ramp up, hold, stop
  const unsigned long rampTime = (RAMP_TO - RAMP_FROM) / RAMP_STEP * STEP_MS;
  unsigned long elapsed = millis() - startedAt;
  if (elapsed >= rampTime + HOLD_MS) {
    stopMotor("Done");
    return;
  }
  int steps = min(elapsed, rampTime) / STEP_MS;
  esc.writeMicroseconds(RAMP_FROM + steps * RAMP_STEP);
}
