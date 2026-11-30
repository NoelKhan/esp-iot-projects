#include <Arduino.h>

// Binary Semaphore for synchronization
// Task A (Interrupt or Timer) -> Gives Semaphore
// Task B (Worker) -> Takes Semaphore (Runs only when triggered)

SemaphoreHandle_t syncSemaphore;

void workerTask(void * param) {
  for(;;) {
    // Block until semaphore is given
    if (xSemaphoreTake(syncSemaphore, portMAX_DELAY) == pdTRUE) {
        Serial.println("Worker: Trigger received! Processing...");
        delay(100); // Simulate work
        Serial.println("Worker: Done.");
    }
  }
}

void periodicTriggerTask(void * param) {
  for(;;) {
     vTaskDelay(3000 / portTICK_PERIOD_MS);
     Serial.println("Trigger: Giving Semaphore");
     xSemaphoreGive(syncSemaphore);
  }
}

void setup() {
  Serial.begin(115200);
  syncSemaphore = xSemaphoreCreateBinary();
  
  xTaskCreate(workerTask, "Worker", 2048, NULL, 1, NULL);
  xTaskCreate(periodicTriggerTask, "Trigger", 2048, NULL, 1, NULL);
}

void loop() {}
