# GPS Tracker with ESP32

**Build real-time tracking system with web dashboard**

Track vehicles, pets, assets with GPS, LoRa, WiFi, or cellular connectivity!

---

## 📋 Project Overview

### What You'll Build

A complete GPS tracking system with:

- Real-time location tracking
- Web dashboard showing map
- Historical route playback
- Geofencing alerts (enter/exit zones)
- Multiple connectivity options (WiFi, LoRa, cellular)
- Battery-powered portable design

---

### Use Cases

**Personal**:
- Track your car
- Find lost pets (GPS collar)
- Monitor elderly family members
- Track kids' location
- Asset tracking (bikes, tools, luggage)

**Commercial** ($100-500 per tracker):
- Fleet management (delivery vehicles)
- Equipment rental tracking
- Cargo monitoring
- Wildlife tracking

---

## 🛒 Hardware Options

### Option 1: WiFi GPS Tracker (Cheapest)

**Components** ($30-40):
- ESP32 DevKit ($5)
- NEO-6M GPS module ($10-15)
- 18650 battery + holder ($10)
- TP4056 charging module ($2)
- Enclosure ($5)

**Pros**:
- Cheapest option
- Easy setup
- Works great in cities

**Cons**:
- Requires WiFi coverage
- Limited range (~100m from WiFi)

**Best for**: Home area tracking, vehicle in city

---

### Option 2: LoRa GPS Tracker (Long Range)

**Components** ($50-70):
- ESP32 with LoRa (TTGO T-Beam $30-40)
- Built-in GPS (u-blox NEO-6M)
- Built-in 18650 battery holder
- Built-in charging circuit
- LoRa gateway ($40 separate, or TTN free)

**Pros**:
- 2-10km range in city
- 15-40km range rural
- Low power (weeks on battery)
- No SIM card needed

**Cons**:
- Needs LoRa gateway
- Data rate limited (not for video/photos)

**Best for**: Rural tracking, wildlife, hiking

---

### Option 3: Cellular GPS Tracker (Best Coverage)

**Components** ($50-80):
- ESP32 ($5)
- NEO-6M GPS ($10-15)
- SIM800L GSM module ($8-12) or SIM7600 4G module ($20-30)
- 18650 battery + holder ($10)
- TP4056 charging ($2)
- SIM card ($5-10/month data plan)

**Pros**:
- Works anywhere with cell signal
- Reliable, proven technology
- Real-time updates

**Cons**:
- Monthly SIM cost ($5-10)
- Higher power consumption

**Best for**: Vehicle tracking, professional use

---

## 🔌 Hardware Setup (WiFi Version)

### Wiring Diagram

```
NEO-6M GPS Module → ESP32
---------------------------------
VCC (3.3V)         → 3.3V
GND                → GND
TX                 → GPIO 16 (RX2)
RX                 → GPIO 17 (TX2)

18650 Battery Holder → TP4056 Charger
---------------------------------
+ (positive)       → BAT+
- (negative)       → BAT-

TP4056 Charger → ESP32
---------------------------------
OUT+               → VIN (5V)
OUT-               → GND

Micro-USB → TP4056 IN+ / IN-
(for charging battery)
```

---

### GPS Module Details

**NEO-6M Specs**:
- Update rate: 1-10 Hz (1-10 positions/second)
- Accuracy: 2.5m (outdoor, clear sky)
- Cold start: 27s (first GPS lock)
- Warm start: 1s (subsequent locks)
- Power: 45 mA active
- Altitude: Up to 50,000m

**Antenna**: Ceramic patch (included), or add active antenna for better signal

---

## 💻 Code: Basic GPS Reader

```cpp
#include <TinyGPS++.h>
#include <HardwareSerial.h>

// GPS on Serial2 (GPIO 16 RX, GPIO 17 TX)
HardwareSerial GPS_Serial(2);
TinyGPSPlus gps;

void setup() {
  Serial.begin(115200);
  GPS_Serial.begin(9600, SERIAL_8N1, 16, 17);  // RX=16, TX=17
  
  Serial.println("GPS Tracker Starting...");
}

void loop() {
  // Read GPS data
  while (GPS_Serial.available() > 0) {
    gps.encode(GPS_Serial.read());
  }
  
  // Display location if valid
  if (gps.location.isUpdated()) {
    Serial.print("Lat: ");
    Serial.print(gps.location.lat(), 6);
    Serial.print(" Lng: ");
    Serial.print(gps.location.lng(), 6);
    Serial.print(" Alt: ");
    Serial.print(gps.altitude.meters());
    Serial.print("m Speed: ");
    Serial.print(gps.speed.kmph());
    Serial.print(" km/h Sats: ");
    Serial.println(gps.satellites.value());
  }
  
  delay(1000);
}
```

