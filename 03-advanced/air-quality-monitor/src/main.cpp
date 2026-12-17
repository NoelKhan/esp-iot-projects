/**
 * Air Quality Monitor (PM2.5, CO2, VOC)
 * PMS5003, MH-Z19, CCS811 sensors
 * AQI calculation, alerts, trending
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <Adafruit_CCS811.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

Adafruit_CCS811 ccs;
AsyncWebServer server(80);

// Readings
int pm25 = 0, pm10 = 0;
int co2 = 400, tvoc = 0;
String airQuality = "Good";

int calculateAQI(int pm25) {
  // EPA AQI formula for PM2.5
  if (pm25 <= 12) return map(pm25, 0, 12, 0, 50);
  else if (pm25 <= 35) return map(pm25, 12, 35, 51, 100);
  else if (pm25 <= 55) return map(pm25, 35, 55, 101, 150);
  else if (pm25 <= 150) return map(pm25, 55, 150, 151, 200);
  else if (pm25 <= 250) return map(pm25, 150, 250, 201, 300);
  else return map(pm25, 250, 500, 301, 500);
}

String getAQICategory(int aqi) {
  if (aqi <= 50) return "Good";
  else if (aqi <= 100) return "Moderate";
  else if (aqi <= 150) return "Unhealthy (Sensitive)";
  else if (aqi <= 200) return "Unhealthy";
  else if (aqi <= 300) return "Very Unhealthy";
  else return "Hazardous";
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Air Quality</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#10b981,#3b82f6);padding:20px;border-radius:15px;margin-bottom:20px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:15px;margin:20px 0}
.card{background:#1a1a1a;padding:20px;border-radius:10px}
.value{font-size:32px;font-weight:bold;color:#10b981;margin:10px 0}
.label{color:#999;font-size:14px}
.aqi{font-size:64px;margin:20px}
.good{color:#10b981}
.moderate{color:#fbbf24}
.unhealthy{color:#f59e0b}
.bad{color:#ef4444}
</style></head><body>
<div class="header"><h1>🌬️ Air Quality Monitor</h1></div>
<div class="aqi good" id="aqi">--</div>
<h2 id="category">Checking...</h2>
<div class="grid">
  <div class="card"><div class="value" id="pm25">--</div><div class="label">PM2.5 µg/m³</div></div>
  <div class="card"><div class="value" id="pm10">--</div><div class="label">PM10 µg/m³</div></div>
  <div class="card"><div class="value" id="co2">--</div><div class="label">CO₂ ppm</div></div>
  <div class="card"><div class="value" id="tvoc">--</div><div class="label">TVOC ppb</div></div>
</div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('aqi').textContent=d.aqi;
    document.getElementById('category').textContent=d.category;
    document.getElementById('pm25').textContent=d.pm25;
    document.getElementById('pm10').textContent=d.pm10;
    document.getElementById('co2').textContent=d.co2;
    document.getElementById('tvoc').textContent=d.tvoc;
    
    let aqiEl=document.getElementById('aqi');
    aqiEl.className='aqi ';
    if(d.aqi<=50) aqiEl.className+='good';
    else if(d.aqi<=100) aqiEl.className+='moderate';
    else if(d.aqi<=150) aqiEl.className+='unhealthy';
    else aqiEl.className+='bad';
  });
}
setInterval(update,5000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🌬️ Air Quality Monitor\n");
  
  Wire.begin();
  
  if (!ccs.begin()) {
    Serial.println("⚠️ CCS811 not found");
  } else {
    Serial.println("✅ CCS811 ready");
    while(!ccs.available());
  }
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    if(ccs.available()){
      if(!ccs.readData()){
        co2 = ccs.geteCO2();
        tvoc = ccs.getTVOC();
      }
    }
    
    // Simulate PM sensor (replace with actual PMS5003 reading)
    pm25 = random(0, 50);
    pm10 = random(10, 100);
    
    int aqi = calculateAQI(pm25);
    airQuality = getAQICategory(aqi);
    
    String json = "{\"aqi\":" + String(aqi) + 
                  ",\"category\":\"" + airQuality + 
                  "\",\"pm25\":" + String(pm25) +
                  ",\"pm10\":" + String(pm10) +
                  ",\"co2\":" + String(co2) +
                  ",\"tvoc\":" + String(tvoc) + "}";
    r->send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("📱 Dashboard ready!\n");
}

void loop() {
  delay(1000);
}

/*
 * SENSORS:
 * - PMS5003: PM2.5, PM10 particles
 * - MH-Z19B: CO2 (400-5000 ppm)
 * - CCS811: CO2 equivalent, TVOC
 * - BME680: Temperature, humidity, gas
 * 
 * AQI LEVELS:
 * 0-50: Good (Green)
 * 51-100: Moderate (Yellow)
 * 101-150: Unhealthy for Sensitive (Orange)
 * 151-200: Unhealthy (Red)
 * 201-300: Very Unhealthy (Purple)
 * 301-500: Hazardous (Maroon)
 * 
 * APPLICATIONS:
 * - Home air quality
 * - Office monitoring
 * - Schools/hospitals
 * - Industrial safety
 * - Smart HVAC control
 * - Wildfire smoke detection
 */
