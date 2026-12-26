/**
 * Load Cell Weight Scale (HX711)
 * Accurate weight measurement with calibration
 * Digital kitchen/bathroom scale
 */

#include <Arduino.h>
#include <HX711.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <atomic>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// HX711 pins
#define LOADCELL_DOUT_PIN 16
#define LOADCELL_SCK_PIN 4

// Calibration (adjust for your load cell)
#define CALIBRATION_FACTOR -7050  // Adjust this value
#define ZERO_OFFSET 50682         // Tare/zero offset

// Display settings
#define UPDATE_INTERVAL 100  // ms
#define STABLE_THRESHOLD 5   // grams

// ============ GLOBALS ============
AsyncWebServer server(80);
Preferences prefs;
HX711 scale;

float currentWeight = 0;
long currentRaw = 0;
float peakWeight = 0;
bool isStable = false;
unsigned long lastUpdate = 0;

float calibrationFactor = CALIBRATION_FACTOR;
long zeroOffset = ZERO_OFFSET;

// The web page asks, loop() does it. Reading the scale takes seconds, too long for a web handler
std::atomic<bool> tareRequested(false);
std::atomic<bool> resetPeakRequested(false);
std::atomic<float> calibrateRequested(0);  // The known weight in grams, or 0

// ============ WEIGHT READING ============
void initScale() {
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  
  // Load saved calibration
  prefs.begin("scale", true);
  calibrationFactor = prefs.getFloat("calFactor", CALIBRATION_FACTOR);
  zeroOffset = prefs.getLong("zeroOffset", ZERO_OFFSET);
  prefs.end();
  
  scale.set_scale(calibrationFactor);
  scale.set_offset(zeroOffset);
  
  Serial.printf("📊 Calibration: %.2f\n", calibrationFactor);
  Serial.printf("📊 Zero offset: %ld\n", zeroOffset);
}

float readWeight() {
  if (scale.wait_ready_timeout(200)) {
    currentRaw = scale.get_value(5);  // Average of 5 readings, minus the zero offset
    float weight = currentRaw / calibrationFactor;
    
    // Check stability
    static float lastWeight = 0;
    isStable = abs(weight - lastWeight) < STABLE_THRESHOLD;
    lastWeight = weight;
    
    // Update peak
    if (weight > peakWeight) {
      peakWeight = weight;
    }
    
    return weight;
  }
  return currentWeight;  // Return last valid reading
}

// ============ CALIBRATION ============
void tare() {
  Serial.println("⚖️ Taring... Remove all weight");
  delay(1000);
  
  if (!scale.wait_ready_timeout(1000)) {
    Serial.println("❌ No answer from the HX711, check the wiring");
    return;
  }
  scale.tare(10);  // Average of 10 readings
  zeroOffset = scale.get_offset();
  
  // Save to flash
  prefs.begin("scale", false);
  prefs.putLong("zeroOffset", zeroOffset);
  prefs.end();
  
  Serial.println("✅ Tared!");
  Serial.printf("   New offset: %ld\n", zeroOffset);
  
  peakWeight = 0;
}

void calibrate(float knownWeight) {
  Serial.printf("📐 Calibrating with %.1f g\n", knownWeight);
  Serial.println("   Place known weight and wait...");
  
  delay(3000);
  
  if (!scale.wait_ready_timeout(1000)) {
    Serial.println("❌ No answer from the HX711, check the wiring");
    return;
  }
  long rawValue = scale.get_value(10);  // The library has already subtracted the zero offset
  if (rawValue == 0) {
    Serial.println("❌ No weight on the scale");
    return;
  }
  calibrationFactor = (float)rawValue / knownWeight;
  
  scale.set_scale(calibrationFactor);
  
  // Save to flash
  prefs.begin("scale", false);
  prefs.putFloat("calFactor", calibrationFactor);
  prefs.end();
  
  Serial.println("✅ Calibrated!");
  Serial.printf("   New factor: %.2f\n", calibrationFactor);
}

void resetPeak() {
  peakWeight = currentWeight;
  Serial.println("🔄 Peak weight reset");
}

