/**
 * Lidar Distance Sensor (TF-Luna / VL53L0X)
 * Accurate distance measurement up to 8m
 * Obstacle detection and mapping
 */

#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Sensor selection
// #define USE_TFLUNA       // TF-Luna (UART, 0.2-8m)
#define USE_VL53L0X         // VL53L0X (I2C, 0.03-2m)

#ifdef USE_TFLUNA
  #define TFLUNA_RX 16
  #define TFLUNA_TX 17
#endif

// Measurement modes
#define MODE_CONTINUOUS 0
#define MODE_TRIGGERED 1
#define MODE_AVERAGE 2

// Alert settings
#define MIN_DISTANCE_CM 20
#define MAX_DISTANCE_CM 200

// Buzzer/LED
#define BUZZER_PIN 25
#define LED_PIN 2

// History for graphing
#define HISTORY_SIZE 100

// ============ GLOBALS ============
AsyncWebServer server(80);

#ifdef USE_VL53L0X
  VL53L0X sensor;
#endif

int currentDistance = 0;
int minDistance = 9999;
int maxDistance = 0;
bool objectDetected = false;

int distanceHistory[HISTORY_SIZE] = {0};
int historyIndex = 0;

int measurementMode = MODE_CONTINUOUS;
unsigned long lastMeasurement = 0;
unsigned long measurementCount = 0;

// ============ VL53L0X FUNCTIONS ============
#ifdef USE_VL53L0X

bool initVL53L0X() {
  Wire.begin();
  sensor.setTimeout(500);
  
  if (!sensor.init()) {
    Serial.println("❌ VL53L0X not found!");
    return false;
  }
  
  // Set to long range mode
  sensor.setMeasurementTimingBudget(200000);  // 200ms
  
  // Start continuous mode
  sensor.startContinuous();
  
  Serial.println("✅ VL53L0X initialized");
  Serial.println("   Range: 30-2000mm");
  Serial.println("   Mode: Long range");
  
  return true;
}

int readVL53L0X() {
  int distance = sensor.readRangeContinuousMillimeters();
  
  if (sensor.timeoutOccurred()) {
    Serial.println("⚠️  VL53L0X timeout");
    return -1;
  }
  
  return distance / 10;  // Convert to cm
}

#endif

// ============ TF-LUNA FUNCTIONS ============
#ifdef USE_TFLUNA

#include <HardwareSerial.h>
HardwareSerial tfLunaSerial(1);

bool initTFLuna() {
  tfLunaSerial.begin(115200, SERIAL_8N1, TFLUNA_RX, TFLUNA_TX);
  
  Serial.println("✅ TF-Luna initialized");
  Serial.println("   Range: 20-800cm");
  Serial.println("   Interface: UART");
  
  return true;
}

int readTFLuna() {
  if (tfLunaSerial.available() >= 9) {
    if (tfLunaSerial.read() == 0x59) {
      if (tfLunaSerial.read() == 0x59) {
        uint8_t data[7];
        for (int i = 0; i < 7; i++) {
          data[i] = tfLunaSerial.read();
        }
        
        int distance = data[0] + (data[1] << 8);
        int strength = data[2] + (data[3] << 8);
        
        if (strength > 100) {  // Valid reading
          return distance;
        }
      }
    }
  }
  return -1;
}

#endif

// ============ DISTANCE MEASUREMENT ============
int measureDistance() {
  int distance = -1;
  
  #ifdef USE_VL53L0X
    distance = readVL53L0X();
  #endif
  
  #ifdef USE_TFLUNA
    distance = readTFLuna();
  #endif
  
  if (distance > 0) {
    currentDistance = distance;
    measurementCount++;
    
    // Update min/max
    if (distance < minDistance) minDistance = distance;
    if (distance > maxDistance) maxDistance = distance;
    
    // Add to history
    distanceHistory[historyIndex] = distance;
    historyIndex = (historyIndex + 1) % HISTORY_SIZE;
    
    // Object detection
    objectDetected = (distance >= MIN_DISTANCE_CM && distance <= MAX_DISTANCE_CM);
    
    // Alert
    if (distance < MIN_DISTANCE_CM) {
      digitalWrite(LED_PIN, HIGH);
      tone(BUZZER_PIN, 2000);
    } else {
      digitalWrite(LED_PIN, LOW);
      noTone(BUZZER_PIN);
    }
  }
  
  return distance;
}

