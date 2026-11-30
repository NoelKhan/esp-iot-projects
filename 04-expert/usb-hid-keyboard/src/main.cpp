#include <Arduino.h>
#include "USB.h"
#include "USBHIDKeyboard.h"

USBHIDKeyboard Keyboard;

const int BUTTON_PIN = 0; // Boot button on S2/S3
bool wasPressed = false;

void setup() {
  Serial.begin(115200);
  // Only valid for chips with native USB (S2, S3, C3)
  // Ensure "USB CDC On Boot" is enabled in build flags if using PlatformIO with correct board
  
  Keyboard.begin();
  USB.begin();
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.println("USB HID Keyboard Ready");
}

void loop() {
  bool isPressed = (digitalRead(BUTTON_PIN) == LOW);

  if (isPressed && !wasPressed) {
    Serial.println("Button pressed - Typing...");
    Keyboard.println("Hello from ESP32-S3!");
    wasPressed = true;
    delay(50); // Debounce
  } else if (!isPressed && wasPressed) {
    wasPressed = false;
  }
}