// ============ UNIT CONVERSION ============
String formatWeight(float grams, String unit) {
  if (unit == "kg") {
    return String(grams / 1000.0, 3) + " kg";
  } else if (unit == "lb") {
    return String(grams * 0.00220462, 2) + " lb";
  } else if (unit == "oz") {
    return String(grams * 0.035274, 2) + " oz";
  }
  return String(grams, 1) + " g";
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Digital Scale</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; display: flex; justify-content: center; align-items: center; }
    .container { max-width: 500px; width: 100%; padding: 20px; }
    .card { background: #16213e; border-radius: 20px; padding: 30px; box-shadow: 0 10px 30px rgba(0,0,0,0.5); }
    .weight-display { text-align: center; margin-bottom: 30px; }
    .weight-value { font-size: 5em; font-weight: bold; color: #27ae60; line-height: 1; }
    .weight-unit { font-size: 1.5em; color: #666; }
    .status { padding: 10px; border-radius: 8px; text-align: center; margin-bottom: 20px; }
    .status.stable { background: #27ae60; }
    .status.unstable { background: #f39c12; }
    .unit-selector { display: flex; gap: 10px; justify-content: center; margin-bottom: 30px; }
    .unit-btn { padding: 10px 20px; border: 2px solid #333; background: #0f0f1a; color: white; border-radius: 8px; cursor: pointer; }
    .unit-btn.active { border-color: #27ae60; background: #27ae60; }
    .stats { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; margin-bottom: 20px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.5em; font-weight: bold; color: #3498db; }
    .stat-label { font-size: 0.8em; color: #666; }
    .controls { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
    button { padding: 15px; border: none; border-radius: 10px; font-size: 1em; cursor: pointer; }
    .btn-tare { background: #3498db; color: white; }
    .btn-reset { background: #e67e22; color: white; }
    .btn-calibrate { background: #9b59b6; color: white; grid-column: span 2; }
    .calibrate-input { width: 100%; padding: 12px; border-radius: 8px; background: #0f0f1a; color: white; border: 1px solid #333; margin-top: 10px; }
  </style>
</head>
<body>
  <div class="container">
    <div class="card">
      <div id="status" class="status stable">Stable</div>
      
      <div class="weight-display">
        <div class="weight-value" id="weight">0.0</div>
        <div class="weight-unit" id="unit">grams</div>
      </div>
      
      <div class="unit-selector">
        <button class="unit-btn active" onclick="setUnit('g')">g</button>
        <button class="unit-btn" onclick="setUnit('kg')">kg</button>
        <button class="unit-btn" onclick="setUnit('lb')">lb</button>
        <button class="unit-btn" onclick="setUnit('oz')">oz</button>
      </div>
      
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value" id="peak">0.0</div>
          <div class="stat-label">Peak Weight (g)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" id="raw">0</div>
          <div class="stat-label">Raw Reading</div>
        </div>
      </div>
      
      <div class="controls">
        <button class="btn-tare" onclick="tare()">⚖️ Tare</button>
        <button class="btn-reset" onclick="resetPeak()">🔄 Reset Peak</button>
        <button class="btn-calibrate" onclick="toggleCalibrate()">📐 Calibrate</button>
      </div>
      
      <div id="calibrateSection" style="display:none; margin-top:15px">
        <input type="number" class="calibrate-input" id="knownWeight" placeholder="Enter known weight in grams">
        <button class="btn-calibrate" onclick="calibrate()" style="margin-top:10px">Apply Calibration</button>
      </div>
    </div>
  </div>
  
  <script>
    let currentUnit = 'g';
    let showCalibrate = false;
    
    function setUnit(unit) {
      currentUnit = unit;
      document.querySelectorAll('.unit-btn').forEach(btn => btn.classList.remove('active'));
      event.target.classList.add('active');
      
      const units = {g: 'grams', kg: 'kilograms', lb: 'pounds', oz: 'ounces'};
      document.getElementById('unit').textContent = units[unit];
    }
    
    function tare() {
      fetch('/api/tare');
    }
    
    function resetPeak() {
      fetch('/api/reset-peak');
    }
    
    function toggleCalibrate() {
      showCalibrate = !showCalibrate;
      document.getElementById('calibrateSection').style.display = showCalibrate ? 'block' : 'none';
    }
    
    function calibrate() {
      const weight = document.getElementById('knownWeight').value;
      if (weight > 0) {
        fetch('/api/calibrate?weight=' + weight);
        toggleCalibrate();
      }
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          let weight = d.weight;
          
          // Convert to selected unit
          if (currentUnit === 'kg') weight = weight / 1000;
          else if (currentUnit === 'lb') weight = weight * 0.00220462;
          else if (currentUnit === 'oz') weight = weight * 0.035274;
          
          document.getElementById('weight').textContent = weight.toFixed(currentUnit === 'g' ? 1 : 2);
          document.getElementById('peak').textContent = d.peak.toFixed(1);
          document.getElementById('raw').textContent = d.raw;
          
          document.getElementById('status').className = 'status ' + (d.stable ? 'stable' : 'unstable');
          document.getElementById('status').textContent = d.stable ? 'Stable' : 'Stabilizing...';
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
  
  Serial.println("\n⚖️ Digital Load Cell Scale (HX711)");
  Serial.println("===================================\n");
  
  // Initialize scale
  initScale();
  
  Serial.println("⏳ Stabilizing... (5 seconds)");
  delay(5000);
  
  Serial.println("✅ Scale ready");
  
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
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{";
    json += "\"weight\":" + String(currentWeight, 2) + ",";
    json += "\"peak\":" + String(peakWeight, 2) + ",";
    json += "\"stable\":" + String(isStable ? "true" : "false") + ",";
    json += "\"raw\":" + String(currentRaw);
    json += "}";
    request->send(200, "application/json", json);
  });
  
  server.on("/api/tare", HTTP_GET, [](AsyncWebServerRequest *request){
    tareRequested = true;
    request->send(202, "text/plain", "OK");
  });
  
  server.on("/api/reset-peak", HTTP_GET, [](AsyncWebServerRequest *request){
    resetPeakRequested = true;
    request->send(202, "text/plain", "OK");
  });
  
  server.on("/api/calibrate", HTTP_GET, [](AsyncWebServerRequest *request){
    float knownWeight = request->hasParam("weight") ? request->getParam("weight")->value().toFloat() : 0;
    if (!(knownWeight > 0)) {
      request->send(400, "text/plain", "weight must be more than 0 grams");
      return;
    }
    calibrateRequested = knownWeight;
    request->send(202, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   t        - Tare (zero)");
  Serial.println("   c:500    - Calibrate with 500g weight");
  Serial.println("   r        - Reset peak\n");
}

// ============ LOOP ============
void loop() {
  if (tareRequested) {
    tareRequested = false;
    tare();
  }
  float knownWeight = calibrateRequested;
  if (knownWeight > 0) {
    calibrateRequested = 0;
    calibrate(knownWeight);
  }
  if (resetPeakRequested) {
    resetPeakRequested = false;
    resetPeak();
  }
  
  static unsigned long lastRead = 0;
  
  if (millis() - lastRead >= UPDATE_INTERVAL) {
    lastRead = millis();
    
    currentWeight = readWeight();
    
    if (isStable) {
      Serial.printf("⚖️  %.1f g (peak: %.1f g)\n", currentWeight, peakWeight);
    }
  }
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "t" || cmd == "tare") {
      tare();
    }
    else if (cmd.startsWith("c:")) {
      float weight = cmd.substring(2).toFloat();
      if (weight > 0) {
        calibrate(weight);
      }
    }
    else if (cmd == "r" || cmd == "reset") {
      resetPeak();
    }
  }
}

/*
 * WIRING:
 *   HX711    ESP32
 *   -----    -----
 *   VCC   ── 3.3V or 5V
 *   GND   ── GND
 *   DT    ── GPIO16 (DOUT)
 *   SCK   ── GPIO4  (Clock)
 * 
 *   Load Cell Wires (4-wire):
 *   E+/Exc+ (Red)    ── HX711 E+
 *   E-/Exc- (Black)  ── HX711 E-
 *   A+/S+ (White)    ── HX711 A+
 *   A-/S- (Green)    ── HX711 A-
 * 
 * CALIBRATION:
 * 1. Remove all weight and tare
 * 2. Place known weight (e.g., 500g)
 * 3. Run calibration with known weight value
 * 4. Calibration saved to flash memory
 * 
 * COMMON LOAD CELLS:
 * - 5kg, 10kg, 20kg (kitchen scales)
 * - 50kg, 100kg (bathroom scales)
 * - Half-bridge strain gauge type
 * 
 * TIPS:
 * - Use rigid mounting surface
 * - Avoid vibrations during reading
 * - Keep wires away from motors/relays
 * - Temperature affects readings
 */
