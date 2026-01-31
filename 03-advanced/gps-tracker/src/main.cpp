/**
 * GPS Tracker with Web Dashboard
 * Reads GPS data and displays location on a map
 * Can send location via MQTT or HTTP
 */

#include <Arduino.h>
#include <TinyGPSPlus.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
  #define GPS_SERIAL Serial2
  #define GPS_RX 16
  #define GPS_TX 17
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
  #include <SoftwareSerial.h>
  #define GPS_RX 4   // D2
  #define GPS_TX 5   // D1
  SoftwareSerial gpsSerial(GPS_RX, GPS_TX);
  #define GPS_SERIAL gpsSerial
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define GPS_BAUD 9600

// ============ GLOBALS ============
TinyGPSPlus gps;
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// GPS Data
struct GPSData {
  double latitude;
  double longitude;
  double altitude;
  double speed;        // km/h
  double course;       // degrees
  int satellites;
  bool valid;
  String date;
  String time;
} currentGPS;

// Track history
#define TRACK_HISTORY 100
double trackLat[TRACK_HISTORY];
double trackLng[TRACK_HISTORY];
int trackIndex = 0;
int trackCount = 0;

// ============ WEB PAGE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>GPS Tracker</title>
  <link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"/>
  <script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; }
    #map { height: 60vh; width: 100%; }
    .info-panel { padding: 15px; display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 10px; }
    .info-box { background: #16213e; padding: 15px; border-radius: 8px; text-align: center; }
    .info-box .value { font-size: 1.5em; font-weight: bold; color: #00d9ff; }
    .info-box .label { font-size: 0.8em; color: #888; margin-top: 5px; }
    .status { padding: 10px; text-align: center; }
    .status.valid { background: #00ff8833; color: #00ff88; }
    .status.invalid { background: #ff444433; color: #ff4444; }
    h1 { padding: 15px; background: #16213e; text-align: center; }
  </style>
</head>
<body>
  <h1>🛰️ GPS Tracker</h1>
  <div id="status" class="status invalid">Waiting for GPS fix...</div>
  <div id="map"></div>
  <div class="info-panel">
    <div class="info-box">
      <div class="value" id="lat">--</div>
      <div class="label">Latitude</div>
    </div>
    <div class="info-box">
      <div class="value" id="lng">--</div>
      <div class="label">Longitude</div>
    </div>
    <div class="info-box">
      <div class="value" id="alt">--</div>
      <div class="label">Altitude (m)</div>
    </div>
    <div class="info-box">
      <div class="value" id="speed">--</div>
      <div class="label">Speed (km/h)</div>
    </div>
    <div class="info-box">
      <div class="value" id="sats">--</div>
      <div class="label">Satellites</div>
    </div>
    <div class="info-box">
      <div class="value" id="time">--</div>
      <div class="label">UTC Time</div>
    </div>
  </div>
  
  <script>
    // Initialize map
    var map = L.map('map').setView([0, 0], 2);
    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      attribution: '© OpenStreetMap'
    }).addTo(map);
    
    var marker = null;
    var track = L.polyline([], {color: '#00d9ff', weight: 3}).addTo(map);
    var trackPoints = [];
    
    // WebSocket connection
    var ws = new WebSocket('ws://' + window.location.hostname + '/ws');
    
    ws.onmessage = function(event) {
      var data = JSON.parse(event.data);
      
      // Update status
      var status = document.getElementById('status');
      if (data.valid) {
        status.className = 'status valid';
        status.textContent = '🟢 GPS Fix Acquired - ' + data.satellites + ' satellites';
      } else {
        status.className = 'status invalid';
        status.textContent = '🔴 Searching for satellites...';
      }
      
      // Update info boxes
      document.getElementById('lat').textContent = data.latitude.toFixed(6);
      document.getElementById('lng').textContent = data.longitude.toFixed(6);
      document.getElementById('alt').textContent = data.altitude.toFixed(1);
      document.getElementById('speed').textContent = data.speed.toFixed(1);
      document.getElementById('sats').textContent = data.satellites;
      document.getElementById('time').textContent = data.time;
      
      // Update map
      if (data.valid && data.latitude !== 0) {
        var latlng = [data.latitude, data.longitude];
        
        if (marker === null) {
          marker = L.marker(latlng).addTo(map);
          map.setView(latlng, 15);
        } else {
          marker.setLatLng(latlng);
        }
        
        // Add to track
        trackPoints.push(latlng);
        if (trackPoints.length > 500) trackPoints.shift();
        track.setLatLngs(trackPoints);
      }
    };
    
    ws.onclose = function() {
      setTimeout(function() {
        window.location.reload();
      }, 3000);
    };
  </script>
</body>
</html>
)rawliteral";

// ============ WEBSOCKET ============
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, 
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("WebSocket client #%u connected\n", client->id());
  }
}

void broadcastGPSData() {
  JsonDocument doc;
  doc["valid"] = currentGPS.valid;
  doc["latitude"] = currentGPS.latitude;
  doc["longitude"] = currentGPS.longitude;
  doc["altitude"] = currentGPS.altitude;
  doc["speed"] = currentGPS.speed;
  doc["course"] = currentGPS.course;
  doc["satellites"] = currentGPS.satellites;
  doc["date"] = currentGPS.date;
  doc["time"] = currentGPS.time;
  
  String payload;
  serializeJson(doc, payload);
  ws.textAll(payload);
}

// ============ GPS FUNCTIONS ============
void processGPS() {
  while (GPS_SERIAL.available() > 0) {
    if (gps.encode(GPS_SERIAL.read())) {
      // Update GPS data
      currentGPS.valid = gps.location.isValid();
      
      if (gps.location.isValid()) {
        currentGPS.latitude = gps.location.lat();
        currentGPS.longitude = gps.location.lng();
        
        // Store in track history
        trackLat[trackIndex] = currentGPS.latitude;
        trackLng[trackIndex] = currentGPS.longitude;
        trackIndex = (trackIndex + 1) % TRACK_HISTORY;
        if (trackCount < TRACK_HISTORY) trackCount++;
      }
      
      if (gps.altitude.isValid()) {
        currentGPS.altitude = gps.altitude.meters();
      }
      
      if (gps.speed.isValid()) {
        currentGPS.speed = gps.speed.kmph();
      }
      
      if (gps.course.isValid()) {
        currentGPS.course = gps.course.deg();
      }
      
      currentGPS.satellites = gps.satellites.value();
      
      if (gps.date.isValid()) {
        char buf[12];
        sprintf(buf, "%04d-%02d-%02d", gps.date.year(), gps.date.month(), gps.date.day());
        currentGPS.date = String(buf);
      }
      
      if (gps.time.isValid()) {
        char buf[10];
        sprintf(buf, "%02d:%02d:%02d", gps.time.hour(), gps.time.minute(), gps.time.second());
        currentGPS.time = String(buf);
      }
    }
  }
}

void printGPSInfo() {
  Serial.println("\n📍 GPS Status:");
  Serial.printf("   Valid: %s\n", currentGPS.valid ? "Yes" : "No");
  Serial.printf("   Satellites: %d\n", currentGPS.satellites);
  
  if (currentGPS.valid) {
    Serial.printf("   Location: %.6f, %.6f\n", currentGPS.latitude, currentGPS.longitude);
    Serial.printf("   Altitude: %.1f m\n", currentGPS.altitude);
    Serial.printf("   Speed: %.1f km/h\n", currentGPS.speed);
    Serial.printf("   Course: %.1f°\n", currentGPS.course);
  }
  
  Serial.printf("   Date/Time: %s %s UTC\n", currentGPS.date.c_str(), currentGPS.time.c_str());
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🛰️ GPS Tracker");
  Serial.println("==============\n");
  
  // Initialize GPS Serial
  #ifdef ESP32
    GPS_SERIAL.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  #else
    GPS_SERIAL.begin(GPS_BAUD);
  #endif
  
  Serial.println("✅ GPS Serial initialized");
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup WebSocket
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  // Serve web page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  // API endpoint for current position
  server.on("/api/position", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["valid"] = currentGPS.valid;
    doc["latitude"] = currentGPS.latitude;
    doc["longitude"] = currentGPS.longitude;
    doc["altitude"] = currentGPS.altitude;
    doc["speed"] = currentGPS.speed;
    doc["satellites"] = currentGPS.satellites;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();
  Serial.println("✅ Web server started");
  Serial.println("\n📱 Open http://" + WiFi.localIP().toString() + " in browser\n");
}

// ============ LOOP ============
void loop() {
  processGPS();
  
  // Broadcast GPS data to WebSocket clients
  static unsigned long lastBroadcast = 0;
  if (millis() - lastBroadcast > 1000) {
    lastBroadcast = millis();
    ws.cleanupClients();
    broadcastGPSData();
  }
  
  // Print GPS info to Serial
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 5000) {
    lastPrint = millis();
    printGPSInfo();
  }
}
