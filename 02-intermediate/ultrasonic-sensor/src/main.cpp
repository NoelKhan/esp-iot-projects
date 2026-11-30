/**
 * Ultrasonic Distance Sensor (HC-SR04)
 * Distance measurement with web dashboard
 * Includes averaging and alerts
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// HC-SR04 pins
#define TRIG_PIN 5
#define ECHO_PIN 18

// Settings
#define MAX_DISTANCE 400     // cm - max reliable distance
#define MEASUREMENT_TIMEOUT 30000  // microseconds
#define AVERAGE_SAMPLES 5

// Alerts
#define ALERT_DISTANCE 50    // cm - trigger alert if closer
#define BUZZER_PIN 4         // Optional buzzer

// ============ GLOBALS ============
AsyncWebServer server(80);

float currentDistance = 0;
float minDistance = 9999;
float maxDistance = 0;
float avgDistance = 0;

float distanceBuffer[AVERAGE_SAMPLES];
int bufferIndex = 0;

bool alertActive = false;

// ============ DISTANCE MEASUREMENT ============
float measureDistance() {
  // Send trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  // Measure echo duration
  long duration = pulseIn(ECHO_PIN, HIGH, MEASUREMENT_TIMEOUT);
  
  if (duration == 0) {
    return -1;  // Timeout - no echo received
  }
  
  // Calculate distance (speed of sound = 343 m/s = 0.0343 cm/µs)
  // Distance = (duration * 0.0343) / 2
  float distance = duration * 0.0343 / 2;
  
  if (distance > MAX_DISTANCE) {
    return -1;  // Out of range
  }
  
  return distance;
}

float getAverageDistance() {
  // Add to buffer
  float reading = measureDistance();
  
  if (reading > 0) {
    distanceBuffer[bufferIndex] = reading;
    bufferIndex = (bufferIndex + 1) % AVERAGE_SAMPLES;
  }
  
  // Calculate average
  float sum = 0;
  int validReadings = 0;
  
  for (int i = 0; i < AVERAGE_SAMPLES; i++) {
    if (distanceBuffer[i] > 0) {
      sum += distanceBuffer[i];
      validReadings++;
    }
  }
  
  if (validReadings > 0) {
    return sum / validReadings;
  }
  
  return -1;
}

void updateStats(float distance) {
  if (distance <= 0) return;
  
  currentDistance = distance;
  
  if (distance < minDistance) minDistance = distance;
  if (distance > maxDistance) maxDistance = distance;
  
  // Running average
  avgDistance = (avgDistance * 0.9) + (distance * 0.1);
  
  // Check alert
  if (distance < ALERT_DISTANCE && !alertActive) {
    alertActive = true;
    Serial.printf("⚠️ ALERT: Object at %.1f cm!\n", distance);
    #ifdef BUZZER_PIN
      tone(BUZZER_PIN, 2000, 200);
    #endif
  } else if (distance >= ALERT_DISTANCE) {
    alertActive = false;
  }
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Distance Sensor</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #9b59b6 0%, #8e44ad 100%); padding: 20px; text-align: center; }
    .container { max-width: 500px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .big-number { font-size: 4em; font-weight: bold; color: #9b59b6; text-align: center; }
    .unit { font-size: 0.4em; color: #888; }
    .label { text-align: center; color: #888; margin-top: 5px; }
    .bar-container { background: #0f0f1a; height: 30px; border-radius: 15px; margin: 20px 0; overflow: hidden; position: relative; }
    .bar { height: 100%; background: linear-gradient(90deg, #27ae60, #f39c12, #e74c3c); transition: width 0.3s; }
    .bar-label { position: absolute; right: 10px; top: 5px; font-size: 0.9em; }
    .stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.5em; font-weight: bold; }
    .stat-label { color: #666; font-size: 0.8em; }
    .alert { background: #e74c3c; padding: 15px; border-radius: 10px; text-align: center; display: none; }
    .alert.active { display: block; animation: pulse 1s infinite; }
    @keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: 0.7; } }
  </style>
</head>
<body>
  <div class="header">
    <h1>📏 Distance Sensor</h1>
  </div>
  <div class="container">
    <div class="alert" id="alert">⚠️ OBJECT DETECTED!</div>
    
    <div class="card">
      <div class="big-number"><span id="distance">--</span><span class="unit"> cm</span></div>
      <div class="label">Current Distance</div>
      
      <div class="bar-container">
        <div class="bar" id="bar" style="width: 0%"></div>
        <span class="bar-label" id="barLabel">0%</span>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📊 Statistics</h3>
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value" style="color:#27ae60"><span id="min">--</span></div>
          <div class="stat-label">Min (cm)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" style="color:#3498db"><span id="avg">--</span></div>
          <div class="stat-label">Average</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" style="color:#e74c3c"><span id="max">--</span></div>
          <div class="stat-label">Max (cm)</div>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h3>⚙️ Settings</h3>
      <p style="color:#888; margin-top:10px">
        Alert threshold: <span id="threshold">50</span> cm<br>
        Max range: 400 cm
      </p>
    </div>
  </div>
  
  <script>
    function update() {
      fetch('/api/data')
        .then(r => r.json())
        .then(d => {
          document.getElementById('distance').textContent = d.distance.toFixed(1);
          document.getElementById('min').textContent = d.min.toFixed(1);
          document.getElementById('max').textContent = d.max.toFixed(1);
          document.getElementById('avg').textContent = d.avg.toFixed(1);
          
          const pct = Math.min(100, (d.distance / 400) * 100);
          document.getElementById('bar').style.width = pct + '%';
          document.getElementById('barLabel').textContent = Math.round(pct) + '%';
          
          document.getElementById('alert').className = d.alert ? 'alert active' : 'alert';
        });
    }
    
    setInterval(update, 200);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📏 Ultrasonic Distance Sensor");
  Serial.println("=============================\n");
  
  // Initialize pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  #ifdef BUZZER_PIN
    pinMode(BUZZER_PIN, OUTPUT);
  #endif
  
  // Initialize buffer
  for (int i = 0; i < AVERAGE_SAMPLES; i++) {
    distanceBuffer[i] = 0;
  }
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/data", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{";
    json += "\"distance\":" + String(currentDistance, 1) + ",";
    json += "\"min\":" + String(minDistance, 1) + ",";
    json += "\"max\":" + String(maxDistance, 1) + ",";
    json += "\"avg\":" + String(avgDistance, 1) + ",";
    json += "\"alert\":" + String(alertActive ? "true" : "false");
    json += "}";
    request->send(200, "application/json", json);
  });
  
  server.on("/api/reset", HTTP_GET, [](AsyncWebServerRequest *request){
    minDistance = 9999;
    maxDistance = 0;
    avgDistance = 0;
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📏 Measuring distance...\n");
}

// ============ LOOP ============
void loop() {
  static unsigned long lastMeasure = 0;
  
  if (millis() - lastMeasure >= 100) {  // 10 Hz
    lastMeasure = millis();
    
    float distance = getAverageDistance();
    
    if (distance > 0) {
      updateStats(distance);
      Serial.printf("📏 %.1f cm (min: %.1f, max: %.1f)%s\n", 
                    distance, minDistance, maxDistance,
                    alertActive ? " ⚠️" : "");
    } else {
      Serial.println("📏 Out of range");
    }
  }
}
