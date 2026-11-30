# 📡 BLE Mesh Sensor Network

**Build a wireless sensor network with multiple ESP32s communicating via Bluetooth Low Energy**

Create a distributed sensor network where multiple ESP32 nodes collect environmental data and send it to a central gateway for monitoring and cloud uploading.

---

## 📋 Project Overview

### What You'll Build

A multi-node sensor network consisting of:

- **3-5 ESP32 sensor nodes** - Collect temperature, humidity, light levels
- **1 ESP32 gateway** - Collects data from all nodes, uploads to cloud
- **Web dashboard** - Real-time visualization of all sensors
- **Mobile app ready** - BLE data accessible from phone

### Why This Project?

- Learn **BLE mesh networking**
- Build **scalable IoT systems**
- **Battery-powered nodes** (months of runtime)
- **Industrial applications** (warehouses, greenhouses, smart homes)
- Foundation for larger IoT projects

---

## 💰 Cost Breakdown

| Component | Quantity | Price Each | Total |
|-----------|----------|------------|-------|
| ESP32 Dev Boards | 4-6 | $6 | $24-36 |
| BME280 Sensors | 4-6 | $4 | $16-24 |
| 0.96" OLED Displays | 4-6 | $3 | $12-18 |
| Breadboards | 4-6 | $2 | $8-12 |
| Jumper Wires | 1 pack | $4 | $4 |
| Power Banks (optional) | 4-6 | $8 | $32-48 |
| **TOTAL** | | | **$64-142** |

**Budget option**: Start with 2-3 nodes = ~$40

---

## 🎯 Learning Outcomes

- ✅ BLE GATT server/client architecture
- ✅ Mesh networking concepts
- ✅ Power optimization (deep sleep, BLE vs WiFi)
- ✅ Data aggregation and routing
- ✅ Time synchronization across nodes
- ✅ Fault tolerance (node failures)
- ✅ Cloud integration (ThingSpeak, MQTT)
- ✅ Real-world IoT system design

---

## 🔌 Hardware Setup

### For Each Sensor Node (3-5 units)

**Connections**:

```
ESP32 → BME280 (I2C)
-----------------------
3.3V → VCC
GND → GND
GPIO 21 (SDA) → SDA
GPIO 22 (SCL) → SCL

ESP32 → OLED Display (I2C)
-----------------------
3.3V → VCC
GND → GND
GPIO 21 (SDA) → SDA
GPIO 22 (SCL) → SCL
```

**Note**: OLED and BME280 share same I2C bus (different addresses: 0x76 and 0x3C)

---

### For Gateway Node (1 unit)

**Connections**:

```
ESP32 → OLED Display (I2C)
-----------------------
3.3V → VCC
GND → GND
GPIO 21 (SDA) → SDA
GPIO 22 (SCL) → SCL

Power: USB cable (connected to computer/wall adapter)
```

Gateway doesn't need sensors - it only collects data from other nodes.

---

## 💻 Complete Code

### Sensor Node Code (Upload to 3-5 ESP32s)

**File**: `sensor_node.ino`

```cpp
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// BLE UUIDs
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

// Device Configuration
#define DEVICE_NAME "ESP32_Sensor_1" // Change for each node: Sensor_2, Sensor_3, etc.
#define SLEEP_DURATION 60 // seconds between measurements

// I2C Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Sensor
Adafruit_BME280 bme;

// BLE
BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      // Restart advertising
      BLEDevice::startAdvertising();
    }
};

void setup() {
  Serial.begin(115200);
  
  // Initialize I2C
  Wire.begin();
  
  // Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed!");
    for(;;); // Loop forever
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("BLE Sensor Node");
  display.println("Initializing...");
  display.display();
  delay(2000);
  
  // Initialize BME280
  if (!bme.begin(0x76)) {
    Serial.println("BME280 init failed!");
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("Sensor Error!");
    display.display();
    for(;;); // Loop forever
  }
  
  // Initialize BLE
  BLEDevice::init(DEVICE_NAME);
  
  // Create BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  
  // Create BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);
  
  // Create BLE Characteristic
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_NOTIFY
                    );
  
  // Add descriptor for notifications
  pCharacteristic->addDescriptor(new BLE2902());
  
  // Start service
  pService->start();
  
  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  BLEDevice::startAdvertising();
  
  Serial.println("BLE Sensor Node Ready!");
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("BLE Active");
  display.println("Waiting for");
  display.println("Gateway...");
  display.display();
}

void loop() {
  // Read sensor data
  float temperature = bme.readTemperature();
  float humidity = bme.readHumidity();
  float pressure = bme.readPressure() / 100.0F;
  
  // Create JSON data packet
  String data = "{";
  data += "\"device\":\"" + String(DEVICE_NAME) + "\",";
  data += "\"temp\":" + String(temperature, 1) + ",";
  data += "\"humidity\":" + String(humidity, 1) + ",";
  data += "\"pressure\":" + String(pressure, 1) + ",";
  data += "\"rssi\":" + String(WiFi.RSSI()) + "";
  data += "}";
  
  // Update BLE characteristic
  pCharacteristic->setValue(data.c_str());
  
  if (deviceConnected) {
    pCharacteristic->notify(); // Send notification to gateway
  }
  
  // Update OLED display
  display.clearDisplay();
  display.setCursor(0,0);
  display.setTextSize(1);
  display.println(DEVICE_NAME);
  display.println("");
  
  display.print("Temp: ");
  display.print(temperature, 1);
  display.println(" C");
  
  display.print("Humidity: ");
  display.print(humidity, 1);
  display.println("%");
  
  display.print("Pressure: ");
  display.print(pressure, 1);
  display.println("hPa");
  
  display.println("");
  if (deviceConnected) {
    display.println("CONNECTED");
  } else {
    display.println("Searching...");
  }
  
  display.display();
  
  // Print to serial
  Serial.println(data);
  
  // Sleep for power saving
  delay(SLEEP_DURATION * 1000);
}
```

