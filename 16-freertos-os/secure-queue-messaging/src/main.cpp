#include <Arduino.h>

// FreeRTOS Queues
// Safe data passing between tasks

QueueHandle_t sensorQueue;

void producerTask(void * parameter) {
  int sensorValue = 0;
  for(;;) {
    sensorValue = random(0, 1024);
    // Send to back of queue, wait 10 ticks if full
    if (xQueueSend(sensorQueue, &sensorValue, 10) == pdTRUE) {
        // Serial.println("Sent");
    }
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void consumerTask(void * parameter) {
  int receivedValue = 0;
  for(;;) {
    // Receive from queue, wait indefinitely if empty
    if (xQueueReceive(sensorQueue, &receivedValue, portMAX_DELAY) == pdTRUE) {
        Serial.print("Consumer received: ");
        Serial.println(receivedValue);
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  // Create queue for 10 integers
  sensorQueue = xQueueCreate(10, sizeof(int));
  
  xTaskCreate(producerTask, "Producer", 2048, NULL, 1, NULL);
  xTaskCreate(consumerTask, "Consumer", 2048, NULL, 1, NULL);
}

void loop() {
}
