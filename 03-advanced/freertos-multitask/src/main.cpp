/**
 * FreeRTOS Multi-Tasking Example
 * Run multiple tasks concurrently on ESP32
 * Essential for complex IoT applications
 */

#include <Arduino.h>

// ============ TASK HANDLES ============
TaskHandle_t sensorTaskHandle = NULL;
TaskHandle_t networkTaskHandle = NULL;
TaskHandle_t displayTaskHandle = NULL;

// ============ SHARED DATA ============
// Use mutex for thread-safe access
SemaphoreHandle_t dataMutex;

struct SharedData {
  float temperature;
  float humidity;
  int wifiRSSI;
  unsigned long lastUpdate;
} sharedData;

// ============ SENSOR TASK ============
// Runs on Core 0, reads sensors every second
void sensorTask(void *parameter) {
  Serial.println("[Sensor] Task started on Core " + String(xPortGetCoreID()));
  
  while (true) {
    // Simulate sensor reading
    float temp = 22.0 + (random(-50, 50) / 10.0);
    float hum = 55.0 + (random(-100, 100) / 10.0);
    
    // Thread-safe write to shared data
    if (xSemaphoreTake(dataMutex, portMAX_DELAY)) {
      sharedData.temperature = temp;
      sharedData.humidity = hum;
      sharedData.lastUpdate = millis();
      xSemaphoreGive(dataMutex);
    }
    
    Serial.printf("[Sensor] Temp: %.1f°C, Humidity: %.1f%%\n", temp, hum);
    
    vTaskDelay(pdMS_TO_TICKS(1000));  // 1 second delay
  }
}

// ============ NETWORK TASK ============
// Runs on Core 0, handles WiFi/MQTT
void networkTask(void *parameter) {
  Serial.println("[Network] Task started on Core " + String(xPortGetCoreID()));
  
  while (true) {
    // Thread-safe read from shared data
    float temp, hum;
    if (xSemaphoreTake(dataMutex, portMAX_DELAY)) {
      temp = sharedData.temperature;
      hum = sharedData.humidity;
      sharedData.wifiRSSI = -50 + random(-20, 20);  // Simulated
      xSemaphoreGive(dataMutex);
    }
    
    // Simulate sending data (would be MQTT publish, HTTP POST, etc.)
    Serial.printf("[Network] Would send: {temp: %.1f, hum: %.1f}\n", temp, hum);
    
    vTaskDelay(pdMS_TO_TICKS(5000));  // Every 5 seconds
  }
}

// ============ DISPLAY TASK ============
// Runs on Core 1, updates display
void displayTask(void *parameter) {
  Serial.println("[Display] Task started on Core " + String(xPortGetCoreID()));
  
  while (true) {
    // Thread-safe read
    float temp, hum;
    int rssi;
    unsigned long lastUpdate;
    
    if (xSemaphoreTake(dataMutex, portMAX_DELAY)) {
      temp = sharedData.temperature;
      hum = sharedData.humidity;
      rssi = sharedData.wifiRSSI;
      lastUpdate = sharedData.lastUpdate;
      xSemaphoreGive(dataMutex);
    }
    
    // Simulate display update
    Serial.println("┌────────────────────────┐");
    Serial.printf("│ 🌡️  Temp: %6.1f°C     │\n", temp);
    Serial.printf("│ 💧 Hum:  %6.1f%%      │\n", hum);
    Serial.printf("│ 📶 RSSI: %4d dBm     │\n", rssi);
    Serial.printf("│ ⏱️  Age:  %4lus         │\n", (millis() - lastUpdate) / 1000);
    Serial.println("└────────────────────────┘");
    
    vTaskDelay(pdMS_TO_TICKS(2000));  // Update display every 2 seconds
  }
}

// ============ LED BLINK TASK ============
// Simple background task
void ledBlinkTask(void *parameter) {
  pinMode(2, OUTPUT);
  
  while (true) {
    digitalWrite(2, HIGH);
    vTaskDelay(pdMS_TO_TICKS(100));
    digitalWrite(2, LOW);
    vTaskDelay(pdMS_TO_TICKS(900));
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚡ FreeRTOS Multi-Tasking Demo");
  Serial.println("==============================\n");
  Serial.printf("ESP32 Cores: %d\n", ESP.getChipCores());
  Serial.printf("Free Heap: %d bytes\n\n", ESP.getFreeHeap());
  
  // Create mutex for shared data
  dataMutex = xSemaphoreCreateMutex();
  
  // Initialize shared data
  sharedData.temperature = 0;
  sharedData.humidity = 0;
  sharedData.wifiRSSI = 0;
  sharedData.lastUpdate = 0;
  
  // Create tasks
  // xTaskCreatePinnedToCore(function, name, stack, param, priority, handle, core)
  
  xTaskCreatePinnedToCore(
    sensorTask,        // Function
    "SensorTask",      // Name
    4096,              // Stack size (bytes)
    NULL,              // Parameters
    2,                 // Priority (higher = more important)
    &sensorTaskHandle, // Handle
    0                  // Core (0 or 1)
  );
  
  xTaskCreatePinnedToCore(
    networkTask,
    "NetworkTask",
    8192,              // More stack for network operations
    NULL,
    1,
    &networkTaskHandle,
    0                  // Same core as sensor (WiFi runs here)
  );
  
  xTaskCreatePinnedToCore(
    displayTask,
    "DisplayTask",
    4096,
    NULL,
    1,
    &displayTaskHandle,
    1                  // Different core for UI responsiveness
  );
  
  xTaskCreatePinnedToCore(
    ledBlinkTask,
    "LEDTask",
    1024,              // Small stack for simple task
    NULL,
    0,                 // Lowest priority
    NULL,
    1
  );
  
  Serial.println("✅ All tasks created!\n");
  Serial.printf("Free Heap after tasks: %d bytes\n\n", ESP.getFreeHeap());
}

// ============ LOOP ============
void loop() {
  // Main loop can do other things or just monitor
  static unsigned long lastStatus = 0;
  
  if (millis() - lastStatus > 10000) {
    lastStatus = millis();
    
    Serial.println("\n📊 System Status:");
    Serial.printf("   Free Heap: %d bytes\n", ESP.getFreeHeap());
    Serial.printf("   Sensor Task Stack High Water Mark: %d\n", 
                  uxTaskGetStackHighWaterMark(sensorTaskHandle));
    Serial.printf("   Network Task Stack High Water Mark: %d\n", 
                  uxTaskGetStackHighWaterMark(networkTaskHandle));
    Serial.printf("   Display Task Stack High Water Mark: %d\n\n", 
                  uxTaskGetStackHighWaterMark(displayTaskHandle));
  }
  
  vTaskDelay(pdMS_TO_TICKS(1000));
}
