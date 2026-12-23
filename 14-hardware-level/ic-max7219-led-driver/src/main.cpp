#include <Arduino.h>
#include "LedControl.h"

// MAX7219 driving 8-digit 7-segment display
// GPIO 6-11 are wired to the flash chip on most ESP32 modules, so don't use them here
#define DIN_PIN 23
#define CLK_PIN 18
#define LOAD_PIN 5

LedControl lc=LedControl(DIN_PIN, CLK_PIN, LOAD_PIN, 1);

void displayNumber(int num);

void setup() {
  lc.shutdown(0,false);
  lc.setIntensity(0,8);
  lc.clearDisplay(0);
}

void loop() {
  // Counter
  for(int i=0; i<10000; i++) {
      displayNumber(i);
      delay(50);
  }
}

void displayNumber(int num) {
    // Digit 0 is the rightmost one; unused digits stay blank
    for (int digit = 0; digit < 8; digit++) {
        if (digit > 0 && num == 0) {
            lc.setChar(0, digit, ' ', false);
        } else {
            lc.setDigit(0, digit, num % 10, false);
        }
        num /= 10;
    }
}
