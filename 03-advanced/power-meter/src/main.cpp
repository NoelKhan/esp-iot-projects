/**
 * Power Meter (PZEM-004T v3.0)
 * AC voltage, current, power, energy monitoring
 * Real-time dashboard, cost calculation
 */

#include <Arduino.h>
#include <PZEM004Tv30.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// PZEM on Serial2
PZEM004Tv30 pzem(Serial2, 16, 17);  // RX=16, TX=17

AsyncWebServer server(80);

float voltage = 0, current = 0, power = 0, energy = 0, frequency = 0, pf = 0;
float costPerKWh = 0.12;  // $ per kWh

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Power Meter</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#fbbf24,#f59e0b);padding:20px;border-radius:15px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:15px;margin:20px 0}
.card{background:#1a1a1a;padding:20px;border-radius:10px}
.value{font-size:32px;font-weight:bold;color:#fbbf24;margin:10px 0}
.label{color:#999;font-size:14px}
.power{font-size:64px;color:#10b981}
.warning{color:#ef4444}
button{background:#ef4444;color:#fff;border:none;padding:15px 30px;margin:10px;font-size:16px;border-radius:8px;cursor:pointer}
</style></head><body>
<div class="header"><h1>⚡ Power Meter</h1></div>
<div class="card"><div class="value power" id="power">--</div><div class="label">Power (W)</div></div>
<div class="grid">
  <div class="card"><div class="value" id="voltage">--</div><div class="label">Voltage (V)</div></div>
  <div class="card"><div class="value" id="current">--</div><div class="label">Current (A)</div></div>
  <div class="card"><div class="value" id="energy">--</div><div class="label">Energy (kWh)</div></div>
  <div class="card"><div class="value" id="frequency">--</div><div class="label">Frequency (Hz)</div></div>
  <div class="card"><div class="value" id="pf">--</div><div class="label">Power Factor</div></div>
  <div class="card"><div class="value" id="cost">--</div><div class="label">Cost ($)</div></div>
</div>
<button onclick="reset()">🔄 Reset Energy</button>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('power').textContent=d.power.toFixed(1);
    document.getElementById('voltage').textContent=d.voltage.toFixed(1);
    document.getElementById('current').textContent=d.current.toFixed(2);
    document.getElementById('energy').textContent=d.energy.toFixed(2);
    document.getElementById('frequency').textContent=d.frequency.toFixed(1);
    document.getElementById('pf').textContent=d.pf.toFixed(2);
    document.getElementById('cost').textContent=d.cost.toFixed(2);
    if(d.power>1500) document.getElementById('power').className='value power warning';
    else document.getElementById('power').className='value power';
  });
}
function reset(){fetch('/reset');}
setInterval(update,1000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n⚡ Power Meter\n");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    voltage = pzem.voltage();
    current = pzem.current();
    power = pzem.power();
    energy = pzem.energy();
    frequency = pzem.frequency();
    pf = pzem.pf();
    
    if (isnan(voltage)) voltage = 0;
    if (isnan(current)) current = 0;
    if (isnan(power)) power = 0;
    if (isnan(energy)) energy = 0;
    if (isnan(frequency)) frequency = 0;
    if (isnan(pf)) pf = 0;
    
    float cost = energy * costPerKWh;
    
    String json = "{\"voltage\":" + String(voltage, 1) + 
                  ",\"current\":" + String(current, 2) + 
                  ",\"power\":" + String(power, 1) + 
                  ",\"energy\":" + String(energy, 2) + 
                  ",\"frequency\":" + String(frequency, 1) + 
                  ",\"pf\":" + String(pf, 2) + 
                  ",\"cost\":" + String(cost, 2) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/reset", HTTP_GET, [](AsyncWebServerRequest *r){
    pzem.resetEnergy();
    Serial.println("🔄 Energy counter reset");
    r->send(200, "text/plain", "Reset");
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("✅ Monitoring...\n");
}

void loop() {
  static unsigned long lastPrint = 0;
  
  if (millis() - lastPrint >= 5000) {
    lastPrint = millis();
    
    voltage = pzem.voltage();
    current = pzem.current();
    power = pzem.power();
    energy = pzem.energy();
    
    if (!isnan(voltage)) {
      Serial.printf("⚡ %.1fV | %.2fA | %.1fW | %.2fkWh\n", 
        voltage, current, power, energy);
    } else {
      Serial.println("❌ PZEM communication error!");
    }
  }
  
  delay(100);
}

/*
 * PZEM-004T V3.0:
 * - Voltage: 80-260V AC
 * - Current: 0-100A
 * - Power: 0-22kW
 * - Energy: 0-9999.99 kWh
 * - Frequency: 45-65Hz
 * - Modbus RTU protocol
 * 
 * WIRING:
 * PZEM → ESP32
 * 5V  → 5V
 * GND → GND
 * TX  → GPIO16 (RX2)
 * RX  → GPIO17 (TX2)
 * 
 * AC WIRING (DANGEROUS!):
 * - Use certified electrician
 * - Turn off breaker first
 * - Wire in series with load
 * - Current transformer (CT) clips on line wire
 * - Never touch while powered!
 * 
 * SAFETY:
 * - Use isolation transformer for testing
 * - Proper enclosure required
 * - Ground all metal parts
 * - Fuse protection
 * - Follow electrical codes
 * 
 * MEASUREMENTS:
 * - Voltage: Direct measurement
 * - Current: CT (current transformer)
 * - Power: V × I × PF
 * - Energy: Integrated over time
 * - Power Factor: cos(φ)
 * 
 * APPLICATIONS:
 * - Home energy monitoring
 * - Appliance power usage
 * - Solar production tracking
 * - Electric bill estimation
 * - Load management
 * - Energy optimization
 * - Industrial monitoring
 * 
 * IMPROVEMENTS:
 * - Multiple circuits
 * - Time-of-use rates
 * - Peak demand tracking
 * - Historical trends
 * - Cost projections
 * - Smart alerts
 */