int getAverageDistance(int samples) {
  long sum = 0;
  int count = 0;
  
  for (int i = 0; i < samples; i++) {
    int dist = measureDistance();
    if (dist > 0) {
      sum += dist;
      count++;
    }
    delay(10);
  }
  
  return count > 0 ? sum / count : -1;
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Lidar Distance</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .distance-display { text-align: center; padding: 40px; }
    .distance-value { font-size: 5em; font-weight: bold; color: #667eea; }
    .distance-unit { font-size: 1.5em; color: #666; }
    .radar { width: 200px; height: 200px; margin: 0 auto 20px; position: relative; background: radial-gradient(circle, #0a0a0a 0%, #16213e 100%); border-radius: 50%; border: 3px solid #667eea; }
    .radar-blip { position: absolute; width: 10px; height: 10px; background: #667eea; border-radius: 50%; top: 50%; left: 50%; transform: translate(-50%, -50%); animation: pulse 1s infinite; }
    @keyframes pulse { 0%, 100% { opacity: 1; transform: translate(-50%, -50%) scale(1); } 50% { opacity: 0.5; transform: translate(-50%, -50%) scale(1.5); } }
    .stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.5em; font-weight: bold; color: #667eea; }
    .stat-label { font-size: 0.8em; color: #666; margin-top: 5px; }
    .chart { height: 150px; background: #0f0f1a; border-radius: 10px; margin: 20px 0; }
    canvas { width: 100%; height: 100%; }
    .alert { padding: 15px; background: #e74c3c; border-radius: 10px; text-align: center; margin-bottom: 20px; display: none; }
  </style>
</head>
<body>
  <div class="header">
    <h1>📡 Lidar Distance Sensor</h1>
  </div>
  <div class="container">
    <div class="alert" id="alert">⚠️ OBJECT TOO CLOSE!</div>
    
    <div class="card">
      <div class="radar">
        <div class="radar-blip" id="blip"></div>
      </div>
      
      <div class="distance-display">
        <div class="distance-value" id="distance">---</div>
        <div class="distance-unit">centimeters</div>
      </div>
      
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value" id="min">--</div>
          <div class="stat-label">Min (cm)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" id="max">--</div>
          <div class="stat-label">Max (cm)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" id="count">0</div>
          <div class="stat-label">Measurements</div>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">Distance History</h3>
      <div class="chart">
        <canvas id="chart"></canvas>
      </div>
    </div>
  </div>
  
  <script>
    let history = [];
    
    function drawChart() {
      const canvas = document.getElementById('chart');
      const ctx = canvas.getContext('2d');
      canvas.width = canvas.offsetWidth;
      canvas.height = 150;
      
      ctx.fillStyle = '#0f0f1a';
      ctx.fillRect(0, 0, canvas.width, canvas.height);
      
      if (history.length < 2) return;
      
      const max = Math.max(...history, 100);
      
      ctx.strokeStyle = '#667eea';
      ctx.lineWidth = 2;
      ctx.beginPath();
      
      history.forEach((val, i) => {
        const x = (i / (history.length - 1)) * canvas.width;
        const y = canvas.height - (val / max) * canvas.height;
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      });
      ctx.stroke();
    }
    
    function update() {
      fetch('/api/distance')
        .then(r => r.json())
        .then(d => {
          document.getElementById('distance').textContent = d.distance;
          document.getElementById('min').textContent = d.min;
          document.getElementById('max').textContent = d.max;
          document.getElementById('count').textContent = d.count;
          
          document.getElementById('alert').style.display = d.alert ? 'block' : 'none';
          
          const blip = document.getElementById('blip');
          const scale = Math.max(0.1, Math.min(1, d.distance / 200));
          blip.style.transform = `translate(-50%, -${scale * 80}px)`;
          
          history = d.history;
          drawChart();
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
  
  Serial.println("\n📡 Lidar Distance Sensor");
  Serial.println("=========================\n");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Initialize sensor
  #ifdef USE_VL53L0X
    if (!initVL53L0X()) {
      Serial.println("❌ Sensor initialization failed!");
      while (1);
    }
  #endif
  
  #ifdef USE_TFLUNA
    if (!initTFLuna()) {
      Serial.println("❌ Sensor initialization failed!");
      while (1);
    }
  #endif
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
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
  
  server.on("/api/distance", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["distance"] = currentDistance;
    doc["min"] = minDistance;
    doc["max"] = maxDistance;
    doc["count"] = measurementCount;
    doc["alert"] = currentDistance < MIN_DISTANCE_CM;
    
    JsonArray hist = doc["history"].to<JsonArray>();
    for (int i = 0; i < HISTORY_SIZE; i++) {
      int idx = (historyIndex + i) % HISTORY_SIZE;
      hist.add(distanceHistory[idx]);
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📏 Measuring distance...\n");
}

// ============ LOOP ============
void loop() {
  static unsigned long lastPrint = 0;
  
  int distance = measureDistance();
  
  if (millis() - lastPrint >= 200 && distance > 0) {
    lastPrint = millis();
    
    Serial.printf("📏 Distance: %d cm", distance);
    
    if (distance < MIN_DISTANCE_CM) {
      Serial.print(" ⚠️  TOO CLOSE");
    } else if (objectDetected) {
      Serial.print(" 🎯 OBJECT");
    }
    
    Serial.println();
  }
}

/*
 * WIRING (VL53L0X):
 *   VL53L0X   ESP32
 *   -------   -----
 *   VCC    ── 3.3V
 *   GND    ── GND
 *   SDA    ── GPIO21
 *   SCL    ── GPIO22
 *   XSHUT  ── (optional) GPIO for reset
 * 
 * WIRING (TF-Luna):
 *   TF-Luna   ESP32
 *   -------   -----
 *   RED    ── 5V
 *   BLACK  ── GND
 *   GREEN  ── GPIO16 (RX)
 *   WHITE  ── GPIO17 (TX)
 * 
 * SENSOR COMPARISON:
 *   VL53L0X:
 *   - Range: 3-200cm
 *   - Accuracy: ±3%
 *   - Interface: I2C
 *   - FOV: 25°
 *   - Indoor use
 * 
 *   TF-Luna:
 *   - Range: 20-800cm
 *   - Accuracy: ±6cm
 *   - Interface: UART/I2C
 *   - FOV: 2°
 *   - Indoor/outdoor
 * 
 * APPLICATIONS:
 * - Obstacle avoidance robots
 * - Parking sensors
 * - Liquid level measurement
 * - People counting
 * - Gesture recognition
 * - Drone altitude hold
 */