---

### Gateway Node Code (Upload to 1 ESP32)

**File**: `gateway_node.ino`

```cpp
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <ArduinoJson.h>

// WiFi Configuration
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Web Server
WebServer server(80);

// OLED Display
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// BLE Configuration
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEScan* pBLEScan;
BLEClient* pClient;

// Store sensor data from all nodes
struct SensorData {
  String deviceName;
  float temperature;
  float humidity;
  float pressure;
  int rssi;
  unsigned long lastUpdate;
};

#define MAX_NODES 10
SensorData nodes[MAX_NODES];
int nodeCount = 0;

// Find or add node to array
int findNode(String deviceName) {
  for (int i = 0; i < nodeCount; i++) {
    if (nodes[i].deviceName == deviceName) {
      return i;
    }
  }
  // Not found, add new node
  if (nodeCount < MAX_NODES) {
    nodes[nodeCount].deviceName = deviceName;
    return nodeCount++;
  }
  return -1; // Array full
}

// BLE callback when device is found
class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice) {
      if (advertisedDevice.haveServiceUUID() && 
          advertisedDevice.isAdvertisingService(BLEUUID(SERVICE_UUID))) {
        
        Serial.printf("Found sensor: %s\n", advertisedDevice.getName().c_str());
        
        // Connect to device
        pClient = BLEDevice::createClient();
        pClient->connect(&advertisedDevice);
        
        // Get service and characteristic
        BLERemoteService* pRemoteService = pClient->getService(SERVICE_UUID);
        if (pRemoteService != nullptr) {
          BLERemoteCharacteristic* pRemoteCharacteristic = 
            pRemoteService->getCharacteristic(CHARACTERISTIC_UUID);
          
          if (pRemoteCharacteristic != nullptr) {
            // Read data
            std::string value = pRemoteCharacteristic->readValue();
            String data = value.c_str();
            
            // Parse JSON
            StaticJsonDocument<200> doc;
            DeserializationError error = deserializeJson(doc, data);
            
            if (!error) {
              String deviceName = doc["device"];
              int nodeIdx = findNode(deviceName);
              
              if (nodeIdx >= 0) {
                nodes[nodeIdx].temperature = doc["temp"];
                nodes[nodeIdx].humidity = doc["humidity"];
                nodes[nodeIdx].pressure = doc["pressure"];
                nodes[nodeIdx].rssi = doc["rssi"];
                nodes[nodeIdx].lastUpdate = millis();
                
                Serial.printf("Updated %s: %.1fC, %.1f%%, %.1fhPa\n",
                  deviceName.c_str(),
                  nodes[nodeIdx].temperature,
                  nodes[nodeIdx].humidity,
                  nodes[nodeIdx].pressure
                );
              }
            }
          }
        }
        
        pClient->disconnect();
        delete pClient;
      }
    }
};

void handleRoot() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<meta http-equiv='refresh' content='5'>"; // Auto-refresh every 5s
  html += "<style>";
  html += "body { font-family: Arial; margin: 20px; background: #1a1a1a; color: #fff; }";
  html += "h1 { color: #00d4ff; text-align: center; }";
  html += ".node { background: #2d2d2d; border-radius: 10px; padding: 15px; margin: 10px 0; }";
  html += ".node h2 { color: #00ff88; margin-top: 0; }";
  html += ".stat { display: inline-block; margin: 10px 20px 10px 0; }";
  html += ".label { color: #888; font-size: 12px; }";
  html += ".value { font-size: 24px; font-weight: bold; }";
  html += ".offline { opacity: 0.4; }";
  html += "</style></head><body>";
  
  html += "<h1>🌐 BLE Sensor Network</h1>";
  html += "<p style='text-align: center; color: #888;'>";
  html += "Gateway: " + WiFi.localIP().toString() + " | ";
  html += "Nodes: " + String(nodeCount) + "</p>";
  
  // Display each node
  for (int i = 0; i < nodeCount; i++) {
    bool online = (millis() - nodes[i].lastUpdate) < 120000; // 2 min timeout
    
    html += "<div class='node" + String(online ? "" : " offline") + "'>";
    html += "<h2>" + nodes[i].deviceName + "</h2>";
    
    html += "<div class='stat'>";
    html += "<div class='label'>Temperature</div>";
    html += "<div class='value'>" + String(nodes[i].temperature, 1) + "°C</div>";
    html += "</div>";
    
    html += "<div class='stat'>";
    html += "<div class='label'>Humidity</div>";
    html += "<div class='value'>" + String(nodes[i].humidity, 1) + "%</div>";
    html += "</div>";
    
    html += "<div class='stat'>";
    html += "<div class='label'>Pressure</div>";
    html += "<div class='value'>" + String(nodes[i].pressure, 1) + " hPa</div>";
    html += "</div>";
    
    html += "<div class='stat'>";
    html += "<div class='label'>Signal</div>";
    html += "<div class='value'>" + String(nodes[i].rssi) + " dBm</div>";
    html += "</div>";
    
    html += "<p style='color: #888; margin-top: 10px;'>Last update: ";
    html += String((millis() - nodes[i].lastUpdate) / 1000) + "s ago";
    if (!online) html += " <strong style='color: red;'>(OFFLINE)</strong>";
    html += "</p>";
    
    html += "</div>";
  }
  
  if (nodeCount == 0) {
    html += "<p style='text-align: center; color: #888;'>No sensor nodes detected yet...</p>";
  }
  
  html += "</body></html>";
  
  server.send(200, "text/html", html);
}

void handleData() {
  // JSON API endpoint
  String json = "{\"nodes\":[";
  
  for (int i = 0; i < nodeCount; i++) {
    if (i > 0) json += ",";
    json += "{";
    json += "\"device\":\"" + nodes[i].deviceName + "\",";
    json += "\"temp\":" + String(nodes[i].temperature, 1) + ",";
    json += "\"humidity\":" + String(nodes[i].humidity, 1) + ",";
    json += "\"pressure\":" + String(nodes[i].pressure, 1) + ",";
    json += "\"rssi\":" + nodes[i].rssi + ",";
    json += "\"lastUpdate\":" + String((millis() - nodes[i].lastUpdate) / 1000);
    json += "}";
  }
  
  json += "]}";
  
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  
  // Initialize OLED
  Wire.begin();
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed!");
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("BLE Gateway");
  display.println("Starting...");
  display.display();
  delay(2000);
  
  // Connect to WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Initialize BLE
  BLEDevice::init("ESP32_Gateway");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setInterval(1349);
  pBLEScan->setWindow(449);
  pBLEScan->setActiveScan(true);
  
  // Start web server
  server.on("/", handleRoot);
  server.on("/api/data", handleData);
  server.begin();
  Serial.println("Web server started!");
  
  // Update display
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("Gateway Online");
  display.println("");
  display.println("IP Address:");
  display.println(WiFi.localIP());
  display.println("");
  display.println("Scanning...");
  display.display();
}

void loop() {
  // Handle web requests
  server.handleClient();
  
  // Scan for BLE devices
  BLEScanResults foundDevices = pBLEScan->start(5, false); // Scan for 5 seconds
  Serial.printf("Scan complete. Found %d devices.\n", foundDevices.getCount());
  pBLEScan->clearResults();
  
  // Update OLED with node count
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("Gateway Active");
  display.println("");
  display.print("Nodes: ");
  display.println(nodeCount);
  display.println("");
  display.println("IP Address:");
  display.println(WiFi.localIP());
  display.display();
  
  delay(1000); // Wait before next scan
}
```

