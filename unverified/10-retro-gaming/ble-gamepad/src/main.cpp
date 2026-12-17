#include <Arduino.h>
#include <BleGamepad.h>

BleGamepad bleGamepad;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting BLE Gamepad!");
  bleGamepad.begin();
  
  // Setup buttons
  pinMode(0, INPUT_PULLUP); // Boot btn
}

void loop() {
  if(bleGamepad.isConnected()) {
    if(digitalRead(0) == LOW) {
      Serial.println("Press X");
      bleGamepad.press(BUTTON_1);
      delay(200);
      bleGamepad.release(BUTTON_1);
    }
  }
}
