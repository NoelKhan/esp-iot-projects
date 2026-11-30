/**
 * NTP Time Synchronization
 * Network Time Protocol for accurate timestamps
 * Timezone support, DST, RTC backup
 */

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// NTP Servers
const char* ntpServer1 = "pool.ntp.org";
const char* ntpServer2 = "time.nist.gov";
const long gmtOffset_sec = -18000;  // EST = -5 hours
const int daylightOffset_sec = 3600;  // DST = +1 hour

void printLocalTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("❌ Failed to obtain time");
    return;
  }
  Serial.println(&timeinfo, "📅 %A, %B %d %Y");
  Serial.println(&timeinfo, "🕐 %H:%M:%S");
}

String getFormattedTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "Time not set";
  char buffer[80];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
  return String(buffer);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n🕐 NTP Time Sync\n");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected");
  
  // Configure NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer1, ntpServer2);
  Serial.println("⏳ Syncing time...");
  
  delay(2000);  // Wait for sync
  printLocalTime();
  
  Serial.println("\n📊 Examples:");
  Serial.println("Timestamp: " + getFormattedTime());
  Serial.println("Epoch: " + String(time(nullptr)));
}

void loop() {
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 60000) {  // Every minute
    lastPrint = millis();
    printLocalTime();
  }
  delay(1000);
}

/*
 * TIMEZONE OFFSETS:
 * PST (UTC-8): -28800
 * EST (UTC-5): -18000
 * UTC (UTC+0): 0
 * CET (UTC+1): 3600
 * IST (UTC+5:30): 19800
 * JST (UTC+9): 32400
 * 
 * Use with RTC:
 * - DS3231 for offline time
 * - Sync RTC from NTP
 * - Fall back to RTC if WiFi fails
 */
