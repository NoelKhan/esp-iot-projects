/**
 * High Temperature Sensor (MAX6675 Thermocouple)
 * K-Type thermocouple for 0-1024°C
 * Perfect for ovens, kilns, and high-temp applications
 */

#include <Arduino.h>
#include <max6675.h>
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

// MAX6675 pins
#define THERMO_DO_PIN 19    // MISO/SO
#define THERMO_CS_PIN 5     // CS
#define THERMO_CLK_PIN 18   // SCK

// Alert settings
#define HIGH_TEMP_ALARM 500  // °C
#define BUZZER_PIN 25
#define LED_PIN 2

// Update interval
#define READ_INTERVAL 1000   // ms (MAX6675 needs 220ms between reads)

// ============ GLOBALS ============
AsyncWebServer server(80);
MAX6675 thermocouple(THERMO_CLK_PIN, THERMO_CS_PIN, THERMO_DO_PIN);

float currentTemp = 0;
float minTemp = 9999;
float maxTemp = -9999;
bool alarmActive = false;

// Temperature history for graphing
#define HISTORY_SIZE 60
float tempHistory[HISTORY_SIZE] = {0};
int historyIndex = 0;

// ============ TEMPERATURE READING ============
float readTemperature() {
  float celsius = thermocouple.readCelsius();
  
  // Check for sensor errors
  if (isnan(celsius)) {
    Serial.println("❌ Error reading thermocouple!");
    return currentTemp;  // Return last valid reading
  }
  
  currentTemp = celsius;
  
  // Update min/max
  if (celsius < minTemp) minTemp = celsius;
  if (celsius > maxTemp) maxTemp = celsius;
  
  return celsius;
}

float celsiusToFahrenheit(float celsius) {
  return (celsius * 9.0 / 5.0) + 32.0;
}

float celsiusToKelvin(float celsius) {
  return celsius + 273.15;
}

// ============ ALARM SYSTEM ============
void checkAlarm() {
  if (currentTemp > HIGH_TEMP_ALARM && !alarmActive) {
    alarmActive = true;
    Serial.printf("🚨 HIGH TEMPERATURE ALARM: %.1f°C\n", currentTemp);
    
    // Sound alarm
    for (int i = 0; i < 3; i++) {
      tone(BUZZER_PIN, 2000, 200);
      delay(300);
    }
  }
  else if (currentTemp <= HIGH_TEMP_ALARM - 20) {
    alarmActive = false;
  }
  
  // LED indicator
  if (alarmActive) {
    digitalWrite(LED_PIN, (millis() / 250) % 2);  // Fast blink
  } else if (currentTemp > HIGH_TEMP_ALARM * 0.8) {
    digitalWrite(LED_PIN, (millis() / 500) % 2);  // Slow blink
  } else {
    digitalWrite(LED_PIN, LOW);
  }
}

// ============ HISTORY ============
void addToHistory(float temp) {
  tempHistory[historyIndex] = temp;
  historyIndex = (historyIndex + 1) % HISTORY_SIZE;
}

