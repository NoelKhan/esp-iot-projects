#include <Arduino.h>
#include "esp_task_wdt.h"

// Software Watchdog Timer (SWDT)
// Ensures tasks don't hang indefinitely

// 3 seconds timeout
#define WDT_TIMEOUT 3

void hangingTask(void * param) {
  // Subscribe this task to TWDT
  esp_task_wdt_add(NULL);
  
  for(;;) {
    Serial.println("Task is alive...");
    // Reset timer
    esp_task_wdt_reset(); 
    
    // Simulate a freeze/block logic
    if (millis() > 10000 && millis() < 15000) {
        Serial.println("Task Simulating FREEZE (WDT should trigger reset)...");
        // We purposefully stop resetting WDT here
        delay(5000); // Wait longer than WDT_TIMEOUT
    }
    
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("System Rebooted.");
  
  esp_task_wdt_init(WDT_TIMEOUT, true); // true = panic (reset) on expiration
  esp_task_wdt_add(NULL); // Add current thread (setup/loop)
  
  xTaskCreate(hangingTask, "HangingTask", 2048, NULL, 1, NULL);
}

void loop() {
  esp_task_wdt_reset();
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}