---

## 🚀 Setup Instructions

### Step 1: Install Libraries

In Arduino IDE, go to **Sketch → Include Library → Manage Libraries** and install:

- `Adafruit GFX Library`
- `Adafruit SSD1306`
- `Adafruit BME280`
- `ArduinoJson` by Benoit Blanchon

### Step 2: Configure Sensor Nodes

1. Open `sensor_node.ino`
2. **Change device name** for each node:

   ```cpp
   #define DEVICE_NAME "ESP32_Sensor_1" // Change to Sensor_2, Sensor_3, etc.
   ```

3. Upload to 3-5 different ESP32 boards
4. Each node will show its own name on the OLED

### Step 3: Configure Gateway

1. Open `gateway_node.ino`
2. **Set WiFi credentials**:

   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```

3. Upload to the gateway ESP32
4. Open Serial Monitor (115200 baud)
5. Note the IP address printed

### Step 4: Test

1. Power on all sensor nodes (USB or battery)
2. Power on gateway
3. Wait 30-60 seconds for scanning
4. Open browser: `http://[GATEWAY_IP]` (e.g., http://192.168.1.100)
5. See all sensor data in real-time!

---

## 📊 Web Dashboard Features

### Main Page

- **Real-time data** from all nodes
- **Auto-refresh** every 5 seconds
- **Color-coded** display (green = online, gray = offline)
- **Signal strength** (RSSI) for each node
- **Last update** timestamp

