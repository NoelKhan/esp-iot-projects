/**
 * Energy Monitor (ACS712 Current Sensor)
 * AC current measurement, power calculation
 * Daily/monthly energy tracking
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

#define ACS712_PIN 34
#define VOLTAGE 230.0  // AC voltage (adjust for your region)

// ACS712-30A: 66 mV/A
// ACS712-20A: 100 mV/A
// ACS712-5A: 185 mV/A
#define SENSITIVITY 0.066  // For 30A model

AsyncWebServer server(80);
Preferences prefs;

float currentRMS = 0;
float power = 0;
float energyToday = 0;  // kWh
float costPerKWh = 0.12;

void measureCurrent() {
  const int numSamples = 1000;
  double sum = 0;         // Of the readings
  double squares = 0;     // Of their squares
  
  for (int i = 0; i < numSamples; i++) {
    int rawValue = analogRead(ACS712_PIN);
    float voltage = (rawValue / 4095.0) * 3.3;
    double current = voltage / SENSITIVITY;  // Still with the sensor's zero point in it
    sum += current;
    squares += current * current;
    delayMicroseconds(200);  // ~5kHz sampling
  }
  
  // Mains current swings evenly around the zero point, so the average of the readings is the zero point.
  // It is about 2.5V with a 5V supply, and different on every module
  double zero = sum / numSamples;
  currentRMS = sqrt(max(0.0, squares / numSamples - zero * zero));
  if (currentRMS < 0.1) currentRMS = 0;  // Noise threshold
  
  power = VOLTAGE * currentRMS;  // Assuming PF=1
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Energy Monitor</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#fbbf24,#f59e0b);padding:20px;border-radius:15px}
.power{font-size:72px;color:#fbbf24;font-weight:bold;margin:20px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:15px;margin:20px 0}
.card{background:#1a1a1a;padding:20px;border-radius:10px}
.value{font-size:32px;color:#10b981;font-weight:bold}
button{background:#ef4444;color:#fff;border:none;padding:15px 30px;margin:10px;font-size:16px;border-radius:8px;cursor:pointer}
</style></head><body>
<div class="header"><h1>⚡ Energy Monitor</h1></div>
<div class="power"><span id="power">0</span> W</div>
<div class="grid">
  <div class="card"><div class="value" id="current">0</div><div>Current (A)</div></div>
  <div class="card"><div class="value" id="energy">0</div><div>Today (kWh)</div></div>
  <div class="card"><div class="value" id="cost">$0</div><div>Cost Today</div></div>
</div>
<button onclick="reset()">🔄 Reset Today</button>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('power').textContent=d.power.toFixed(0);
    document.getElementById('current').textContent=d.current.toFixed(2);
    document.getElementById('energy').textContent=d.energy.toFixed(2);
    document.getElementById('cost').textContent='$'+d.cost.toFixed(2);
  });
}
function reset(){fetch('/reset').then(()=>update());}
setInterval(update,2000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n⚡ Energy Monitor\n");
  
  prefs.begin("energy", false);
  energyToday = prefs.getFloat("today", 0);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    float cost = energyToday * costPerKWh;
    
    String json = "{\"current\":" + String(currentRMS, 2) + 
                  ",\"power\":" + String(power, 1) + 
                  ",\"energy\":" + String(energyToday, 2) + 
                  ",\"cost\":" + String(cost, 2) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/reset", HTTP_GET, [](AsyncWebServerRequest *r){
    energyToday = 0;
    prefs.putFloat("today", 0);
    Serial.println("🔄 Energy counter reset");
    r->send(200, "text/plain", "Reset");
  });
  
  server.begin();
  Serial.println("📱 Monitor: http://" + WiFi.localIP().toString());
  Serial.println("✅ Monitoring...\n");
}

void loop() {
  static unsigned long lastMeasure = 0;
  static unsigned long lastSave = 0;
  
  if (millis() - lastMeasure >= 2000) {
    lastMeasure = millis();
    
    measureCurrent();
    
    // Accumulate energy (kWh)
    energyToday += (power / 1000.0) * (2.0 / 3600.0);  // 2 seconds in hours
    
    Serial.printf("⚡ %.2fA | %.1fW | %.2f kWh today\n", 
      currentRMS, power, energyToday);
  }
  
  // Save every 5 minutes
  if (millis() - lastSave >= 300000) {
    lastSave = millis();
    prefs.putFloat("today", energyToday);
  }
  
  delay(100);
}

/*
 * ACS712 CURRENT SENSOR:
 * - Hall effect sensor
 * - AC/DC current measurement (this sketch measures AC only)
 * - 5A, 20A, 30A models
 * - Analog output
 * 
 * WIRING:
 * VCC → 5V
 * GND → GND
 * OUT → GPIO34 (ADC)
 * 
 * AC WIRING (DANGEROUS!):
 * - Wire sensor in series with load
 * - Use certified electrician
 * - Proper insulation required
 * - Turn off breaker first!
 * 
 * CALIBRATION:
 * - Zero point: found by itself (2.5V for 5V supply)
 * - With a 5V supply, put a voltage divider before GPIO34: 10k from OUT to the pin, 10k from the pin to GND, and
 *   halve SENSITIVITY (0.033 for the 30A module). The ESP32 measures correctly only up to about
 *   2.45V, and the output is already 2.5V without any current: without a divider the values can be 5 to 25% wrong
 * - Without a divider the output also passes 3.3V, the most the pin may see, at about 12A peak (30A module)
 * - No load: Should read ~0A
 * - Adjust SENSITIVITY if needed
 * - Test with known load
 * 
 * MEASUREMENT:
 * - RMS current calculation
 * - Power = Voltage × Current
 * - Energy = Power × Time
 * - Assumes power factor = 1
 * 
 * ACCURACY:
 * - ±1.5% at 25°C
 * - Temperature dependent
 * - Best for loads > 100W
 * - Noise filtering needed
 * 
 * APPLICATIONS:
 * - Appliance monitoring
 * - Solar production
 * - EV charging
 * - Circuit breaker backup
 * - Load management
 * - Energy audit
 */
