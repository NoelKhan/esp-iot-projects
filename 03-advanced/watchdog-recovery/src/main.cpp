/**
 * Watchdog Timer & Auto-Recovery
 * Automatic system recovery from crashes/hangs
 * Production-ready reliability features
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <esp_task_wdt.h>
  #define WDT_TIMEOUT 30  // 30 seconds
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  extern "C" {
    #include "user_interface.h"
  }
#endif

#include <Preferences.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define LED_PIN 2
#define TEST_BUTTON_PIN 0

// ============ GLOBALS ============
Preferences preferences;

struct SystemStats {
  uint32_t bootCount;
  uint32_t crashCount;
  uint32_t wdtResets;
  uint32_t lastBootReason;
  unsigned long longestUptime;
} stats;

// ============ BOOT REASON ============
void printBootReason() {
  #ifdef ESP32
    esp_reset_reason_t reason = esp_reset_reason();
    
    Serial.println("\n🔍 Boot Reason:");
    switch (reason) {
      case ESP_RST_POWERON:
        Serial.println("  ⚡ Power-on reset");
        break;
      case ESP_RST_SW:
        Serial.println("  🔄 Software reset");
        break;
      case ESP_RST_PANIC:
        Serial.println("  💥 Panic reset (crash!)");
        stats.crashCount++;
        break;
      case ESP_RST_INT_WDT:
        Serial.println("  ⏰ Interrupt watchdog");
        stats.wdtResets++;
        break;
      case ESP_RST_TASK_WDT:
        Serial.println("  ⏰ Task watchdog");
        stats.wdtResets++;
        break;
      case ESP_RST_WDT:
        Serial.println("  ⏰ Other watchdog");
        stats.wdtResets++;
        break;
      case ESP_RST_BROWNOUT:
        Serial.println("  ⚠️ Brownout reset (low voltage)");
        break;
      case ESP_RST_SDIO:
        Serial.println("  📡 SDIO reset");
        break;
      default:
        Serial.println("  ❓ Unknown");
        break;
    }
    
    stats.lastBootReason = (uint32_t)reason;
  #elif defined(ESP8266)
    rst_info *resetInfo = system_get_rst_info();
    Serial.println("\n🔍 Boot Reason: " + String(resetInfo->reason));
    
    if (resetInfo->reason == REASON_WDT_RST || resetInfo->reason == REASON_SOFT_WDT_RST) {
      stats.wdtResets++;
    }
    stats.lastBootReason = resetInfo->reason;
  #endif
}

// ============ STATISTICS ============
void loadStats() {
  preferences.begin("system", false);
  
  stats.bootCount = preferences.getUInt("bootCount", 0);
  stats.crashCount = preferences.getUInt("crashCount", 0);
  stats.wdtResets = preferences.getUInt("wdtResets", 0);
  stats.longestUptime = preferences.getULong("longestUp", 0);
  
  preferences.end();
}

void saveStats() {
  preferences.begin("system", false);
  
  preferences.putUInt("bootCount", stats.bootCount);
  preferences.putUInt("crashCount", stats.crashCount);
  preferences.putUInt("wdtResets", stats.wdtResets);
  
  unsigned long currentUptime = millis() / 1000;
  if (currentUptime > stats.longestUptime) {
    stats.longestUptime = currentUptime;
    preferences.putULong("longestUp", stats.longestUptime);
  }
  
  preferences.end();
}

void printStats() {
  Serial.println("\n📊 System Statistics:");
  Serial.println("  Boot Count: " + String(stats.bootCount));
  Serial.println("  Crash Count: " + String(stats.crashCount));
  Serial.println("  WDT Resets: " + String(stats.wdtResets));
  Serial.println("  Longest Uptime: " + String(stats.longestUptime) + "s");
  Serial.println("  Current Uptime: " + String(millis() / 1000) + "s");
  
  if (stats.bootCount > 0) {
    float reliability = (1.0 - (float)stats.crashCount / stats.bootCount) * 100;
    Serial.println("  Reliability: " + String(reliability, 1) + "%");
  }
  Serial.println();
}

// ============ WATCHDOG SETUP ============
void setupWatchdog() {
  #ifdef ESP32
    Serial.println("⏰ Setting up watchdog (30s timeout)...");
    
    esp_task_wdt_init(WDT_TIMEOUT, true);  // Enable panic reboot
    esp_task_wdt_add(NULL);  // Add current thread
    
    Serial.println("✅ Watchdog enabled");
  #elif defined(ESP8266)
    Serial.println("⏰ ESP8266 hardware watchdog active");
    // ESP8266 has hardware watchdog (can't disable)
    // Must call yield() or delay() every few seconds
  #endif
}

void feedWatchdog() {
  #ifdef ESP32
    esp_task_wdt_reset();
  #elif defined(ESP8266)
    // ESP8266_WDTO_8S is longest, feed it
    ESP.wdtFeed();
  #endif
}

// ============ TEST SCENARIOS ============
void testInfiniteLoop() {
  Serial.println("\n⚠️ TEST: Infinite loop (watchdog should trigger)...");
  while (true) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    delay(100);
    // NOT feeding watchdog!
  }
}

void testCrash() {
  Serial.println("\n⚠️ TEST: Forcing crash (watchdog recovery)...");
  delay(1000);
  
  // Dereference null pointer (causes crash)
  int *ptr = nullptr;
  *ptr = 42;  // This will crash!
}

void testMemoryLeak() {
  Serial.println("\n⚠️ TEST: Memory leak simulation...");
  
  while (true) {
    char *leak = new char[1024];
    Serial.println("Free heap: " + String(ESP.getFreeHeap()));
    
    feedWatchdog();  // Keep feeding to see memory decline
    delay(100);
    
    if (ESP.getFreeHeap() < 10000) {
      Serial.println("💥 Low memory - would crash soon!");
      delete[] leak;
      break;
    }
  }
}

// ============ HEALTH MONITORING ============
void checkSystemHealth() {
  static unsigned long lastCheck = 0;
  
  if (millis() - lastCheck >= 10000) {  // Every 10 seconds
    lastCheck = millis();
    
    uint32_t freeHeap = ESP.getFreeHeap();
    int32_t rssi = WiFi.RSSI();
    
    Serial.println("🏥 Health Check:");
    Serial.println("  Free Heap: " + String(freeHeap / 1024) + " KB");
    Serial.println("  WiFi RSSI: " + String(rssi) + " dBm");
    Serial.println("  Uptime: " + String(millis() / 1000) + "s");
    
    // Check for critical conditions
    if (freeHeap < 20000) {
      Serial.println("  ⚠️ WARNING: Low memory!");
    }
    
    if (rssi < -85) {
      Serial.println("  ⚠️ WARNING: Weak WiFi signal!");
    }
    
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("  ⚠️ WARNING: WiFi disconnected!");
      // Attempt reconnect
      WiFi.reconnect();
    }
    
    Serial.println();
    
    // Save stats periodically
    saveStats();
  }
}

// ============ BUTTON TEST MENU ============
void checkButton() {
  static unsigned long lastPress = 0;
  static int pressCount = 0;
  
  if (digitalRead(TEST_BUTTON_PIN) == LOW) {
    if (millis() - lastPress > 300) {
      pressCount++;
      lastPress = millis();
      
      Serial.println("\n🔘 Button press #" + String(pressCount));
      Serial.println("Press again quickly to select test:");
      Serial.println("  2 presses = Infinite loop test");
      Serial.println("  3 presses = Crash test");
      Serial.println("  4 presses = Memory leak test");
      Serial.println("  5 presses = Clear statistics");
    }
  }
  
  // Execute test after delay
  if (pressCount > 0 && millis() - lastPress > 2000) {
    switch (pressCount) {
      case 2:
        testInfiniteLoop();
        break;
      case 3:
        testCrash();
        break;
      case 4:
        testMemoryLeak();
        break;
      case 5:
        Serial.println("\n🗑️ Clearing statistics...");
        preferences.begin("system", false);
        preferences.clear();
        preferences.end();
        stats = {0};
        Serial.println("✅ Statistics cleared - rebooting...");
        delay(1000);
        ESP.restart();
        break;
    }
    pressCount = 0;
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n⏰ Watchdog Timer & Auto-Recovery");
  Serial.println("===================================\n");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(TEST_BUTTON_PIN, INPUT_PULLUP);
  
  // Load statistics
  loadStats();
  stats.bootCount++;
  
  // Print boot reason, and save at once: the next crash may come before the first health check
  printBootReason();
  saveStats();
  printStats();
  
  // Setup watchdog
  setupWatchdog();
  
  // Connect WiFi (with timeout)
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int timeout = 0;
  while (WiFi.status() != WL_CONNECTED && timeout < 40) {
    delay(500);
    Serial.print(".");
    feedWatchdog();  // Feed during long operations!
    timeout++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n⚠️ WiFi connection failed, continuing anyway");
  }
  
  Serial.println("\n✅ System ready!");
  Serial.println("💡 Press BOOT button 2-5 times to trigger tests\n");
}

// ============ LOOP ============
void loop() {
  // CRITICAL: Feed watchdog regularly!
  feedWatchdog();
  
  // Monitor system health
  checkSystemHealth();
  
  // Check test button
  checkButton();
  
  // Blink LED to show running
  static unsigned long lastBlink = 0;
  if (millis() - lastBlink > 1000) {
    lastBlink = millis();
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  }
  
  // Your application code here
  delay(100);
}

/*
 * WATCHDOG FEATURES:
 * 
 * - Automatic recovery from hangs
 * - Crash detection & reboot
 * - System health monitoring
 * - Boot reason tracking
 * - Reliability statistics
 * - Memory monitoring
 * - WiFi recovery
 * 
 * BEST PRACTICES:
 * 
 * 1. Feed watchdog regularly (every 10s)
 * 2. Feed during long operations
 * 3. Monitor free heap
 * 4. Handle WiFi disconnects
 * 5. Log boot reasons
 * 6. Test recovery scenarios
 * 
 * APPLICATIONS:
 * - Production devices
 * - Remote deployments
 * - Unmanned systems
 * - Critical infrastructure
 * - 24/7 operation
 * 
 * TESTING:
 * - Use button tests safely
 * - Device will auto-recover
 * - Check statistics after reboot
 * - Verify watchdog timeout
 * 
 * PRODUCTION TIPS:
 * - Increase timeout if needed
 * - Add remote monitoring
 * - Log to SD/cloud
 * - Implement gradual recovery
 * - Alert on repeated crashes
 */