**Libraries needed**:
- TinyGPS++ (install from Library Manager)

---

## 🌐 Code: WiFi GPS Tracker with Web Server

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

HardwareSerial GPS_Serial(2);
TinyGPSPlus gps;
WebServer server(80);

// Current GPS data
float currentLat = 0.0;
float currentLng = 0.0;
float currentSpeed = 0.0;
int currentSats = 0;

void setup() {
  Serial.begin(115200);
  GPS_Serial.begin(9600, SERIAL_8N1, 16, 17);
  
  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Web server routes
  server.on("/", handleRoot);
  server.on("/location", handleLocation);
  server.begin();
  
  Serial.println("GPS Tracker Ready!");
}

void loop() {
  // Update GPS data
  while (GPS_Serial.available() > 0) {
    gps.encode(GPS_Serial.read());
  }
  
  if (gps.location.isUpdated()) {
    currentLat = gps.location.lat();
    currentLng = gps.location.lng();
    currentSpeed = gps.speed.kmph();
    currentSats = gps.satellites.value();
  }
  
  // Handle web requests
  server.handleClient();
}

// Web page with map
void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>GPS Tracker</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css" />
  <script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>
  <style>
    body { margin: 0; font-family: Arial, sans-serif; }
    #map { height: 100vh; width: 100%; }
    .info-box {
      position: absolute;
      top: 10px;
      right: 10px;
      background: white;
      padding: 15px;
      border-radius: 8px;
      box-shadow: 0 2px 10px rgba(0,0,0,0.2);
      z-index: 1000;
      min-width: 200px;
    }
    .info-box h3 { margin-top: 0; }
    .stat { margin: 8px 0; }
    .label { font-weight: bold; }
  </style>
</head>
<body>
  <div id="map"></div>
  <div class="info-box">
    <h3>📍 GPS Tracker</h3>
    <div class="stat"><span class="label">Latitude:</span> <span id="lat">--</span></div>
    <div class="stat"><span class="label">Longitude:</span> <span id="lng">--</span></div>
    <div class="stat"><span class="label">Speed:</span> <span id="speed">--</span> km/h</div>
    <div class="stat"><span class="label">Satellites:</span> <span id="sats">--</span></div>
    <div class="stat"><span class="label">Last Update:</span> <span id="time">--</span></div>
  </div>

  <script>
    // Initialize map
    var map = L.map('map').setView([0, 0], 15);
    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      maxZoom: 19,
      attribution: '© OpenStreetMap'
    }).addTo(map);
    
    // Marker for current location
    var marker = L.marker([0, 0]).addTo(map);
    var path = [];
    var polyline = L.polyline(path, {color: 'blue'}).addTo(map);
    
    // Update location every 2 seconds
    setInterval(updateLocation, 2000);
    
    function updateLocation() {
      fetch('/location')
        .then(response => response.json())
        .then(data => {
          if (data.lat != 0 && data.lng != 0) {
            // Update marker
            marker.setLatLng([data.lat, data.lng]);
            map.setView([data.lat, data.lng], 15);
            
            // Add to path
            path.push([data.lat, data.lng]);
            if (path.length > 100) path.shift();  // Keep last 100 points
            polyline.setLatLngs(path);
            
            // Update info box
            document.getElementById('lat').textContent = data.lat.toFixed(6);
            document.getElementById('lng').textContent = data.lng.toFixed(6);
            document.getElementById('speed').textContent = data.speed.toFixed(1);
            document.getElementById('sats').textContent = data.satellites;
            document.getElementById('time').textContent = new Date().toLocaleTimeString();
          }
        });
    }
  </script>
</body>
</html>
)rawliteral";
  
  server.send(200, "text/html", html);
}

