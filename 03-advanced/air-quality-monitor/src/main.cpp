/**
 * Air Quality Monitor (PM2.5, CO2, VOC)
 * PMS5003 particle sensor and CCS811 gas sensor, shown on a web page
 * A value without a working sensor is shown as "--"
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

// PMS5003 particle sensor
#define PMS_RX 16  // To the sensor's TX
#define PMS_TX 17  // To the sensor's RX

// A reading older than this is not shown any more
const unsigned long READING_MAX_AGE = 10000;

// Readings. -1: no reading
volatile int pm25 = -1, pm10 = -1;
volatile int co2 = -1, tvoc = -1;
unsigned long lastParticles = 0, lastGas = 0;
bool gasSensorFound = false;

// Reads what the PMS5003 has sent. It sends 32 bytes about once a second: 0x42 0x4D, the length, 13 numbers and a checksum
void readParticles() {
  static uint8_t frame[32];
  static int got = 0;
  
  while (Serial2.available()) {
    uint8_t b = Serial2.read();
    if (got == 0 && b != 0x42) continue;
    if (got == 1 && b != 0x4D) {
      if (b != 0x42) got = 0;
      continue;
    }
    frame[got++] = b;
    if (got < 32) continue;
    got = 0;
    
    uint16_t sum = 0;
    for (int i = 0; i < 30; i++) sum += frame[i];
    if (frame[2] != 0 || frame[3] != 28 || sum != (frame[30] << 8 | frame[31])) continue;
    
    pm25 = frame[12] << 8 | frame[13];
    pm10 = frame[14] << 8 | frame[15];
    lastParticles = millis();
  }
  
  if (millis() - lastParticles > READING_MAX_AGE) pm25 = pm10 = -1;
}

void readGas() {
  if (gasSensorFound && ccs.available() && !ccs.readData()) {
    co2 = ccs.geteCO2();
    tvoc = ccs.getTVOC();
    lastGas = millis();
  }
  if (millis() - lastGas > READING_MAX_AGE) co2 = tvoc = -1;
}

// For the web page: the number, or null if there is no reading
String numberOrNull(int value) {
  return value < 0 ? String("null") : String(value);
}

int calculateAQI(int pm25) {
  // EPA AQI formula for PM2.5. The official AQI uses a 24-hour average, this uses the current reading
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
<div class="label">From the current PM2.5 reading, not the official 24-hour value</div>
<div class="grid">
  <div class="card"><div class="value" id="pm25">--</div><div class="label">PM2.5 µg/m³</div></div>
  <div class="card"><div class="value" id="pm10">--</div><div class="label">PM10 µg/m³</div></div>
  <div class="card"><div class="value" id="co2">--</div><div class="label">eCO₂ ppm (estimated)</div></div>
  <div class="card"><div class="value" id="tvoc">--</div><div class="label">TVOC ppb</div></div>
</div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('aqi').textContent=d.aqi??'--';
    document.getElementById('category').textContent=d.category;
    document.getElementById('pm25').textContent=d.pm25??'--';
    document.getElementById('pm10').textContent=d.pm10??'--';
    document.getElementById('co2').textContent=d.co2??'--';
    document.getElementById('tvoc').textContent=d.tvoc??'--';
    
    let aqiEl=document.getElementById('aqi');
    aqiEl.className='aqi ';
    if(d.aqi===null) aqiEl.className+='label';
    else if(d.aqi<=50) aqiEl.className+='good';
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
  
  Serial2.begin(9600, SERIAL_8N1, PMS_RX, PMS_TX);
  
  gasSensorFound = ccs.begin();
  Serial.println(gasSensorFound ? "✅ CCS811 ready" : "⚠️ CCS811 not found, no gas values");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    int particles = pm25;
    int aqi = particles < 0 ? -1 : calculateAQI(particles);
    String airQuality = aqi < 0 ? String("No particle sensor reading") : getAQICategory(aqi);
    
    String json = "{\"aqi\":" + numberOrNull(aqi) + 
                  ",\"category\":\"" + airQuality + 
                  "\",\"pm25\":" + numberOrNull(particles) +
                  ",\"pm10\":" + numberOrNull(pm10) +
                  ",\"co2\":" + numberOrNull(co2) +
                  ",\"tvoc\":" + numberOrNull(tvoc) + "}";
    r->send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("📱 Dashboard ready!\n");
}

void loop() {
  readParticles();
  readGas();
  delay(100);
}

/*
 * SENSORS:
 * - PMS5003: PM2.5, PM10 particles
 * - CCS811: TVOC, and a CO2 value estimated from it (not measured CO2)
 * 
 * WIRING:
 * PMS5003 VCC → 5V, GND → GND, TX → GPIO16, RX → GPIO17
 * CCS811  VCC → 3.3V, GND → GND, SDA → GPIO21, SCL → GPIO22, WAKE → GND
 * On boards with PSRAM (ESP32-CAM too) GPIO16 and GPIO17 are taken: change PMS_RX and PMS_TX.
 * 
 * The CCS811 needs about 20 minutes to warm up. Before that it reports 400 ppm and 0 ppb.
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
 * - Smart HVAC control
 * - Wildfire smoke detection
 */
