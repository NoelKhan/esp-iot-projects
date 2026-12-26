/**
 * GPS Tracker with Web Mapping
 * NEO-6M/NEO-7M GPS module
 * Real-time location on Google Maps
 */

#include <Arduino.h>
#include <TinyGPSPlus.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
  #include <SPIFFS.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
  #include <LittleFS.h>
  #define SPIFFS LittleFS
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <atomic>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Login for the web page. The page refuses everything until you set your own password (8 characters or more)
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";

// GPS module (UART)
#define GPS_RX 16
#define GPS_TX 17
#define GPS_BAUD 9600

// Speed/distance settings
#define SPEED_THRESHOLD 1.0     // km/h to detect movement
#define LOG_INTERVAL 5000       // ms between location logs
#define GPS_TIMEOUT 5000        // ms without a new position until the signal counts as lost

// ============ GLOBALS ============
AsyncWebServer server(80);
HardwareSerial gpsSerial(1);
TinyGPSPlus gps;

struct Location {
  double lat;
  double lng;
  double altitude;
  float speed;
  float course;
  uint8_t satellites;
  unsigned long timestamp;
};

#define MAX_TRACK_POINTS 500
Location trackPoints[MAX_TRACK_POINTS];
int trackIndex = 0;
int trackCount = 0;
std::atomic<bool> clearRequested(false);  // The web page asks, loop() clears the track

Location currentLocation;
bool gpsFixed = false;
unsigned long lastLogTime = 0;

// Trip statistics
float totalDistance = 0;
float maxSpeed = 0;
float minAltitude = 99999;
float maxAltitude = -99999;
unsigned long tripStartTime = 0;

// ============ LOGIN ============
// Returns 0 if the request may go on, otherwise the HTTP code to refuse it with.
// A request that changes something also needs the X-Web-UI header. Another website cannot add it, so it cannot use a
// login that the browser remembers.
int whyRefused(AsyncWebServerRequest *request) {
  if (strcmp(WEB_PASSWORD, "changeme") == 0 || strlen(WEB_PASSWORD) < 8) return 403;
  if (!request->authenticate(WEB_USER, WEB_PASSWORD)) return 401;
  if (request->method() != HTTP_GET && !request->hasHeader("X-Web-UI")) return 403;
  return 0;
}

// Runs before every page.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}

// ============ GPS FUNCTIONS ============
// Prototypes (Arduino generates these for .ino sketches)
void updateGPS();
void logPosition();
String getCardinalDirection(float course);

void updateGPS() {
  while (gpsSerial.available() > 0) {
    char c = gpsSerial.read();
    gps.encode(c);
    
    // Print raw NMEA for debugging
    // Serial.write(c);
  }
  
  if (gps.location.isUpdated()) {
    currentLocation.lat = gps.location.lat();
    currentLocation.lng = gps.location.lng();
    currentLocation.altitude = gps.altitude.meters();
    currentLocation.speed = gps.speed.kmph();
    currentLocation.course = gps.course.deg();
    currentLocation.satellites = gps.satellites.value();
    currentLocation.timestamp = millis();
    
    if (gps.location.isValid()) {
      // Update statistics
      if (currentLocation.speed > maxSpeed) {
        maxSpeed = currentLocation.speed;
      }
      
      if (currentLocation.altitude < minAltitude) {
        minAltitude = currentLocation.altitude;
      }
      
      if (currentLocation.altitude > maxAltitude) {
        maxAltitude = currentLocation.altitude;
      }
      
      // Log position if moving
      if (millis() - lastLogTime > LOG_INTERVAL && currentLocation.speed > SPEED_THRESHOLD) {
        logPosition();
        lastLogTime = millis();
      }
    }
  }
  
  // The library keeps the last position after the signal is lost, so look at its age too
  gpsFixed = gps.location.isValid() && gps.location.age() < GPS_TIMEOUT;
}

void logPosition() {
  // Calculate distance from last point
  if (trackCount > 0) {
    Location& last = trackPoints[(trackIndex - 1 + MAX_TRACK_POINTS) % MAX_TRACK_POINTS];
    float dist = TinyGPSPlus::distanceBetween(
      last.lat, last.lng,
      currentLocation.lat, currentLocation.lng
    ) / 1000.0;  // Convert to km
    
    totalDistance += dist;
  }
  
  // Store position
  trackPoints[trackIndex] = currentLocation;
  trackIndex = (trackIndex + 1) % MAX_TRACK_POINTS;
  
  if (trackCount < MAX_TRACK_POINTS) {
    trackCount++;
  }
  
  Serial.printf("📍 Logged: %.6f, %.6f (%.1f km/h)\n",
                currentLocation.lat, currentLocation.lng, currentLocation.speed);
}

