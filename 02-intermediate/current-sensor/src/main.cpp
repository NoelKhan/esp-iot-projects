/**
 * AC/DC Current Sensor (ACS712)
 * Real-time current and power monitoring
 * Energy consumption tracking
 */

#include <Arduino.h>
#include <ArduinoJson.h>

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

// ACS712 pin
#define CURRENT_SENSOR_PIN 34

// Sensor specs (choose your module)
// ACS712-05B: ±5A, 185 mV/A
// ACS712-20A: ±20A, 100 mV/A  
// ACS712-30A: ±30A, 66 mV/A
#define SENSOR_SENSITIVITY 100.0  // mV/A (for 20A module)
#define SENSOR_MAX_CURRENT 20.0   // Amps

// Voltage settings
#define MAINS_VOLTAGE 230.0       // AC voltage (230V Europe, 120V USA)

// ADC settings
#define ADC_RESOLUTION 4096       // 12-bit ADC
#define ADC_VOLTAGE 3.3           // ESP32 ADC reference
#define ZERO_CURRENT_VOLTAGE 2.5  // Sensor output at 0A

// Sampling
#define SAMPLE_COUNT 1000
#define SAMPLE_INTERVAL_US 200    // 200us = 5kHz sampling

// ============ GLOBALS ============
AsyncWebServer server(80);

float currentRMS = 0;
float power = 0;
float energyWh = 0;
float peakCurrent = 0;
unsigned long lastEnergyUpdate = 0;

// Calibration
float zeroOffset = ZERO_CURRENT_VOLTAGE;

// ============ CURRENT MEASUREMENT ============
float readCurrentRMS() {
  double sum = 0;
  int samples = 0;
  
  // Sample for ~200ms (capture full AC cycles at 50/60Hz)
  unsigned long startTime = micros();
  while (micros() - startTime < 200000) {
    int rawValue = analogRead(CURRENT_SENSOR_PIN);
    
    // Convert to voltage
    float voltage = (rawValue / (float)ADC_RESOLUTION) * ADC_VOLTAGE;
    
    // Calculate current
    float current = (voltage - zeroOffset) / (SENSOR_SENSITIVITY / 1000.0);
    
    // Sum of squares for RMS
    sum += current * current;
    samples++;
    
    delayMicroseconds(SAMPLE_INTERVAL_US);
  }
  
  // Calculate RMS
  float rms = sqrt(sum / samples);
  
  // Update peak
  if (rms > peakCurrent) {
    peakCurrent = rms;
  }
  
  return abs(rms);  // Ensure positive value
}

void calibrateZero() {
  Serial.println("🎯 Calibrating zero point...");
  Serial.println("   Ensure NO current flowing!");
  
  delay(2000);
  
  long sum = 0;
  for (int i = 0; i < 100; i++) {
    int raw = analogRead(CURRENT_SENSOR_PIN);
    float voltage = (raw / (float)ADC_RESOLUTION) * ADC_VOLTAGE;
    sum += voltage * 1000;
    delay(10);
  }
  
  zeroOffset = sum / 100.0 / 1000.0;
  
  Serial.printf("✅ Zero offset: %.3fV\n", zeroOffset);
}

// ============ POWER CALCULATION ============
void updatePower() {
  currentRMS = readCurrentRMS();
  power = currentRMS * MAINS_VOLTAGE;  // W
  
  // Update energy (Wh)
  if (lastEnergyUpdate > 0) {
    unsigned long elapsed = millis() - lastEnergyUpdate;
    energyWh += (power * elapsed) / 3600000.0;  // ms to hours
  }
  lastEnergyUpdate = millis();
}

float calculateCost(float kwh, float ratePerKwh = 0.15) {
  return kwh * ratePerKwh;
}

