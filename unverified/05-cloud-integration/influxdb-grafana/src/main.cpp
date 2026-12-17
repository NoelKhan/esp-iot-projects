/**
 * InfluxDB Time Series Data Logger
 * Send sensor data to InfluxDB for Grafana visualization
 * Perfect for long-term IoT monitoring
 */

#include <Arduino.h>
#include <InfluxDbClient.h>
#include <InfluxDbCloud.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// InfluxDB Configuration
// For InfluxDB Cloud:
#define INFLUXDB_URL "https://us-east-1-1.aws.cloud2.influxdata.com"
#define INFLUXDB_TOKEN "YOUR_INFLUXDB_TOKEN"
#define INFLUXDB_ORG "your-org"
#define INFLUXDB_BUCKET "esp-sensors"

// For local InfluxDB (Docker):
// #define INFLUXDB_URL "http://192.168.1.100:8086"
// #define INFLUXDB_TOKEN "your-local-token"
// #define INFLUXDB_ORG "home"
// #define INFLUXDB_BUCKET "sensors"

// Timezone for accurate timestamps
#define TZ_INFO "UTC0"

// ============ GLOBALS ============
InfluxDBClient client(INFLUXDB_URL, INFLUXDB_ORG, INFLUXDB_BUCKET, INFLUXDB_TOKEN, InfluxDbCloud2CACert);

// Data point for sensor readings
Point sensorPoint("environment");

// Device info
String deviceId;
String deviceLocation = "office";  // Change for each device

// ============ SENSOR SIMULATION ============
// Replace with actual sensor code
float readTemperature() {
  return 22.0 + random(-30, 30) / 10.0;
}

float readHumidity() {
  return 55.0 + random(-100, 100) / 10.0;
}

float readPressure() {
  return 1013.25 + random(-50, 50) / 10.0;
}

int readLightLevel() {
  return random(100, 900);
}

float readBatteryVoltage() {
  return 3.7 + random(-3, 3) / 10.0;
}

// ============ INFLUXDB FUNCTIONS ============
bool connectInfluxDB() {
  Serial.print("Connecting to InfluxDB...");
  
  // Set time sync
  timeSync(TZ_INFO, "pool.ntp.org", "time.nis.gov");
  
  // Validate connection
  if (client.validateConnection()) {
    Serial.println(" OK!");
    Serial.print("   Server: ");
    Serial.println(client.getServerUrl());
    return true;
  } else {
    Serial.print(" FAILED: ");
    Serial.println(client.getLastErrorMessage());
    return false;
  }
}

void writeData() {
  // Clear previous data
  sensorPoint.clearFields();
  
  // Add tags (indexed, for filtering)
  sensorPoint.clearTags();
  sensorPoint.addTag("device", deviceId);
  sensorPoint.addTag("location", deviceLocation);
  
  // Add fields (actual data values)
  float temp = readTemperature();
  float humidity = readHumidity();
  float pressure = readPressure();
  int light = readLightLevel();
  float battery = readBatteryVoltage();
  int rssi = WiFi.RSSI();
  
  sensorPoint.addField("temperature", temp);
  sensorPoint.addField("humidity", humidity);
  sensorPoint.addField("pressure", pressure);
  sensorPoint.addField("light", light);
  sensorPoint.addField("battery", battery);
  sensorPoint.addField("rssi", rssi);
  sensorPoint.addField("uptime", millis() / 1000);
  sensorPoint.addField("heap_free", (int)ESP.getFreeHeap());
  
  // Print what we're sending
  Serial.print("📤 Writing: ");
  Serial.println(sensorPoint.toLineProtocol());
  
  // Write to InfluxDB
  if (!client.writePoint(sensorPoint)) {
    Serial.print("❌ Write failed: ");
    Serial.println(client.getLastErrorMessage());
  } else {
    Serial.println("✅ Data written successfully");
  }
}

// ============ BATCH WRITING ============
// For higher throughput
void writeBatchData() {
  // Enable batching
  client.setWriteOptions(
    WriteOptions()
      .writePrecision(WritePrecision::S)  // Second precision
      .batchSize(10)                       // Batch 10 points
      .bufferSize(30)                      // Buffer up to 30
      .flushInterval(10)                   // Flush every 10 seconds
  );
  
  // Write multiple points
  for (int i = 0; i < 5; i++) {
    Point batchPoint("batch_test");
    batchPoint.addTag("device", deviceId);
    batchPoint.addField("value", random(0, 100));
    batchPoint.addField("index", i);
    
    client.writePoint(batchPoint);
  }
  
  // Flush remaining points
  client.flushBuffer();
}

// ============ QUERY DATA ============
void queryLastValues() {
  Serial.println("\n📊 Querying last values...");
  
  String query = "from(bucket: \"" + String(INFLUXDB_BUCKET) + "\") "
                 "|> range(start: -1h) "
                 "|> filter(fn: (r) => r._measurement == \"environment\") "
                 "|> filter(fn: (r) => r.device == \"" + deviceId + "\") "
                 "|> last()";
  
  FluxQueryResult result = client.query(query);
  
  while (result.next()) {
    Serial.printf("   %s: ", result.getValueByName("_field").getString().c_str());
    
    FluxValue value = result.getValueByName("_value");
    if (value.isDouble()) {
      Serial.printf("%.2f\n", value.getDouble());
    } else if (value.isLong()) {
      Serial.printf("%ld\n", value.getLong());
    }
  }
  
  if (result.getError() != "") {
    Serial.print("❌ Query error: ");
    Serial.println(result.getError());
  }
  
  result.close();
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📈 InfluxDB Data Logger");
  Serial.println("=======================\n");
  
  // Generate device ID
  #ifdef ESP32
    uint64_t mac = ESP.getEfuseMac();
    deviceId = "esp32-" + String((uint32_t)mac, HEX);
  #elif defined(ESP8266)
    deviceId = "esp8266-" + String(ESP.getChipId(), HEX);
  #endif
  
  Serial.println("Device ID: " + deviceId);
  Serial.println("Location: " + deviceLocation);
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Connect to InfluxDB
  if (!connectInfluxDB()) {
    Serial.println("⚠️ Continuing without InfluxDB...");
  }
  
  Serial.println("\n✅ Logger ready!\n");
}

// ============ LOOP ============
void loop() {
  // Write data every 10 seconds
  static unsigned long lastWrite = 0;
  if (millis() - lastWrite >= 10000) {
    lastWrite = millis();
    writeData();
  }
  
  // Query data every minute
  static unsigned long lastQuery = 0;
  if (millis() - lastQuery >= 60000) {
    lastQuery = millis();
    queryLastValues();
  }
  
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ WiFi disconnected, reconnecting...");
    WiFi.reconnect();
    delay(5000);
  }
}