// JSON API endpoint
void handleLocation() {
  String json = "{";
  json += "\"lat\":" + String(currentLat, 6) + ",";
  json += "\"lng\":" + String(currentLng, 6) + ",";
  json += "\"speed\":" + String(currentSpeed, 1) + ",";
  json += "\"satellites\":" + String(currentSats);
  json += "}";
  
  server.send(200, "application/json", json);
}
```

**Features**:
- Real-time map with OpenStreetMap
- Live location updates every 2 seconds
- Path trail (last 100 points)
- Speed, satellite count, lat/lng display
- Responsive design (mobile-friendly)

**To use**:

1. Upload code to ESP32
2. Open Serial Monitor to get IP address
3. Open browser to `http://192.168.x.x` (ESP32's IP)
4. See live tracking map!

---

## 📡 Advanced: LoRa GPS Tracker

### Hardware: TTGO T-Beam

**All-in-one board** ($30-40):
- ESP32
- LoRa radio (433/868/915 MHz)
- GPS (u-blox NEO-6M)
- 18650 battery holder
- Charging circuit
- OLED display (optional)

**Just add battery!**

---

### Code: LoRa GPS Sender

```cpp
#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <LoRa.h>

// LoRa pins for TTGO T-Beam
#define LORA_SCK 5
#define LORA_MISO 19
#define LORA_MOSI 27
#define LORA_CS 18
#define LORA_RST 23
#define LORA_IRQ 26

HardwareSerial GPS_Serial(1);
TinyGPSPlus gps;

void setup() {
  Serial.begin(115200);
  GPS_Serial.begin(9600, SERIAL_8N1, 34, 12);  // T-Beam GPS pins
  
  // Initialize LoRa
  LoRa.setPins(LORA_CS, LORA_RST, LORA_IRQ);
  if (!LoRa.begin(915E6)) {  // 915 MHz for North America
    Serial.println("LoRa init failed!");
    while (1);
  }
  
  LoRa.setSpreadingFactor(10);  // SF7-12 (higher = longer range, slower)
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  
  Serial.println("LoRa GPS Tracker Ready!");
}

void loop() {
  // Read GPS
  while (GPS_Serial.available() > 0) {
    gps.encode(GPS_Serial.read());
  }
  
  // Send location every 10 seconds
  if (gps.location.isUpdated()) {
    sendLocationLoRa();
    delay(10000);  // 10 second interval
  }
}

void sendLocationLoRa() {
  // Create packet: "LAT,LNG,SPEED,SATS"
  String packet = String(gps.location.lat(), 6) + "," +
                  String(gps.location.lng(), 6) + "," +
                  String(gps.speed.kmph(), 1) + "," +
                  String(gps.satellites.value());
  
  // Send via LoRa
  LoRa.beginPacket();
  LoRa.print(packet);
  LoRa.endPacket();
  
  Serial.println("Sent: " + packet);
}
```

---

### Code: LoRa GPS Receiver + Web Server

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <LoRa.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WebServer server(80);

// LoRa pins (adjust for your board)
#define LORA_SCK 5
#define LORA_MISO 19
#define LORA_MOSI 27
#define LORA_CS 18
#define LORA_RST 14
#define LORA_IRQ 26

// Received GPS data
float receivedLat = 0.0;
float receivedLng = 0.0;
float receivedSpeed = 0.0;
int receivedSats = 0;
unsigned long lastReceived = 0;

void setup() {
  Serial.begin(115200);
  
  // Connect WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected: " + WiFi.localIP().toString());
  
  // Initialize LoRa
  LoRa.setPins(LORA_CS, LORA_RST, LORA_IRQ);
  if (!LoRa.begin(915E6)) {
    Serial.println("LoRa init failed!");
    while (1);
  }
  LoRa.setSpreadingFactor(10);
  
  // Web server
  server.on("/", handleRoot);
  server.on("/location", handleLocation);
  server.begin();
  
  Serial.println("LoRa GPS Gateway Ready!");
}

void loop() {
  // Check for LoRa packets
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String received = "";
    while (LoRa.available()) {
      received += (char)LoRa.read();
    }
    parseGPSData(received);
    lastReceived = millis();
  }
  
  server.handleClient();
}

void parseGPSData(String data) {
  // Parse "LAT,LNG,SPEED,SATS"
  int comma1 = data.indexOf(',');
  int comma2 = data.indexOf(',', comma1 + 1);
  int comma3 = data.indexOf(',', comma2 + 1);
  
  receivedLat = data.substring(0, comma1).toFloat();
  receivedLng = data.substring(comma1 + 1, comma2).toFloat();
  receivedSpeed = data.substring(comma2 + 1, comma3).toFloat();
  receivedSats = data.substring(comma3 + 1).toInt();
  
  Serial.println("Received GPS: " + data);
}

