/**
 * SD Card Data Logger
 * Log sensor data to SD card with timestamps
 * CSV format for easy analysis
 */

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <vector>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// SD Card pins (adjust for your module)
#ifdef ESP32
  #define SD_CS 5
  #define SD_MOSI 23
  #define SD_MISO 19
  #define SD_SCK 18
#elif defined(ESP8266)
  #define SD_CS 15  // D8
  // ESP8266 uses default SPI pins
#endif

// Sensor pin
#define SENSOR_PIN 34  // Analog sensor

// Log interval
const unsigned long LOG_INTERVAL = 5000;  // 5 seconds

// ============ GLOBALS ============
unsigned long lastLogTime = 0;
String logFileName = "/datalog.csv";

// ============ SD CARD FUNCTIONS ============
bool initSDCard() {
  Serial.println("📁 Initializing SD card...");
  
  #ifdef ESP32
    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  #endif
  
  if (!SD.begin(SD_CS)) {
    Serial.println("❌ SD card initialization failed!");
    return false;
  }
  
  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("❌ No SD card attached!");
    return false;
  }
  
  Serial.print("✅ SD Card Type: ");
  if (cardType == CARD_MMC) Serial.println("MMC");
  else if (cardType == CARD_SD) Serial.println("SD");
  else if (cardType == CARD_SDHC) Serial.println("SDHC");
  else Serial.println("UNKNOWN");
  
  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("📊 SD Card Size: %lluMB\n", cardSize);
  
  return true;
}

void createLogFile() {
  // Check if log file exists
  if (SD.exists(logFileName.c_str())) {
    Serial.println("📄 Log file exists: " + logFileName);
    return;
  }
  
  // Create new file with header
  File file = SD.open(logFileName.c_str(), FILE_WRITE);
  if (!file) {
    Serial.println("❌ Failed to create log file!");
    return;
  }
  
  // Write CSV header
  file.println("Timestamp,Uptime(ms),SensorValue,Temperature,FreeHeap");
  file.close();
  
  Serial.println("✅ Created log file with header");
}

void logData(int sensorValue, float temperature, uint32_t freeHeap) {
  File file = SD.open(logFileName.c_str(), FILE_APPEND);
  if (!file) {
    Serial.println("❌ Failed to open log file!");
    return;
  }
  
  // Get timestamp (if WiFi connected, use NTP; otherwise use uptime)
  unsigned long timestamp = millis();
  
  // Format: Timestamp,Uptime,SensorValue,Temperature,FreeHeap
  String logEntry = String(timestamp) + "," + 
                   String(millis()) + "," + 
                   String(sensorValue) + "," + 
                   String(temperature, 2) + "," + 
                   String(freeHeap);
  
  file.println(logEntry);
  file.close();
  
  Serial.println("📝 Logged: " + logEntry);
}

void readLastEntries(int count = 10) {
  Serial.println("\n📖 Last " + String(count) + " entries:");
  Serial.println("----------------------------------------");
  
  File file = SD.open(logFileName.c_str(), FILE_READ);
  if (!file) {
    Serial.println("❌ Failed to open log file!");
    return;
  }
  
  // Start near the end of a long file. No line is longer than 100 characters
  size_t tailSize = (count + 1) * 100;
  if (file.size() > tailSize) file.seek(file.size() - tailSize);
  file.readStringUntil('\n');  // The header, or the rest of a line cut in two
  
  std::vector<String> lines;  // Never more than the last "count" lines
  while (file.available()) {
    lines.push_back(file.readStringUntil('\n'));
    if ((int)lines.size() > count) lines.erase(lines.begin());
  }
  file.close();
  
  for (const String& line : lines) {
    Serial.println(line);
  }
  
  Serial.println("----------------------------------------\n");
}

void getFileStats() {
  File file = SD.open(logFileName.c_str(), FILE_READ);
  if (!file) {
    Serial.println("❌ File not found!");
    return;
  }
  
  size_t fileSize = file.size();
  file.close();
  
  Serial.println("\n📊 File Statistics:");
  Serial.println("File: " + logFileName);
  Serial.println("Size: " + String(fileSize) + " bytes");
  Serial.println("Size: " + String(fileSize / 1024.0, 2) + " KB");
  
  // Count lines
  file = SD.open(logFileName.c_str(), FILE_READ);
  int lineCount = 0;
  while (file.available()) {
    file.readStringUntil('\n');
    lineCount++;
  }
  file.close();
  
  Serial.println("Lines: " + String(lineCount));
  Serial.println();
}

