/**
 * Multi-Sensor Hub
 * Combines multiple sensors with unified dashboard
 * DHT22, BMP280, BH1750, soil moisture
 */

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <DHT.h>
#include <BH1750.h>

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define SOIL_PIN 34

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_BMP280 bmp;
BH1750 lightMeter;
AsyncWebServer server(80);

float temp = 0, humidity = 0, pressure = 0, light = 0, soil = 0;

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sensor Hub</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;margin:0}
.header{background:linear-gradient(135deg,#10b981,#3b82f6);padding:20px;text-align:center}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:15px;padding:20px}
.card{background:#1a1a1a;padding:20px;border-radius:15px;text-align:center}
.value{font-size:36px;font-weight:bold;color:#10b981;margin:10px 0}
.label{color:#999;font-size:14px}
</style></head><body>
<div class="header"><h1>🌡️ Multi-Sensor Hub</h1></div>
<div class="grid">
  <div class="card"><div class="value" id="temp">--</div><div class="label">Temperature °C</div></div>
  <div class="card"><div class="value" id="hum">--</div><div class="label">Humidity %</div></div>
  <div class="card"><div class="value" id="pres">--</div><div class="label">Pressure hPa</div></div>
  <div class="card"><div class="value" id="light">--</div><div class="label">Light lux</div></div>
  <div class="card"><div class="value" id="soil">--</div><div class="label">Soil %</div></div>
</div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('temp').textContent=d.temp.toFixed(1);
    document.getElementById('hum').textContent=d.humidity.toFixed(0);
    document.getElementById('pres').textContent=d.pressure.toFixed(0);
    document.getElementById('light').textContent=d.light.toFixed(0);
    document.getElementById('soil').textContent=d.soil.toFixed(0);
  });
}
setInterval(update,2000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🌡️ Multi-Sensor Hub\n");
  
  Wire.begin();
  dht.begin();
  
  if (!bmp.begin(0x76)) Serial.println("⚠️ BMP280 not found");
  if (!lightMeter.begin()) Serial.println("⚠️ BH1750 not found");
  
  pinMode(SOIL_PIN, INPUT);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ IP: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    temp = dht.readTemperature();
    humidity = dht.readHumidity();
    pressure = bmp.readPressure() / 100.0;
    light = lightMeter.readLightLevel();
    soil = map(analogRead(SOIL_PIN), 4095, 0, 0, 100);
    
    String json = "{\"temp\":" + String(temp) + ",\"humidity\":" + String(humidity) + 
                  ",\"pressure\":" + String(pressure) + ",\"light\":" + String(light) + 
                  ",\"soil\":" + String(soil) + "}";
    r->send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("📱 Dashboard ready!\n");
}

void loop() {
  delay(1000);
}