void handleRoot() {
  // Same HTML as WiFi version above
  server.send(200, "text/html", html);
}

void handleLocation() {
  String json = "{";
  json += "\"lat\":" + String(receivedLat, 6) + ",";
  json += "\"lng\":" + String(receivedLng, 6) + ",";
  json += "\"speed\":" + String(receivedSpeed, 1) + ",";
  json += "\"satellites\":" + String(receivedSats) + ",";
  json += "\"lastUpdate\":" + String((millis() - lastReceived) / 1000);  // Seconds ago
  json += "}";
  
  server.send(200, "application/json", json);
}
```

**Range**: 2-10 km urban, 15-40 km rural

---

## 🔋 Battery Life Optimization

### Power Consumption

**Active Mode**:
- ESP32 WiFi: 160-240 mA
- ESP32 LoRa TX: 120 mA
- GPS active: 45 mA
- **Total**: 205-285 mA

**Deep Sleep Mode**:
- ESP32 deep sleep: 10 µA
- GPS backup mode: 7 mA
- **Total**: ~7 mA

---

### Battery Life Calculations

**Continuous tracking** (no sleep):
- 3000 mAh battery / 250 mA = 12 hours

**Sleep between updates** (update every 5 minutes):
- Active: 30s @ 250mA = 2.08 mAh
- Sleep: 270s @ 7mA = 6.3 mAh
- Per cycle: 8.38 mAh
- Cycles/day: 288 (every 5 min)
- Daily: 2,413 mAh
- **Battery life**: 30 hours (~1.25 days)

**Aggressive sleep** (update every 15 minutes):
- **Battery life**: 2-3 days

---

### Deep Sleep Code

```cpp
#define uS_TO_S_FACTOR 1000000ULL
#define TIME_TO_SLEEP 300  // 5 minutes (300 seconds)

void goToSleep() {
  Serial.println("Going to sleep for 5 minutes...");
  
  // Configure wakeup
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  
  // Enter deep sleep
  esp_deep_sleep_start();
}

void loop() {
  // Get GPS fix
  if (gps.location.isUpdated()) {
    sendLocationLoRa();  // or sendToServer()
    delay(1000);
    goToSleep();  // Sleep after sending
  }
}
```

---

## 🗺️ Cloud Integration

### Send to ThingSpeak (Free)

```cpp
#include <HTTPClient.h>

const char* thingspeakAPI = "YOUR_API_KEY";

void sendToThingSpeak(float lat, float lng, float speed) {
  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=" + 
               String(thingspeakAPI) + 
               "&field1=" + String(lat, 6) +
               "&field2=" + String(lng, 6) +
               "&field3=" + String(speed, 1);
  
  http.begin(url);
  int httpCode = http.GET();
  http.end();
  
  Serial.println("Sent to ThingSpeak: " + String(httpCode));
}
```

**ThingSpeak** provides:
- Free cloud storage
- Charts/graphs
- MATLAB analytics
- Public/private channels

---

### Send to Firebase (Real-time)

```cpp
#include <Firebase_ESP_Client.h>

FirebaseData firebaseData;
FirebaseAuth auth;
FirebaseConfig config;

void sendToFirebase(float lat, float lng, float speed) {
  if (Firebase.ready()) {
    String path = "/gps_tracker/" + String(millis());
    
    FirebaseJson json;
    json.set("lat", lat);
    json.set("lng", lng);
    json.set("speed", speed);
    json.set("timestamp", millis());
    
    Firebase.RTDB.setJSON(&firebaseData, path.c_str(), &json);
  }
}
```

**Firebase** provides:
- Real-time database
- Automatic sync across devices
- Mobile app integration
- Free tier: 1 GB storage, 10 GB/month transfer

---

## 📍 Geofencing (Alert on Enter/Exit Zone)

```cpp
// Define geofence (circular area)
float geofenceLat = 37.7749;  // San Francisco
float geofenceLng = -122.4194;
float geofenceRadius = 1000;  // 1000 meters

bool insideGeofence = false;