void deleteLogFile() {
  if (SD.remove(logFileName.c_str())) {
    Serial.println("🗑️ Log file deleted");
  } else {
    Serial.println("❌ Failed to delete log file");
  }
}

// ============ SERIAL COMMANDS ============
void handleSerialCommands() {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    
    if (command == "read") {
      readLastEntries(20);
      
    } else if (command == "stats") {
      getFileStats();
      
    } else if (command == "delete") {
      deleteLogFile();
      createLogFile();
      
    } else if (command == "test") {
      Serial.println("🧪 Logging test entry...");
      logData(random(0, 4096), random(20, 30), ESP.getFreeHeap());
      
    } else if (command == "help") {
      Serial.println("\n📋 Available commands:");
      Serial.println("  read   - Show last 20 entries");
      Serial.println("  stats  - Show file statistics");
      Serial.println("  delete - Delete log file");
      Serial.println("  test   - Log test entry");
      Serial.println("  help   - Show this message\n");
      
    } else {
      Serial.println("❓ Unknown command. Type 'help' for commands.");
    }
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📁 SD Card Data Logger");
  Serial.println("======================\n");
  
  // Initialize sensor pin
  pinMode(SENSOR_PIN, INPUT);
  
  // Initialize SD card
  if (!initSDCard()) {
    Serial.println("❌ Cannot continue without SD card!");
    while (1) delay(1000);
  }
  
  // Create log file
  createLogFile();
  
  // Optional: Connect to WiFi for NTP time
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int timeout = 0;
  while (WiFi.status() != WL_CONNECTED && timeout < 20) {
    delay(500);
    Serial.print(".");
    timeout++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi connected: " + WiFi.localIP().toString());
    // TODO: Add NTP time sync here
  } else {
    Serial.println("\n⚠️ WiFi not connected, using uptime for timestamps");
  }
  
  Serial.println("\n🚀 Logger started!");
  Serial.println("Type 'help' for available commands\n");
  
  // Log startup
  logData(0, 0, ESP.getFreeHeap());
}

// ============ LOOP ============
void loop() {
  // Handle serial commands
  handleSerialCommands();
  
  // Log data at interval
  if (millis() - lastLogTime >= LOG_INTERVAL) {
    lastLogTime = millis();
    
    // Read sensor
    int sensorValue = analogRead(SENSOR_PIN);
    
    // Get temperature (ESP32 only)
    float temperature = 0;
    #ifdef ESP32
      temperature = temperatureRead();
    #endif
    
    // Get free heap
    uint32_t freeHeap = ESP.getFreeHeap();
    
    // Log to SD card
    logData(sensorValue, temperature, freeHeap);
  }
}

/*
 * WIRING (SD Card Module):
 *   SD Card    ESP32     ESP8266
 *   -------    -----     -------
 *   VCC     ── 3.3V   ── 3.3V
 *   GND     ── GND    ── GND
 *   CS      ── GPIO5  ── GPIO15 (D8)
 *   MOSI    ── GPIO23 ── GPIO13 (D7)
 *   MISO    ── GPIO19 ── GPIO12 (D6)
 *   SCK     ── GPIO18 ── GPIO14 (D5)
 * 
 * SD CARD MODULES:
 * - Micro SD Card Module (3.3V)
 * - SPI interface
 * - Supports SD/SDHC cards (up to 32GB)
 * - Use FAT32 format
 * 
 * FILE OPERATIONS:
 * - CSV format for easy Excel import
 * - Append mode preserves data
 * - Periodic backups recommended
 * - Monitor SD card health
 * 
 * APPLICATIONS:
 * - Environmental monitoring
 * - Long-term data collection
 * - Offline data backup
 * - Field deployment logging
 * 
 * TIPS:
 * - Format card as FAT32
 * - Use quality SD cards (Class 10)
 * - Flush writes periodically
 * - Monitor free space
 * - Backup data regularly
 * 
 * CSV FORMAT:
 * Timestamp,Uptime(ms),SensorValue,Temperature,FreeHeap
 * 5000,5000,2048,28.5,250000
 * 10000,10000,2055,28.6,249800
 */
