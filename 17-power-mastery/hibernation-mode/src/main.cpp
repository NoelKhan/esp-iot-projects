#include <Arduino.h>

// ESP32 Power Modes
// Active -> Light Sleep -> Deep Sleep -> Hibernation

RTC_DATA_ATTR int bootCount = 0; // Saved in RTC memory

void setup() {
  Serial.begin(115200);
  delay(1000); 

  bootCount++;
  Serial.println("Boot number: " + String(bootCount));

  // Configuring Hibernation (Turning off as much as possible)
  // Disable WiFi/BT
  // ADC, etc are off by default in deep sleep
  
  // Wake up trigger: Timer
  uint64_t sleepSeconds = 10;
  esp_sleep_enable_timer_wakeup(sleepSeconds * 1000000);
  
  Serial.println("Going to hibernation for 10 seconds...");
  Serial.flush();
  
  // Power down RTC peripherals for true hibernation (only RTC timer runs)
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_OFF);
  
  esp_deep_sleep_start();
}

void loop() {
  // Never reached
}