void checkGeofence(float lat, float lng) {
  // Calculate distance using Haversine formula
  float distance = TinyGPSPlus::distanceBetween(
    lat, lng,
    geofenceLat, geofenceLng
  );
  
  if (distance <= geofenceRadius && !insideGeofence) {
    // Just entered geofence
    insideGeofence = true;
    sendAlert("Entered geofence!");
  } 
  else if (distance > geofenceRadius && insideGeofence) {
    // Just exited geofence
    insideGeofence = false;
    sendAlert("Exited geofence!");
  }
}

void sendAlert(String message) {
  // Send via Telegram, email, SMS, etc.
  Serial.println("ALERT: " + message);
}
```

---

## 📱 Mobile App Integration

### Blynk App (Easiest)

**Steps**:

1. Download Blynk app (iOS/Android)
2. Create project, get Auth Token
3. Add Map widget
4. Add Value displays (lat, lng, speed)

**Code**:

```cpp
#include <BlynkSimpleEsp32.h>

char auth[] = "YOUR_BLYNK_AUTH_TOKEN";

WidgetMap myMap(V0);  // Virtual pin 0 for map

void setup() {
  Blynk.begin(auth, ssid, password);
}

void loop() {
  Blynk.run();
  
  if (gps.location.isUpdated()) {
    float lat = gps.location.lat();
    float lng = gps.location.lng();
    
    // Update map
    myMap.location(0, lat, lng, "GPS Tracker");
    
    // Update values
    Blynk.virtualWrite(V1, lat);
    Blynk.virtualWrite(V2, lng);
    Blynk.virtualWrite(V3, gps.speed.kmph());
  }
}
```

---

## 🛡️ Security Features

### Anti-Theft Alert

```cpp
// Detect rapid speed (vehicle being moved)
float previousSpeed = 0;

void loop() {
  if (gps.speed.kmph() > 5 && previousSpeed < 1) {
    // Vehicle just started moving!
    sendAlert("Vehicle is moving! Potential theft.");
  }
  previousSpeed = gps.speed.kmph();
}
```

---

### Tamper Detection

```cpp
// Use vibration sensor or tilt switch
#define TAMPER_PIN 13

void setup() {
  pinMode(TAMPER_PIN, INPUT_PULLUP);
  attachInterrupt(TAMPER_PIN, tamperDetected, FALLING);
}

void tamperDetected() {
  sendAlert("Tamper detected! Tracker may be compromised.");
}
```

---

## 💰 Commercialization

### Build Custom GPS Trackers ($100-500/unit)

**Fleet Management** ($300-500/tracker):
- For delivery companies, taxis, logistics
- Real-time vehicle location
- Route optimization
- Driver behavior monitoring
- Maintenance alerts

**Pet Tracker** ($80-150):
- GPS collar for dogs/cats
- Geofencing (alert if pet leaves yard)
- Activity tracking (steps, calories)
- Waterproof enclosure

**Asset Tracker** ($100-200):
- Track expensive equipment (construction, rentals)
- Theft recovery
- Usage monitoring

---

### Monthly Subscription Model

**Offer tracking as service**:
- Hardware: Sell at cost or slight profit ($50-100)
- Software: Monthly subscription ($5-15/month/device)
- Features: Cloud storage, mobile app, geofencing, alerts

**Revenue potential**:
- 50 clients × $10/month = $500/month recurring
- 200 clients × $10/month = $2,000/month recurring
- Scale to 1,000+ clients = $10,000+/month 🤑

---

## 🎯 Practice Projects

**Week 1**: Basic GPS Reader
- Get GPS module working
- Display lat/lng on Serial Monitor
- Calculate distance traveled

**Week 2**: WiFi Web Tracker
- Add WiFi connectivity
- Create web server with map
- Real-time updates

**Week 3**: LoRa Long-Range Tracker
- Build with TTGO T-Beam
- Achieve 2km+ range
- Test battery life

**Week 4**: Cloud Integration
- Send data to ThingSpeak or Firebase
- Create dashboard
- Historical route playback

---

## 📚 Resources

**Libraries**:
- TinyGPS++ (GPS parsing)
- LoRa (RadioHead or LoRa library)
- Firebase ESP Client
- Blynk

**Maps**:
- OpenStreetMap (free)
- Google Maps API (paid, $200 free credit/month)
- Mapbox (generous free tier)

---

**🌍 Track anything, anywhere!** 📍