void resetMinMax() {
  minTemp = currentTemp;
  maxTemp = currentTemp;
  Serial.println("🔄 Min/Max reset");
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Thermocouple Monitor</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .temp-display { text-align: center; padding: 30px; }
    .temp-value { font-size: 5em; font-weight: bold; line-height: 1; }
    .temp-unit { font-size: 1.5em; color: #666; }
    .unit-tabs { display: flex; gap: 10px; justify-content: center; margin: 20px 0; }
    .unit-tab { padding: 10px 20px; border: 2px solid #333; background: #0f0f1a; color: white; border-radius: 8px; cursor: pointer; }
    .unit-tab.active { border-color: #e74c3c; background: #e74c3c; }
    .stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.3em; font-weight: bold; color: #e74c3c; }
    .stat-label { font-size: 0.8em; color: #666; margin-top: 5px; }
    .alarm { padding: 15px; background: #e74c3c; border-radius: 10px; text-align: center; font-weight: bold; margin-bottom: 20px; display: none; animation: pulse 1s infinite; }
    @keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: 0.7; } }
    .chart-container { background: #0f0f1a; padding: 15px; border-radius: 10px; margin-top: 20px; }
    canvas { width: 100%; height: 150px; }
    button { width: 100%; padding: 15px; border: none; border-radius: 10px; background: #3498db; color: white; font-size: 1em; cursor: pointer; margin-top: 10px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🌡️ Thermocouple Monitor</h1>
  </div>
  <div class="container">
    <div class="alarm" id="alarm">🚨 HIGH TEMPERATURE ALARM!</div>
    
    <div class="card">
      <div class="temp-display">
        <div class="temp-value" id="temp" style="color:#e74c3c">0.0</div>
        <div class="temp-unit" id="unit">°C</div>
      </div>
      
      <div class="unit-tabs">
        <button class="unit-tab active" onclick="setUnit('C')">°C</button>
        <button class="unit-tab" onclick="setUnit('F')">°F</button>
        <button class="unit-tab" onclick="setUnit('K')">K</button>
      </div>
      
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value" id="min">--</div>
          <div class="stat-label">Min (°C)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" id="max">--</div>
          <div class="stat-label">Max (°C)</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" id="range">--</div>
          <div class="stat-label">Range (°C)</div>
        </div>
      </div>
      
      <div class="chart-container">
        <canvas id="chart"></canvas>
      </div>
      
      <button onclick="resetMinMax()">🔄 Reset Min/Max</button>
    </div>
  </div>
  
  <script>
    let currentUnit = 'C';
    let history = [];
    
    function setUnit(unit) {
      currentUnit = unit;
      document.querySelectorAll('.unit-tab').forEach(btn => btn.classList.remove('active'));
      event.target.classList.add('active');
      document.getElementById('unit').textContent = '°' + unit;
    }
    
    function convertTemp(celsius) {
      if (currentUnit === 'F') return celsius * 9/5 + 32;
      if (currentUnit === 'K') return celsius + 273.15;
      return celsius;
    }
    
    function resetMinMax() {
      fetch('/api/reset');
    }
    
    function drawChart() {
      const canvas = document.getElementById('chart');
      const ctx = canvas.getContext('2d');
      canvas.width = canvas.offsetWidth;
      canvas.height = 150;
      
      ctx.fillStyle = '#16213e';
      ctx.fillRect(0, 0, canvas.width, canvas.height);
      
      if (history.length < 2) return;
      
      const min = Math.min(...history);
      const max = Math.max(...history);
      const range = max - min || 1;
      
      ctx.strokeStyle = '#e74c3c';
      ctx.lineWidth = 2;
      ctx.beginPath();
      
      history.forEach((temp, i) => {
        const x = (i / (history.length - 1)) * canvas.width;
        const y = canvas.height - ((temp - min) / range) * (canvas.height - 20) - 10;
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      });
      ctx.stroke();
      
      // Fill under line
      ctx.lineTo(canvas.width, canvas.height);
      ctx.lineTo(0, canvas.height);
      ctx.closePath();
      ctx.fillStyle = 'rgba(231, 76, 60, 0.2)';
      ctx.fill();
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          const temp = convertTemp(d.temp);
          document.getElementById('temp').textContent = temp.toFixed(1);
          document.getElementById('min').textContent = d.min.toFixed(1);
          document.getElementById('max').textContent = d.max.toFixed(1);
          document.getElementById('range').textContent = (d.max - d.min).toFixed(1);
          
          document.getElementById('alarm').style.display = d.alarm ? 'block' : 'none';
          
          history = d.history;
          drawChart();
        });
    }
    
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
  
  Serial.println("\n🌡️ K-Type Thermocouple (MAX6675)");
  Serial.println("==================================\n");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Wait for MAX6675 to stabilize
  Serial.println("⏳ Thermocouple initializing...");
  delay(500);
  
  float temp = thermocouple.readCelsius();
  if (isnan(temp)) {
    Serial.println("❌ Thermocouple not detected!");
    Serial.println("   Check wiring and connections");
  } else {
    Serial.printf("✅ Temperature: %.1f°C\n", temp);
  }
  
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
    doc["temp"] = currentTemp;
    doc["min"] = minTemp;
    doc["max"] = maxTemp;
    doc["alarm"] = alarmActive;
    
    JsonArray hist = doc["history"].to<JsonArray>();
    for (int i = 0; i < HISTORY_SIZE; i++) {
      int idx = (historyIndex + i) % HISTORY_SIZE;
      hist.add(tempHistory[idx]);
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/reset", HTTP_GET, [](AsyncWebServerRequest *request){
    resetMinMax();
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n🌡️ Monitoring temperature...\n");
}

// ============ LOOP ============
void loop() {
  static unsigned long lastRead = 0;
  static unsigned long lastHistory = 0;
  
  // Read temperature
  if (millis() - lastRead >= READ_INTERVAL) {
    lastRead = millis();
    
    float temp = readTemperature();
    
    Serial.printf("🌡️  %.1f°C (%.1f°F) | Min: %.1f°C | Max: %.1f°C\n",
                  temp, celsiusToFahrenheit(temp), minTemp, maxTemp);
    
    checkAlarm();
  }
  
  // Add to history every 10 seconds
  if (millis() - lastHistory >= 10000) {
    lastHistory = millis();
    addToHistory(currentTemp);
  }
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "reset" || cmd == "r") {
      resetMinMax();
    }
  }
}

/*
 * WIRING:
 *   MAX6675   ESP32
 *   -------   -----
 *   VCC    ── 3.3V or 5V
 *   GND    ── GND
 *   SCK    ── GPIO18 (SCK)
 *   CS     ── GPIO5  (CS)
 *   SO     ── GPIO19 (MISO)
 * 
 *   K-Type Thermocouple:
 *   Red wire  ── + terminal
 *   Yellow    ── - terminal
 * 
 * SPECIFICATIONS:
 * - Temperature Range: 0°C to 1024°C
 * - Accuracy: ±2°C typical
 * - Resolution: 0.25°C (12-bit)
 * - Conversion time: 220ms
 * - K-Type thermocouple required
 * 
 * NOTES:
 * - Don't read faster than 220ms intervals
 * - Returns NaN if thermocouple disconnected
 * - Use proper thermocouple wire for accuracy
 * - Keep cold junction (MAX6675 chip) at stable temperature
 * - For higher temps, consider MAX31855 (up to 1350°C)
 * 
 * APPLICATIONS:
 * - Pizza ovens
 * - 3D printer hot ends
 * - Kilns and furnaces
 * - Metal working
 * - Reflow soldering
 */
