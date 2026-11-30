#include <Arduino.h>

// 74HC595 Shift Register
// Expands 3 pins to 8 bits
// Pin 14 (DS) -> GPIO 23 (Data)
// Pin 12 (ST_CP) -> GPIO 5 (Latch)
// Pin 11 (SH_CP) -> GPIO 18 (Clock)

#define DATA_PIN  23
#define LATCH_PIN 5
#define CLOCK_PIN 18

void setup() {
  pinMode(DATA_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
}

void loop() {
  // Count from 0 to 255
  for (int i = 0; i < 256; i++) {
    digitalWrite(LATCH_PIN, LOW);
    shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, i);
    digitalWrite(LATCH_PIN, HIGH);
    delay(100);
  }
}