String getCardinalDirection(float course) {
  const char* dirs[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  int index = (int)((course + 22.5) / 45.0) % 8;
  return String(dirs[index]);
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>GPS Tracker</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a1a; color: white; }
    #map { height: 60vh; width: 100%; }
    .info { padding: 20px; background: #2a2a2a; }
    .stat-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 15px; margin-top: 20px; }
    .stat { background: #3a3a3a; padding: 15px; border-radius: 8px; text-align: center; }
    .stat-value { font-size: 1.8em; font-weight: bold; color: #4CAF50; }
    .stat-label { font-size: 0.9em; color: #888; margin-top: 5px; }
    .status { padding: 10px 20px; border-radius: 20px; display: inline-block; margin: 10px 0; }
    .status.fixed { background: #4CAF50; }
    .status.searching { background: #ff9800; }
    button { padding: 12px 24px; background: #2196F3; color: white; border: none; border-radius: 8px; cursor: pointer; margin: 5px; }
    button:hover { background: #1976D2; }
    .controls { text-align: center; padding: 15px; }
  </style>
  <script src="https://maps.googleapis.com/maps/api/js?key=YOUR_API_KEY"></script>
</head>
<body>
  <div id="map"></div>
  <div class="info">
    <div style="text-align:center">
      <h2>📍 GPS Tracker</h2>
      <div id="status" class="status searching">🔍 Searching for satellites...</div>
    </div>
    
    <div class="stat-grid">
      <div class="stat">
        <div class="stat-value" id="lat">--</div>
        <div class="stat-label">Latitude</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="lng">--</div>
        <div class="stat-label">Longitude</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="speed">0</div>
        <div class="stat-label">Speed (km/h)</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="altitude">0</div>
        <div class="stat-label">Altitude (m)</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="satellites">0</div>
        <div class="stat-label">Satellites</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="course">--</div>
        <div class="stat-label">Direction</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="distance">0</div>
        <div class="stat-label">Distance (km)</div>
      </div>
      <div class="stat">
        <div class="stat-value" id="maxSpeed">0</div>
        <div class="stat-label">Max Speed</div>
      </div>
    </div>
    
    <div class="controls">
      <button onclick="centerMap()">📍 Center</button>
      <button onclick="clearTrack()">🗑️ Clear Track</button>
      <button onclick="downloadTrack()">💾 Download GPX</button>
    </div>
  </div>
  
  <script>
    const CHANGE={method:'POST',headers:{'X-Web-UI':'1'}};  // For requests that change something
    let map, marker, polyline;
    
    function initMap() {
      map = new google.maps.Map(document.getElementById('map'), {
        zoom: 15,
        center: {lat: 0, lng: 0},
        mapTypeId: 'roadmap'
      });
      
      marker = new google.maps.Marker({
        map: map,
        icon: {
          path: google.maps.SymbolPath.CIRCLE,
          scale: 8,
          fillColor: '#4CAF50',
          fillOpacity: 1,
          strokeColor: 'white',
          strokeWeight: 2
        }
      });
      
      polyline = new google.maps.Polyline({
        map: map,
        strokeColor: '#2196F3',
        strokeWeight: 3,
        strokeOpacity: 0.8
      });
    }
    
    function update() {
      fetch('/api/gps')
        .then(r => r.json())
        .then(d => {
          if (d.fixed) {
            document.getElementById('status').className = 'status fixed';
            document.getElementById('status').textContent = '✅ GPS Fixed';
            
            document.getElementById('lat').textContent = d.lat.toFixed(6);
            document.getElementById('lng').textContent = d.lng.toFixed(6);
            document.getElementById('speed').textContent = d.speed.toFixed(1);
            document.getElementById('altitude').textContent = d.altitude.toFixed(0);
            document.getElementById('satellites').textContent = d.satellites;
            document.getElementById('course').textContent = d.course;
            document.getElementById('distance').textContent = d.distance.toFixed(2);
            document.getElementById('maxSpeed').textContent = d.maxSpeed.toFixed(1);
            
            const pos = {lat: d.lat, lng: d.lng};
            marker.setPosition(pos);
            
            if (d.track.length > 0) {
              const path = d.track.map(p => ({lat: p.lat, lng: p.lng}));
              polyline.setPath(path);
            }
          } else {
            document.getElementById('status').className = 'status searching';
            document.getElementById('status').textContent = d.lat || d.lng ?
              '⚠️ No GPS signal, showing the last known position' : '🔍 Searching... (' + d.satellites + ' sats)';
          }
        });
    }
    
    function centerMap() {
      if (marker.getPosition()) {
        map.setCenter(marker.getPosition());
      }
    }
    
    function clearTrack() {
      if (confirm('Clear track history?')) {
        fetch('/api/clear', CHANGE).then(() => update());
      }
    }
    
    function downloadTrack() {
      window.location.href = '/api/gpx';
    }
    
    initMap();
    setInterval(update, 1000);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📍 GPS Tracker");
  Serial.println("===============\n");
  
  // Initialize GPS
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.printf("✅ GPS initialized (RX:%d, TX:%d)\n", GPS_RX, GPS_TX);
  
  // Wi-Fi is only for the web page. It connects in the background, so the tracker also works on the road
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  tripStartTime = millis();
  
  // Web routes
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/gps", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    
    doc["fixed"] = gpsFixed;
    doc["lat"] = currentLocation.lat;
    doc["lng"] = currentLocation.lng;
    doc["altitude"] = currentLocation.altitude;
    doc["speed"] = currentLocation.speed;
    doc["course"] = getCardinalDirection(currentLocation.course);
    doc["satellites"] = currentLocation.satellites;
    doc["distance"] = totalDistance;
    doc["maxSpeed"] = maxSpeed;
    
    JsonArray trackArr = doc["track"].to<JsonArray>();
    for (int i = 0; i < trackCount; i++) {
      int idx = (trackIndex - trackCount + i + MAX_TRACK_POINTS) % MAX_TRACK_POINTS;
      JsonObject pt = trackArr.add<JsonObject>();
      pt["lat"] = trackPoints[idx].lat;
      pt["lng"] = trackPoints[idx].lng;
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/clear", HTTP_POST, [](AsyncWebServerRequest *request){
    clearRequested = true;
    request->send(202, "text/plain", "Clearing");
  });
  
  server.on("/api/gpx", HTTP_GET, [](AsyncWebServerRequest *request){
    String gpx = "<?xml version=\"1.0\"?>\n<gpx version=\"1.1\">\n<trk><trkseg>\n";
    
    for (int i = 0; i < trackCount; i++) {
      int idx = (trackIndex - trackCount + i + MAX_TRACK_POINTS) % MAX_TRACK_POINTS;
      gpx += "<trkpt lat=\"" + String(trackPoints[idx].lat, 6) + 
             "\" lon=\"" + String(trackPoints[idx].lng, 6) + "\">";
      gpx += "<ele>" + String(trackPoints[idx].altitude, 1) + "</ele>";
      gpx += "</trkpt>\n";
    }
    
    gpx += "</trkseg></trk>\n</gpx>";
    
    request->send(200, "application/gpx+xml", gpx);
  });
  
  server.begin();
  
  Serial.println("\n📡 Waiting for GPS fix...\n");
}

// ============ LOOP ============
void loop() {
  if (clearRequested) {
    clearRequested = false;
    trackIndex = 0;
    trackCount = 0;
    totalDistance = 0;
    maxSpeed = 0;
    tripStartTime = millis();
  }
  
  updateGPS();
  
  // Say where the web page is each time Wi-Fi connects
  static bool wasConnected = false;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  wasConnected = connected;
  
  // Status update every 5 seconds
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 5000) {
    if (gpsFixed) {
      Serial.printf("📍 %.6f, %.6f | %.1f km/h | %d sats | %.1f km\n",
                    currentLocation.lat, currentLocation.lng,
                    currentLocation.speed, currentLocation.satellites,
                    totalDistance);
    } else {
      Serial.printf("🔍 Searching for GPS... (%d satellites)\n", gps.satellites.value());
    }
    lastPrint = millis();
  }
  
  delay(10);
}

/*
 * WIRING:
 *   NEO-6M    ESP32
 *   ------    -----
 *   VCC    ── 3.3V or 5V
 *   GND    ── GND
 *   TX     ── GPIO16 (RX)
 *   RX     ── GPIO17 (TX)
 *   PPS    ── (optional pulse-per-second)
 * 
 * GPS MODULE INFO:
 * - NEO-6M: Popular, cheap, good for most uses
 * - NEO-7M: Better sensitivity
 * - NEO-8M: Faster fix, better accuracy
 * - Default baud rate: 9600
 * - Update rate: 1-10 Hz (configurable)
 * - Accuracy: 2.5m CEP
 * 
 * FIRST FIX TIME:
 * - Cold start: 26-30 seconds
 * - Warm start: 27 seconds
 * - Hot start: 1 second
 * 
 * IMPROVING GPS PERFORMANCE:
 * - Use external antenna for better signal
 * - Position with clear sky view
 * - Avoid indoor use
 * - Keep away from metal objects
 * - Wait for 4+ satellites
 * 
 * GOOGLE MAPS API:
 * - Replace YOUR_API_KEY with actual key
 * - Get free key from Google Cloud Console
 * - Enable Maps JavaScript API
 * 
 * APPLICATIONS:
 * - Vehicle tracking
 * - Asset tracking
 * - Hiking/biking logs
 * - Drone navigation
 * - Geofencing
 * - Fleet management
 * 
 * DATA FORMATS:
 * - GPX export for Google Earth, Strava
 * - KML for mapping applications
 * - GeoJSON for web apps
 */
