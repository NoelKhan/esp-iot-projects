/**
 * Heart Rate Monitor (MAX30102)
 * Heart rate from a finger on the sensor, shown on a web page
 * A hobby project, not a medical device. It does not measure blood oxygen (SpO2).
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
byte beatsCounted = 0;
unsigned long lastBeat = 0;  // 0: no beat yet
int beatAvg = 0;             // 0: no reading
bool fingerOn = false;

void clearReading() {
  rateSpot = 0;
  beatsCounted = 0;
  lastBeat = 0;
  beatAvg = 0;
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Heart Rate</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#ef4444,#ec4899);padding:20px;border-radius:15px}
.bpm{font-size:96px;color:#ef4444;font-weight:bold;margin:30px 0;text-shadow:0 0 20px #ef4444}
.pulse{animation:pulse 1s infinite}
@keyframes pulse{0%,100%{transform:scale(1)}50%{transform:scale(1.1)}}
.status{background:#1a1a1a;padding:15px;border-radius:10px;margin:20px 0}
</style></head><body>
<div class="header"><h1>❤️ Heart Rate Monitor</h1></div>
<div class="bpm pulse" id="bpm">--</div>
<div style="color:#999">BPM (Beats Per Minute)</div>
<div class="status" id="status">Place finger on sensor...</div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('bpm').textContent=d.bpm==0?'--':d.bpm;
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
    String status = fingerOn ? "Measuring, keep still..." : "Place finger on sensor";
    if (beatAvg > 0) {
      if (beatAvg < 60) status = "⚠️ Low heart rate";
      else if (beatAvg > 100) status = "⚠️ High heart rate";
      else status = "✅ Normal";
    }
    
    String json = "{\"bpm\":" + String(beatAvg) + 
                  ",\"status\":\"" + status + "\"}";
    r->send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n💡 Place finger gently on sensor\n");
}

void loop() {
  long irValue = particleSensor.getIR();
  
  fingerOn = irValue > 50000;
  
  if (!fingerOn) {
    clearReading();
  } else if (checkForBeat(irValue)) {
    unsigned long now = millis();
    float beatsPerMinute = lastBeat ? 60000.0 / (now - lastBeat) : 0;
    lastBeat = now;
    
    if (beatsPerMinute < 255 && beatsPerMinute > 20) {
      rates[rateSpot++] = (byte)beatsPerMinute;
      rateSpot %= RATE_SIZE;
      if (beatsCounted < RATE_SIZE) beatsCounted++;
      
      if (beatsCounted == RATE_SIZE) {  // An average of fewer beats would show a false low value
        int sum = 0;
        for (byte x = 0; x < RATE_SIZE; x++) sum += rates[x];
        beatAvg = sum / RATE_SIZE;
        
        Serial.print("❤️ BPM: ");
        Serial.print(beatAvg);
        Serial.print(" | IR: ");
        Serial.println(irValue);
      }
    }
  } else if (lastBeat && millis() - lastBeat > 5000) {
    clearReading();  // No beat for 5 seconds: do not keep showing the old value
  }
  
  delay(20);
}

/*
 * MAX30102 SENSOR:
 * - Heart rate detection
 * - I2C interface
 * - Red + IR LEDs
 * 
 * BLOOD OXYGEN (SpO2):
 * - Not measured here. It needs the red and the IR signal together, and a calibration
 *   against a medical device. Do not use this sketch to judge anybody's health.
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
 * APPLICATIONS:
 * - Fitness tracking
 * - Stress detection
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
