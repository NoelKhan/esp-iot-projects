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

// loop() reads the sensors, the web page only shows the last values. NAN: no reading
float temp = NAN, humidity = NAN, pressure = NAN, light = NAN, soil = NAN;
bool hasBmp = false, hasLightMeter = false;

void readSensors() {
  temp = dht.readTemperature();
  humidity = dht.readHumidity();
  if (hasBmp) pressure = bmp.readPressure() / 100.0;
  if (hasLightMeter) light = lightMeter.readLightLevel();
  soil = map(analogRead(SOIL_PIN), 4095, 0, 0, 100);
}

String jsonNumber(float value) {
  return isnan(value) ? String("null") : String(value);
}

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
const show=(value,digits)=>value===null?'--':value.toFixed(digits);  // null: no reading
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('temp').textContent=show(d.temp,1);
    document.getElementById('hum').textContent=show(d.humidity,0);
    document.getElementById('pres').textContent=show(d.pressure,0);
    document.getElementById('light').textContent=show(d.light,0);
    document.getElementById('soil').textContent=show(d.soil,0);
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
  
  hasBmp = bmp.begin(0x76);
  if (!hasBmp) Serial.println("⚠️ BMP280 not found");
  hasLightMeter = lightMeter.begin();
  if (!hasLightMeter) Serial.println("⚠️ BH1750 not found");
  
  pinMode(SOIL_PIN, INPUT);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ IP: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    String json = "{\"temp\":" + jsonNumber(temp) + ",\"humidity\":" + jsonNumber(humidity) + 
                  ",\"pressure\":" + jsonNumber(pressure) + ",\"light\":" + jsonNumber(light) + 
                  ",\"soil\":" + jsonNumber(soil) + "}";
    r->send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("📱 Dashboard ready!\n");
}

void loop() {
  readSensors();
  delay(2000);  // The DHT22 has a new value every 2 seconds
}