void resetEnergy() {
  energyWh = 0;
  peakCurrent = 0;
  lastEnergyUpdate = millis();
  Serial.println("🔄 Energy counter reset");
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Current Monitor</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #f39c12 0%, #e67e22 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .meter { text-align: center; padding: 30px; }
    .meter-value { font-size: 4em; font-weight: bold; color: #f39c12; }
    .meter-unit { font-size: 1.2em; color: #666; }
    .stats { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; margin: 20px 0; }
    .stat-box { background: #0f0f1a; padding: 20px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.8em; font-weight: bold; color: #f39c12; }
    .stat-label { font-size: 0.9em; color: #666; margin-top: 5px; }
    .gauge-container { position: relative; width: 200px; height: 100px; margin: 0 auto 20px; }
    .gauge { width: 200px; height: 100px; background: linear-gradient(to right, #27ae60 0%, #f39c12 50%, #e74c3c 100%); border-radius: 100px 100px 0 0; position: relative; }
    .gauge-needle { position: absolute; bottom: 0; left: 50%; width: 3px; height: 80px; background: white; transform-origin: bottom center; transition: transform 0.3s; }
    button { width: 100%; padding: 15px; border: none; border-radius: 10px; font-size: 1em; cursor: pointer; margin-top: 10px; }
    .btn-reset { background: #e74c3c; color: white; }
    .btn-calibrate { background: #3498db; color: white; }
  </style>
</head>
<body>
  <div class="header">
    <h1>⚡ Current Monitor</h1>
  </div>
  <div class="container">
    <div class="card">
      <div class="meter">
        <div class="gauge-container">
          <div class="gauge">
            <div class="gauge-needle" id="needle"></div>
          </div>
        </div>
        <div class="meter-value"><span id="current">0.00</span></div>
        <div class="meter-unit">Amperes (A)</div>
      </div>
    </div>
    
    <div class="card">
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value"><span id="power">0</span> W</div>
          <div class="stat-label">Power</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="peak">0.00</span> A</div>
          <div class="stat-label">Peak Current</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="energy">0.000</span> kWh</div>
          <div class="stat-label">Energy Used</div>
        </div>
        <div class="stat-box">
          <div class="stat-value">$<span id="cost">0.00</span></div>
          <div class="stat-label">Est. Cost</div>
        </div>
      </div>
      
      <button class="btn-reset" onclick="reset()">🔄 Reset Energy Counter</button>
      <button class="btn-calibrate" onclick="calibrate()">🎯 Calibrate Zero</button>
    </div>
  </div>
  
  <script>
    function reset() {
      if (confirm('Reset energy counter?')) {
        fetch('/api/reset');
      }
    }
    
    function calibrate() {
      alert('Remove all load and press OK to calibrate');
      fetch('/api/calibrate');
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('current').textContent = d.current.toFixed(2);
          document.getElementById('power').textContent = Math.round(d.power);
          document.getElementById('peak').textContent = d.peak.toFixed(2);
          document.getElementById('energy').textContent = (d.energy / 1000).toFixed(3);
          document.getElementById('cost').textContent = d.cost.toFixed(2);
          
          // Update gauge needle
          const maxAngle = 180;
          const maxCurrent = 20;  // Adjust based on sensor
          let angle = (d.current / maxCurrent) * maxAngle - 90;
          angle = Math.max(-90, Math.min(90, angle));
          document.getElementById('needle').style.transform = `rotate(${angle}deg)`;
        });
    }
    
    setInterval(update, 500);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚡ AC/DC Current Sensor (ACS712)");
  Serial.println("=================================\n");
  
  pinMode(CURRENT_SENSOR_PIN, INPUT);
  
  // Set ADC attenuation for full 0-3.3V range
  #ifdef ESP32
    analogSetAttenuation(ADC_11db);
  #endif
  
  Serial.printf("📊 Sensor: ACS712-%dA\n", (int)SENSOR_MAX_CURRENT);
  Serial.printf("   Sensitivity: %d mV/A\n", (int)SENSOR_SENSITIVITY);
  Serial.printf("   Mains voltage: %.0fV\n", MAINS_VOLTAGE);
  
  // Auto-calibrate
  calibrateZero();
  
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
    JsonDocument doc;
    doc["current"] = currentRMS;
    doc["power"] = power;
    doc["energy"] = energyWh;
    doc["peak"] = peakCurrent;
    doc["cost"] = calculateCost(energyWh / 1000.0);
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/reset", HTTP_GET, [](AsyncWebServerRequest *request){
    resetEnergy();
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/calibrate", HTTP_GET, [](AsyncWebServerRequest *request){
    calibrateZero();
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n⚡ Monitoring current...\n");
}

// ============ LOOP ============
void loop() {
  static unsigned long lastUpdate = 0;
  
  if (millis() - lastUpdate >= 500) {
    lastUpdate = millis();
    
    updatePower();
    
    Serial.printf("⚡ %.2fA | %.0fW | %.2f Wh | Peak: %.2fA\n",
                  currentRMS, power, energyWh, peakCurrent);
  }
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "reset" || cmd == "r") {
      resetEnergy();
    }
    else if (cmd == "calibrate" || cmd == "cal") {
      calibrateZero();
    }
  }
}

/*
 * WIRING:
 *   ACS712    ESP32
 *   ------    -----
 *   VCC    ── 5V
 *   GND    ── GND
 *   OUT    ── GPIO34 (ADC)
 * 
 *   Load connection:
 *   AC/DC+ ── Terminal 1
 *   Load   ── Terminal 2
 * 
 * SENSOR SELECTION:
 * - ACS712-05B: ±5A, 185 mV/A (small loads)
 * - ACS712-20A: ±20A, 100 mV/A (medium loads)
 * - ACS712-30A: ±30A, 66 mV/A (high loads)
 * 
 * NOTES:
 * - Sensor output: 2.5V at 0A (VCC/2)
 * - For AC, RMS calculation needed
 * - Sample fast enough to catch AC peaks
 * - Current flows THROUGH the sensor
 * - Can measure AC or DC
 * - Add 0.1uF capacitor across OUT-GND for stability
 * - With a 5V supply, put a voltage divider before GPIO34: 10k from OUT to the pin, 10k from the pin to GND, and
 *   halve SENSOR_SENSITIVITY (50.0 for the 20A module). The ESP32 measures correctly only up to about
 *   2.45V, and the output is already 2.5V without any current: without a divider the values can be 5 to 25% wrong
 * - Without a divider the output also passes 3.3V, the most the pin may see, at about 8A peak (20A module)
 * 
 * SAFETY:
 * ⚠️ HIGH VOLTAGE - Be careful with mains AC
 * ⚠️ Use proper wire gauge for current
 * ⚠️ Ensure good connections
 * ⚠️ Test with low voltage first
 * 
 * APPLICATIONS:
 * - Appliance monitoring
 * - Solar system current
 * - Battery charge/discharge
 * - Motor current sensing
 */
