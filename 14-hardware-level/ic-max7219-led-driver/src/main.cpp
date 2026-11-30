#include <Arduino.h>
#include "LedControl.h"

// MAX7219 driving 8-digit 7-segment display
// DataIn 12, CLK 11, LOAD 10

LedControl lc=LedControl(12, 11, 10, 1);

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
    if (num < 10) {
        lc.setDigit(0, 0, num, false);
    } else {
        lc.setDigit(0, 0, num % 10, false);
        lc.setDigit(0, 1, (num / 10) % 10, false);
        // ... extend logic for more digits
    }
}
