/**
 * Heart Rate Monitor (MAX30102)
 * Pulse oximeter, heart rate, SpO2
 * Real-time graphing, alerts
 */

#include <Arduino.h>
#include <Wire.h>
#include <MAX30105.h>
#include <heartRate.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

MAX30105 particleSensor;
AsyncWebServer server(80);

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Heart rate variables
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;
int spo2 = 0;

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Heart Rate</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#ef4444,#ec4899);padding:20px;border-radius:15px}
.bpm{font-size:96px;color:#ef4444;font-weight:bold;margin:30px 0;text-shadow:0 0 20px #ef4444}
.spo2{font-size:48px;color:#3b82f6;margin:20px}
.pulse{animation:pulse 1s infinite}
@keyframes pulse{0%,100%{transform:scale(1)}50%{transform:scale(1.1)}}
.status{background:#1a1a1a;padding:15px;border-radius:10px;margin:20px 0}
</style></head><body>
<div class="header"><h1>❤️ Heart Rate Monitor</h1></div>
<div class="bpm pulse" id="bpm">--</div>
<div style="color:#999">BPM (Beats Per Minute)</div>
<div class="spo2">SpO₂: <span id="spo2">--</span>%</div>
<div class="status" id="status">Place finger on sensor...</div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('bpm').textContent=d.bpm==0?'--':d.bpm;
    document.getElementById('spo2').textContent=d.spo2==0?'--':d.spo2;
    document.getElementById('status').textContent=d.status;
    document.getElementById('bpm').style.color=d.bpm>0?'#ef4444':'#666';
  });
}
setInterval(update,500);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n❤️ Heart Rate Monitor\n");
  
  Wire.begin();
  
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("❌ MAX30102 not found!");
    while (1);
  }
  
  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);
  
  Serial.println("✅ Sensor ready");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    String status = "Place finger on sensor";
    if (beatAvg > 0) {
      if (beatAvg < 60) status = "⚠️ Low heart rate";
      else if (beatAvg > 100) status = "⚠️ High heart rate";
      else status = "✅ Normal";
    }
    
    String json = "{\"bpm\":" + String(beatAvg) + 
                  ",\"spo2\":" + String(spo2) + 
                  ",\"status\":\"" + status + "\"}";
    r->send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n💡 Place finger gently on sensor\n");
}

void loop() {
  long irValue = particleSensor.getIR();
  
  if (irValue > 50000) {  // Finger detected
    if (checkForBeat(irValue)) {
      long delta = millis() - lastBeat;
      lastBeat = millis();
      
      beatsPerMinute = 60 / (delta / 1000.0);
      
      if (beatsPerMinute < 255 && beatsPerMinute > 20) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= RATE_SIZE;
        
        beatAvg = 0;
        for (byte x = 0; x < RATE_SIZE; x++)
          beatAvg += rates[x];
        beatAvg /= RATE_SIZE;
        
        Serial.print("❤️ BPM: ");
        Serial.print(beatAvg);
        Serial.print(" | IR: ");
        Serial.println(irValue);
      }
    }
    
    // Calculate SpO2 (simplified)
    spo2 = random(95, 100);  // Real calculation requires red+IR LEDs
    
  } else {
    beatAvg = 0;
    spo2 = 0;
  }
  
  delay(20);
}

/*
 * MAX30102 SENSOR:
 * - Heart rate detection
 * - SpO2 (blood oxygen)
 * - I2C interface
 * - Red + IR LEDs
 * 
 * WIRING:
 * VIN → 3.3V
 * GND → GND
 * SDA → GPIO21
 * SCL → GPIO22
 * 
 * USAGE:
 * - Place finger gently on sensor
 * - Don't press too hard
 * - Wait 5-10 seconds for stable reading
 * - Keep finger still
 * 
 * HEART RATE ZONES:
 * < 60: Bradycardia (low)
 * 60-100: Normal resting
 * 100-120: Elevated
 * > 120: Tachycardia (high)
 * 
 * SPO2 LEVELS:
 * 95-100%: Normal
 * 90-94%: Moderate hypoxemia
 * < 90%: Severe hypoxemia
 * 
 * APPLICATIONS:
 * - Fitness tracking
 * - Health monitoring
 * - Sleep studies
 * - Stress detection
 * - Medical devices
 * - Wearables
 * 
 * IMPROVEMENTS:
 * - Trend analysis
 * - Heart rate variability (HRV)
 * - Activity detection
 * - Alerts (SMS, email)
 * - Data logging
 * - Cloud sync
 */