### API Endpoint

Access `/api/data` for JSON:

```json
{
  "nodes": [
    {
      "device": "ESP32_Sensor_1",
      "temp": 22.3,
      "humidity": 45.2,
      "pressure": 1013.2,
      "rssi": -65,
      "lastUpdate": 5
    },
    ...
  ]
}
```

Use this for:

- Mobile apps
- Data logging scripts
- Integration with Home Assistant
- Cloud dashboards

---

## ⚡ Power Optimization

### Current Setup (Always On)

- Power consumption: ~160mA per node
- Runtime on 2000mAh battery: ~12 hours

### Optimized (Deep Sleep)

Add to sensor node loop():

```cpp
void loop() {
  // ... existing code ...
  
  // Go to deep sleep for 5 minutes
  esp_sleep_enable_timer_wakeup(5 * 60 * 1000000); // 5 min in microseconds
  esp_deep_sleep_start();
}
```

**New runtime**: 
- Sleep current: ~10µA
- Wake for 2 seconds every 5 minutes
- **Months of battery life** on 2000mAh!

---

## 🌐 Cloud Integration

### Option 1: ThingSpeak (Free, Easy)

In gateway code, add:

```cpp
#include <HTTPClient.h>

void uploadToThingSpeak() {
  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=YOUR_API_KEY";
  
  // Add fields for each node
  for (int i = 0; i < nodeCount && i < 8; i++) {
    url += "&field" + String(i*2+1) + "=" + String(nodes[i].temperature);
    url += "&field" + String(i*2+2) + "=" + String(nodes[i].humidity);
  }
  
  http.begin(url);
  int httpCode = http.GET();
  http.end();
  
  Serial.println("Uploaded to ThingSpeak: " + String(httpCode));
}

// Call every 15 seconds in loop()
```

**Get API key**: Sign up at thingspeak.com

---

### Option 2: MQTT (Advanced, Powerful)

Install `PubSubClient` library, then add:

```cpp
#include <PubSubClient.h>

WiFiClient espClient;
PubSubClient mqtt(espClient);

void setup() {
  // ... existing code ...
  
  mqtt.setServer("broker.hivemq.com", 1883);
  mqtt.connect("ESP32_Gateway");
}

void publishToMQTT() {
  for (int i = 0; i < nodeCount; i++) {
    String topic = "home/sensors/" + nodes[i].deviceName;
    String payload = "{\"temp\":" + String(nodes[i].temperature) + 
                     ",\"humidity\":" + String(nodes[i].humidity) + "}";
    mqtt.publish(topic.c_str(), payload.c_str());
  }
}
```

**Use with**:
- Home Assistant
- Node-RED
- AWS IoT Core
- Azure IoT Hub

---

## 🔧 Troubleshooting

### Nodes Not Detected

**Problem**: Gateway doesn't see sensor nodes

**Solutions**:

1. Ensure all nodes are powered on
2. Check BLE UUID matches in both files
3. Reduce distance (BLE range: ~10m indoors)
4. Restart gateway after nodes are running
5. Check Serial Monitor for "Found sensor:" messages

---

### WiFi Not Connecting

**Problem**: Gateway stuck at "Connecting to WiFi"

**Solutions**:

