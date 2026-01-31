/**
 * SD Card Data Logger
 * Logs sensor data with timestamps to CSV files
 * Perfect for long-term monitoring projects
 */

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <time.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// NTP Server for timestamps
const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET = 0;      // Adjust for your timezone
const int DAYLIGHT_OFFSET = 0;

// SD Card CS Pin
#ifdef ESP32
  #define SD_CS 5
#elif defined(ESP8266)
  #define SD_CS 15  // D8
#endif

// Logging interval (milliseconds)
#define LOG_INTERVAL 10000  // 10 seconds

// ============ GLOBALS ============
File logFile;
String currentLogFile;
unsigned long lastLog = 0;
int logCount = 0;

// ============ TIME FUNCTIONS ============
String getTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "0000-00-00 00:00:00";
  }
  
  char buffer[25];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
  return String(buffer);
}

String getDateForFilename() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "unknown";
  }
  
  char buffer[15];
  strftime(buffer, sizeof(buffer), "%Y%m%d", &timeinfo);
  return String(buffer);
}

// ============ SD CARD FUNCTIONS ============
bool initSDCard() {
  Serial.print("Initializing SD card...");
  
  if (!SD.begin(SD_CS)) {
    Serial.println(" FAILED!");
    return false;
  }
  
  Serial.println(" OK!");
  
  // Print card info
  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("SD Card Size: %llu MB\n", cardSize);
  Serial.printf("Total Space: %llu MB\n", SD.totalBytes() / (1024 * 1024));
  Serial.printf("Used Space: %llu MB\n", SD.usedBytes() / (1024 * 1024));
  
  return true;
}

bool createLogFile() {
  // Create filename with date
  String date = getDateForFilename();
  currentLogFile = "/log_" + date + ".csv";
  
  // Check if file exists
  bool fileExists = SD.exists(currentLogFile);
  
  logFile = SD.open(currentLogFile, FILE_APPEND);
  
  if (!logFile) {
    Serial.println("❌ Failed to create log file!");
    return false;
  }
  
  // Write header if new file
  if (!fileExists) {
    logFile.println("timestamp,temperature,humidity,pressure,light,battery,wifi_rssi");
    Serial.println("📄 Created new log file: " + currentLogFile);
  } else {
    Serial.println("📄 Appending to: " + currentLogFile);
  }
  
  logFile.close();
  return true;
}

bool logData(float temp, float humidity, float pressure, int light, float battery, int rssi) {
  logFile = SD.open(currentLogFile, FILE_APPEND);
  
  if (!logFile) {
    Serial.println("❌ Failed to open log file!");
    return false;
  }
  
  // Build CSV line
  String line = getTimestamp() + ",";
  line += String(temp, 2) + ",";
  line += String(humidity, 2) + ",";
  line += String(pressure, 2) + ",";
  line += String(light) + ",";
  line += String(battery, 2) + ",";
  line += String(rssi);
  
  logFile.println(line);
  logFile.close();
  
  logCount++;
  Serial.printf("📝 [%d] %s\n", logCount, line.c_str());
  
  return true;
}

void listFiles(const char* dirname, uint8_t levels) {
  Serial.printf("\n📁 Listing directory: %s\n", dirname);
  
  File root = SD.open(dirname);
  if (!root || !root.isDirectory()) {
    Serial.println("Failed to open directory");
    return;
  }
  
  File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      Serial.printf("  📁 %s/\n", file.name());
      if (levels) {
        listFiles(file.path(), levels - 1);
      }
    } else {
      Serial.printf("  📄 %-20s %8d bytes\n", file.name(), file.size());
    }
    file = root.openNextFile();
  }
}

// ============ SENSOR SIMULATION ============
// Replace with actual sensor readings
float readTemperature() {
  return 22.0 + random(-50, 50) / 10.0;
}

float readHumidity() {
  return 55.0 + random(-100, 100) / 10.0;
}

float readPressure() {
  return 1013.25 + random(-100, 100) / 10.0;
}

int readLight() {
  return random(0, 1000);
}

float readBattery() {
  return 3.7 + random(-5, 5) / 10.0;
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n💾 SD Card Data Logger");
  Serial.println("======================\n");
  
  // Connect WiFi (for NTP time)
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" OK!");
    Serial.println("IP: " + WiFi.localIP().toString());
    
    // Configure NTP
    configTime(GMT_OFFSET, DAYLIGHT_OFFSET, NTP_SERVER);
    Serial.println("⏰ NTP time synchronized");
  } else {
    Serial.println(" FAILED (continuing without time sync)");
  }
  
  // Initialize SD card
  if (!initSDCard()) {
    Serial.println("❌ SD Card initialization failed!");
    Serial.println("Check wiring and card format (FAT32)");
    while (1) delay(1000);
  }
  
  // List existing files
  listFiles("/", 1);
  
  // Create log file
  if (!createLogFile()) {
    Serial.println("❌ Failed to create log file!");
    while (1) delay(1000);
  }
  
  Serial.println("\n✅ Logger ready! Logging every " + String(LOG_INTERVAL/1000) + " seconds\n");
}

// ============ LOOP ============
void loop() {
  if (millis() - lastLog >= LOG_INTERVAL) {
    lastLog = millis();
    
    // Check for new day (create new file)
    String date = getDateForFilename();
    if (!currentLogFile.endsWith(date + ".csv")) {
      createLogFile();
    }
    
    // Read sensors
    float temp = readTemperature();
    float humidity = readHumidity();
    float pressure = readPressure();
    int light = readLight();
    float battery = readBattery();
    int rssi = WiFi.RSSI();
    
    // Log data
    logData(temp, humidity, pressure, light, battery, rssi);
  }
  
  // Check Serial for commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd == "list") {
      listFiles("/", 1);
    } else if (cmd == "status") {
      Serial.printf("\n📊 Status:\n");
      Serial.printf("   Log entries: %d\n", logCount);
      Serial.printf("   Current file: %s\n", currentLogFile.c_str());
      Serial.printf("   Free space: %llu MB\n", (SD.totalBytes() - SD.usedBytes()) / (1024 * 1024));
    } else if (cmd.startsWith("read ")) {
      String filename = cmd.substring(5);
      File f = SD.open(filename);
      if (f) {
        while (f.available()) {
          Serial.write(f.read());
        }
        f.close();
      }
    }
  }
}
