#include <Arduino.h>

// Multiprocessing on ESP32 (Dual Core)
// Core 0: Wireless/Background
// Core 1: Arduino Loop/App

TaskHandle_t TaskA_Handle;
TaskHandle_t TaskB_Handle;

void TaskA_Code(void * parameter) {
  Serial.print("TaskA running on core: ");
  Serial.println(xPortGetCoreID()); // Should be 0
  
  for (;;) {
    // Heavy computation simulation
    unsigned long result = 0;
    for (int i=0; i<1000000; i++) {
        result += i;
    }
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void TaskB_Code(void * parameter) {
  Serial.print("TaskB running on core: ");
  Serial.println(xPortGetCoreID()); // Should be 1
  
  for(;;) {
      digitalWrite(2, !digitalRead(2)); // Blink
      vTaskDelay(500 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);

  // Pin Task A to Core 0
  xTaskCreatePinnedToCore(
    TaskA_Code, "TaskA", 10000, NULL, 1, &TaskA_Handle, 0
  );
  
  // Pin Task B to Core 1
  xTaskCreatePinnedToCore(
    TaskB_Code, "TaskB", 10000, NULL, 1, &TaskB_Handle, 1
  );
}

void loop() {
  // The 'loop' is technically a task on Core 1 already.
  // We can leave it empty or delete it.
  vTaskDelete(NULL);
}