1. Double-check SSID and password (case-sensitive!)
2. Ensure 2.4GHz WiFi (ESP32 doesn't support 5GHz)
3. Move closer to router
4. Check router isn't blocking new devices
5. Try different ESP32 board if defective

---

### Slow Scanning

**Problem**: Takes minutes to find all nodes

**Solutions**:

1. Increase scan interval in gateway code:

   ```cpp
   pBLEScan->setInterval(1349);
   pBLEScan->setWindow(449);
   ```

2. Set active scanning: `pBLEScan->setActiveScan(true);`
3. Reduce scan duration: `pBLEScan->start(3, false);` (3 seconds)

---

### Data Not Updating

**Problem**: Old data shown, "OFFLINE" status

**Solutions**:

1. Check sensor node Serial Monitor for errors
2. Verify BME280 wiring (I2C connections)
3. Ensure unique device names (no duplicates)
4. Power cycle both gateway and nodes
5. Check battery voltage if battery-powered (<3.3V = dead)

---

## 🚀 Enhancements

### 1. SD Card Logging

Add to gateway:

```cpp
#include <SD.h>

void setup() {
  SD.begin(5); // CS pin
  File file = SD.open("/log.txt", FILE_APPEND);
  // ... log data
}
```

---

### 2. Email Alerts

Send email when temperature exceeds threshold:

```cpp
#include <ESP_Mail_Client.h>

if (nodes[i].temperature > 30.0) {
  sendEmail("Temperature Alert!", "Node " + nodes[i].deviceName + " is too hot!");
}
```

---

### 3. Mobile App

Use **Blynk** or **MIT App Inventor**:

- Display data on phone
- Push notifications for alerts
- Control nodes remotely

---

### 4. Add More Sensors

Each node can support multiple sensors:

- **Light sensor** (BH1750): Detect day/night
- **CO2 sensor** (MH-Z19): Air quality monitoring
- **PIR sensor**: Motion detection
- **Soil moisture**: For plant monitoring

---

### 5. Two-Way Control

Allow gateway to send commands to nodes:

- Turn on/off LEDs
- Adjust sampling rate
- Trigger alarms
- Request immediate data

Implement BLE write characteristic on sensor nodes.

---

## 📈 Scalability

### Current: 10 Nodes Max

- Limited by array size in gateway code
- BLE range: ~10 meters indoors

### Scale to 50+ Nodes

1. **Use multiple gateways** in different rooms
2. **Mesh routing**: Nodes relay data through each other
3. **LoRa instead of BLE** for longer range (1-10km!)
4. **ESP-NOW**: Faster, more efficient than BLE

---

### Industrial Deployment

For warehouses, factories, greenhouses:

1. **Power**: Solar panels + LiPo batteries
2. **Housing**: Waterproof enclosures (IP65+)
3. **Antennas**: External for better range
4. **Redundancy**: Multiple gateways for reliability
5. **Cloud**: Real-time dashboards, historical data, ML alerts

---

## 🎓 What You Learned

- ✅ **BLE GATT** architecture (server/client)
- ✅ **Mesh networking** fundamentals
- ✅ **Data aggregation** from multiple sources
- ✅ **Power optimization** (deep sleep, BLE efficiency)
- ✅ **Web dashboards** for visualization
- ✅ **API design** (JSON endpoints)
- ✅ **Cloud integration** (ThingSpeak, MQTT)
- ✅ **Real-world IoT** system design

---

## 🎯 Next Projects

**Similar difficulty**:
- Weather station network (outdoor)
- Home automation system (lights, fans, sensors)
- Smart greenhouse controller

**More advanced**:
- LoRa mesh network (10km range!)
- Computer vision with ESP32-CAM
- Edge ML for anomaly detection
- Industrial SCADA system

---

## 💡 Real-World Applications

1. **Smart Home**: Room-by-room temperature/humidity monitoring
2. **Warehouse**: Track conditions across storage zones
3. **Agriculture**: Greenhouse climate control
4. **Office**: HVAC optimization (save energy bills)
5. **Server Room**: Early warning for overheating
6. **Museums**: Protect artifacts (humidity control)
7. **Laboratories**: Compliance monitoring (FDA, ISO standards)

---

## 📚 Resources

- [ESP32 BLE Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/bluetooth/index.html)
- [GATT Specifications](https://www.bluetooth.com/specifications/gatt/)
- [BME280 Datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf)
- [ThingSpeak Docs](https://www.mathworks.com/help/thingspeak/)
- [MQTT Essentials](https://www.hivemq.com/mqtt-essentials/)

---

**Happy building! 🚀** If you build this project, share your setup!
