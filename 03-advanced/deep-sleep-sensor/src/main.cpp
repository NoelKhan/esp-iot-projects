/**
 * Deep Sleep Battery Optimization
 * Wake on timer or external interrupt
 * Critical for battery-powered IoT sensors
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <esp_sleep.h>
  #include <driver/rtc_io.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Sleep duration in seconds
#define SLEEP_DURATION_SEC 300  // 5 minutes

// Wake-up pin (ESP32 only - use RTC GPIO pins)
#define WAKEUP_PIN GPIO_NUM_33  // Touch or button

// ============ RTC MEMORY ============
// Data preserved during deep sleep
RTC_DATA_ATTR int bootCount = 0;
RTC_DATA_ATTR float lastTemperature = 0;

// ============ FUNCTIONS ============
void printWakeupReason() {
  #ifdef ESP32
  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  
  Serial.print("Wakeup cause: ");
  switch(wakeup_reason) {
    case ESP_SLEEP_WAKEUP_EXT0:
      Serial.println("External signal (RTC_IO)");
      break;
    case ESP_SLEEP_WAKEUP_EXT1:
      Serial.println("External signal (RTC_CNTL)");
      break;
    case ESP_SLEEP_WAKEUP_TIMER:
      Serial.println("Timer");
      break;
    case ESP_SLEEP_WAKEUP_TOUCHPAD:
      Serial.println("Touchpad");
      break;
    case ESP_SLEEP_WAKEUP_ULP:
      Serial.println("ULP program");
      break;
    default:
      Serial.printf("Unknown (%d) - probably first boot\n", wakeup_reason);
      break;
  }
  #endif
}

void quickWiFiConnect() {
  // Optimized WiFi connection (faster than default)
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);  // Don't save to flash
  WiFi.setAutoReconnect(false);
  
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
    delay(100);
    Serial.print(".");
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nConnected in %lu ms\n", millis() - startTime);
    Serial.printf("IP: %s, RSSI: %d dBm\n", 
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    Serial.println("\nWiFi connection failed!");
  }
}

float readSensor() {
  // Simulate sensor reading (replace with actual sensor)
  return 20.0 + (random(0, 100) / 10.0);
}

void sendData(float temperature) {
  // Send to your server/MQTT/cloud here
  Serial.printf("📤 Would send: %.1f°C\n", temperature);
  
  // Example: HTTP POST
  // HTTPClient http;
  // http.begin("http://your-server.com/data");
  // http.POST(String(temperature));
  // http.end();
}

void enterDeepSleep() {
  Serial.println("\n😴 Entering deep sleep...");
  Serial.printf("   Duration: %d seconds\n", SLEEP_DURATION_SEC);
  Serial.println("   Goodnight!\n");
  Serial.flush();
  
  // Disable WiFi before sleep
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  
  #ifdef ESP32
  // Configure timer wakeup
  esp_sleep_enable_timer_wakeup(SLEEP_DURATION_SEC * 1000000ULL);
  
  // Configure external wakeup (button on GPIO33)
  // Pull-down resistor required, wake on HIGH
  esp_sleep_enable_ext0_wakeup(WAKEUP_PIN, 1);
  
  // Optional: Isolate GPIO to save more power
  // rtc_gpio_isolate(GPIO_NUM_12);
  
  // Enter deep sleep
  esp_deep_sleep_start();
  
  #elif defined(ESP8266)
  // ESP8266 deep sleep (connect GPIO16 to RST)
  ESP.deepSleep(SLEEP_DURATION_SEC * 1000000ULL);
  #endif
}

// ============ SETUP ============
void setup() {
  unsigned long startTime = millis();
  
  Serial.begin(115200);
  delay(100);  // Short delay for serial
  
  // Increment boot count (survives deep sleep)
  bootCount++;
  
  Serial.println("\n⚡ Deep Sleep Battery Sensor");
  Serial.println("============================");
  Serial.printf("Boot count: %d\n", bootCount);
  Serial.printf("Last temperature: %.1f°C\n", lastTemperature);
  
  printWakeupReason();
  
  // Quick WiFi connect
  quickWiFiConnect();
  
  if (WiFi.status() == WL_CONNECTED) {
    // Read sensor
    float temperature = readSensor();
    lastTemperature = temperature;  // Store in RTC memory
    
    Serial.printf("\n🌡️  Current temperature: %.1f°C\n", temperature);
    
    // Send data
    sendData(temperature);
  }
  
  // Calculate awake time
  unsigned long awakeTime = millis() - startTime;
  Serial.printf("\n⏱️  Awake time: %lu ms\n", awakeTime);
  
  // Go back to sleep
  enterDeepSleep();
}

// ============ LOOP ============
void loop() {
  // Never reaches here - deep sleep restarts from setup()
}
