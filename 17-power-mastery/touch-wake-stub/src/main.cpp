#include <Arduino.h>

// Deep Sleep with Touch Wake UP
// Use GPIO 4 (Touch 0) or similar

#define Threshold 40 /* Greater the value, more the sensitivity */

RTC_DATA_ATTR int bootCount = 0;

void callback() {
  // Placeholder callback
}

void setup() {
  Serial.begin(115200);
  delay(1000); 

  // Print reason
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TOUCHPAD) {
      Serial.println("Woke up by Touch!");
  }

  // Setup Touch
  touchAttachInterrupt(T0, callback, Threshold); // T0 is usually GPIO 4
  esp_sleep_enable_touchpad_wakeup();

  Serial.println("Going to sleep. Touch GPIO 4 (T0) to wake.");
  esp_deep_sleep_start();
}

void loop() {}
