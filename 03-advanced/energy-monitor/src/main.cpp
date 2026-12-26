/**
 * Energy Monitor (CT Clamp / ACS712 / PZEM-004T)
 * Monitor AC power consumption
 * Supports multiple current sensors
 */

#include <Arduino.h>
#include <EmonLib.h>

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

// Sensor Configuration
#define CT_PIN 34           // ADC pin for CT clamp
#define VOLTAGE_PIN 35      // ADC pin for voltage sensor. Without one, remove this line

// Calibration values
#define CT_CALIBRATION 111.1  // CT turns / burden resistor
#define VOLTAGE_CALIBRATION 234.26
#define PHASE_SHIFT 1.7

// Mains voltage (if not measuring)
#define MAINS_VOLTAGE 230.0   // 110 for US, 230 for EU

// ============ GLOBALS ============
EnergyMonitor emon1;
AsyncWebServer server(80);

struct EnergyData {
  float voltage;
  float current;
  float power;           // Apparent power (VA)
  float realPower;       // Real power (W)
  float powerFactor;
  float energy;          // kWh
  unsigned long lastUpdate;
} energy;

float dailyEnergy = 0;
float monthlyEnergy = 0;
unsigned long lastDay = 0;

// ============ ENERGY CALCULATIONS ============
void readEnergy() {
  #ifdef VOLTAGE_PIN
    // Measures voltage, current and real power together, over 20 half waves (at most 2 seconds)
    emon1.calcVI(20, 2000);
    energy.voltage = emon1.Vrms;
    energy.current = emon1.Irms;
  #else
    energy.current = emon1.calcIrms(1480);  // 1480 samples
    energy.voltage = MAINS_VOLTAGE;
  #endif
  
  // Calculate power
  energy.power = energy.current * energy.voltage;  // Apparent power (VA)
  
  // If measuring real power with voltage sensor
  #ifdef VOLTAGE_PIN
    energy.realPower = emon1.realPower;
    energy.powerFactor = energy.power > 0 ? energy.realPower / energy.power : 0;
  #else
    energy.powerFactor = 0.9;  // Assumed
    energy.realPower = energy.power * energy.powerFactor;
  #endif
  
  // Accumulate energy (kWh)
  unsigned long now = millis();
  if (energy.lastUpdate > 0) {
    float hours = (now - energy.lastUpdate) / 3600000.0;
    float kWh = (energy.realPower / 1000.0) * hours;
    energy.energy += kWh;
    dailyEnergy += kWh;
    monthlyEnergy += kWh;
  }
  energy.lastUpdate = now;
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Energy Monitor</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #f39c12 0%, #e74c3c 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .big-number { font-size: 3em; font-weight: bold; color: #f39c12; text-align: center; }
    .unit { font-size: 0.4em; color: #888; }
    .label { text-align: center; color: #888; margin-top: 5px; }
    .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.5em; font-weight: bold; color: #3498db; }
    .stat-label { color: #666; font-size: 0.9em; margin-top: 5px; }
    .cost { background: #27ae60; color: white; padding: 15px; border-radius: 10px; margin-top: 15px; }
    .cost-value { font-size: 2em; font-weight: bold; }
  </style>
</head>
<body>
  <div class="header">
    <h1>⚡ Energy Monitor</h1>
  </div>
  <div class="container">
    <div class="card">
      <div class="big-number"><span id="power">0</span><span class="unit"> W</span></div>
      <div class="label">Real-time Power</div>
    </div>
    
    <div class="card">
      <div class="grid">
        <div class="stat-box">
          <div class="stat-value"><span id="voltage">0</span> V</div>
          <div class="stat-label">Voltage</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="current">0</span> A</div>
          <div class="stat-label">Current</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="pf">0</span></div>
          <div class="stat-label">Power Factor</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="apparent">0</span> VA</div>
          <div class="stat-label">Apparent Power</div>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📊 Energy Usage</h3>
      <div class="grid">
        <div class="stat-box">
          <div class="stat-value"><span id="daily">0</span> kWh</div>
          <div class="stat-label">Today</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="monthly">0</span> kWh</div>
          <div class="stat-label">This Month</div>
        </div>
      </div>
      <div class="cost">
        <div>Estimated Cost Today</div>
        <div class="cost-value">$<span id="cost">0.00</span></div>
      </div>
    </div>
  </div>
  
  <script>
    const COST_PER_KWH = 0.12; // Adjust for your rate
    
    function update() {
      fetch('/api/data')
        .then(r => r.json())
        .then(d => {
          document.getElementById('power').textContent = d.realPower.toFixed(0);
          document.getElementById('voltage').textContent = d.voltage.toFixed(1);
          document.getElementById('current').textContent = d.current.toFixed(2);
          document.getElementById('pf').textContent = d.powerFactor.toFixed(2);
          document.getElementById('apparent').textContent = d.power.toFixed(0);
          document.getElementById('daily').textContent = d.dailyEnergy.toFixed(2);
          document.getElementById('monthly').textContent = d.monthlyEnergy.toFixed(2);
          document.getElementById('cost').textContent = (d.dailyEnergy * COST_PER_KWH).toFixed(2);
        });
    }
    
    setInterval(update, 2000);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚡ Energy Monitor");
  Serial.println("=================\n");
  
  // EmonLib expects 10-bit readings on the ESP32
  #ifdef ESP32
    analogReadResolution(10);
  #endif
  
  // Initialize energy monitor
  emon1.current(CT_PIN, CT_CALIBRATION);
  
  #ifdef VOLTAGE_PIN
    emon1.voltage(VOLTAGE_PIN, VOLTAGE_CALIBRATION, PHASE_SHIFT);
  #endif
  
  Serial.println("✅ Energy monitor initialized");
  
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
    JsonDocument doc;
    doc["voltage"] = energy.voltage;
    doc["current"] = energy.current;
    doc["power"] = energy.power;
    doc["realPower"] = energy.realPower;
    doc["powerFactor"] = energy.powerFactor;
    doc["energy"] = energy.energy;
    doc["dailyEnergy"] = dailyEnergy;
    doc["monthlyEnergy"] = monthlyEnergy;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/reset", HTTP_POST, [](AsyncWebServerRequest *request){
    dailyEnergy = 0;
    monthlyEnergy = 0;
    energy.energy = 0;
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📊 Reading energy...\n");
}

// ============ LOOP ============
void loop() {
  // Read energy
  static unsigned long lastRead = 0;
  if (millis() - lastRead >= 1000) {
    lastRead = millis();
    readEnergy();
    
    // Print to serial
    Serial.printf("⚡ %.1fV | %.2fA | %.0fW | PF:%.2f | Total: %.3f kWh\n",
                  energy.voltage, energy.current, energy.realPower,
                  energy.powerFactor, energy.energy);
  }
  
  // Reset daily at midnight (simple check)
  unsigned long currentDay = millis() / 86400000;
  if (currentDay != lastDay && lastDay != 0) {
    Serial.println("📅 New day - resetting daily counter");
    dailyEnergy = 0;
    
    // Reset monthly on 1st
    // (In production, use RTC or NTP for proper date tracking)
  }
  lastDay = currentDay;
}
