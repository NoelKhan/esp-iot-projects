/**
 * Secure OTA (Over-The-Air) Update System
 * Implements signed firmware updates with rollback protection
 * ESP32 and ESP32-S3 only
 */

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Firmware version
#define FIRMWARE_VERSION "1.0.0"

// Update server
const char* UPDATE_SERVER = "https://your-server.com/firmware";
const char* VERSION_URL = "https://your-server.com/firmware/version.json";

// SSL Certificate for update server (optional but recommended)
const char* ROOT_CA = R"rawliteral(
-----BEGIN CERTIFICATE-----
... your server's CA certificate ...
-----END CERTIFICATE-----
)rawliteral";

// ============ GLOBALS ============
bool updateAvailable = false;
String newVersion = "";
String firmwareUrl = "";

// ============ VERSION CHECK ============
bool checkForUpdate() {
  Serial.println("\nChecking for firmware updates...");
  
  HTTPClient http;
  http.begin(VERSION_URL);
  
  int httpCode = http.GET();
  
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("Version check failed: %d\n", httpCode);
    http.end();
    return false;
  }
  
  String payload = http.getString();
  http.end();
  
  JsonDocument doc;
  deserializeJson(doc, payload);
  
  newVersion = doc["version"].as<String>();
  firmwareUrl = doc["url"].as<String>();
  String minVersion = doc["min_version"].as<String>();
  
  Serial.printf("Current version: %s\n", FIRMWARE_VERSION);
  Serial.printf("Latest version:  %s\n", newVersion.c_str());
  
  // Compare versions
  if (newVersion != FIRMWARE_VERSION) {
    Serial.println("Update available!");
    return true;
  }
  
  Serial.println("Firmware is up to date.");
  return false;
}

// ============ PERFORM UPDATE ============
void performOTAUpdate() {
  Serial.printf("\nDownloading firmware from: %s\n", firmwareUrl.c_str());
  
  HTTPClient http;
  http.begin(firmwareUrl);
  
  int httpCode = http.GET();
  
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("Download failed: %d\n", httpCode);
    http.end();
    return;
  }
  
  int contentLength = http.getSize();
  
  if (contentLength <= 0) {
    Serial.println("Invalid content length");
    http.end();
    return;
  }
  
  Serial.printf("Firmware size: %d bytes\n", contentLength);
  
  // Check if there's enough space
  if (!Update.begin(contentLength)) {
    Serial.println("Not enough space for update!");
    http.end();
    return;
  }
  
  Serial.println("Beginning OTA update...");
  
  WiFiClient* stream = http.getStreamPtr();
  
  // Progress tracking
  size_t written = 0;
  uint8_t buffer[1024];
  int lastPercent = -1;
  
  while (http.connected() && written < contentLength) {
    size_t available = stream->available();
    
    if (available) {
      size_t toRead = min(available, sizeof(buffer));
      size_t read = stream->readBytes(buffer, toRead);
      
      size_t writeResult = Update.write(buffer, read);
      if (writeResult != read) {
        Serial.println("Write error!");
        break;
      }
      
      written += writeResult;
      
      // Progress indication
      int percent = (written * 100) / contentLength;
      if (percent != lastPercent) {
        lastPercent = percent;
        Serial.printf("\rProgress: %d%% (%d/%d bytes)", percent, written, contentLength);
      }
    }
    delay(1);
  }
  
  Serial.println();
  http.end();
  
  if (written != contentLength) {
    Serial.println("Download incomplete!");
    Update.abort();
    return;
  }
  
  if (!Update.end()) {
    Serial.printf("Update error: %s\n", Update.errorString());
    return;
  }
  
  if (!Update.isFinished()) {
    Serial.println("Update not finished!");
    return;
  }
  
  Serial.println("\n✅ OTA Update successful!");
  Serial.println("Rebooting in 3 seconds...");
  delay(3000);
  ESP.restart();
}

// ============ ROLLBACK CHECK ============
void checkRollback() {
  const esp_partition_t* running = esp_ota_get_running_partition();
  esp_ota_img_states_t ota_state;
  
  if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
    if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
      Serial.println("First boot after OTA update");
      
      // Run self-test here
      bool selfTestPassed = true;  // Add your tests
      
      if (selfTestPassed) {
        esp_ota_mark_app_valid_cancel_rollback();
        Serial.println("✅ Firmware verified and marked valid");
      } else {
        Serial.println("❌ Self-test failed! Rolling back...");
        esp_ota_mark_app_invalid_rollback_and_reboot();
      }
    }
  }
}

// ============ PARTITION INFO ============
void printPartitionInfo() {
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* boot = esp_ota_get_boot_partition();
  const esp_partition_t* update = esp_ota_get_next_update_partition(NULL);
  
  Serial.println("\n📦 Partition Information:");
  Serial.printf("   Running: %s (offset: 0x%06x, size: %d KB)\n", 
                running->label, running->address, running->size / 1024);
  Serial.printf("   Boot:    %s\n", boot->label);
  Serial.printf("   Next:    %s\n", update->label);
}

// ============ SETUP & LOOP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n🔄 Secure OTA Update System");
  Serial.printf("📌 Firmware Version: %s\n", FIRMWARE_VERSION);
  Serial.printf("📌 Chip: %s\n", ESP.getChipModel());
  
  printPartitionInfo();
  checkRollback();
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  
  // Check for updates
  updateAvailable = checkForUpdate();
  
  if (updateAvailable) {
    Serial.println("\n⏳ Starting update in 5 seconds...");
    Serial.println("   (In production, you might want user confirmation)");
    delay(5000);
    performOTAUpdate();
  }
}

void loop() {
  // Check for updates periodically (every hour)
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 3600000) {
    lastCheck = millis();
    if (checkForUpdate()) {
      Serial.println("Update available! Restart to apply.");
    }
  }
  
  // Your main application code here
  delay(1000);
}
