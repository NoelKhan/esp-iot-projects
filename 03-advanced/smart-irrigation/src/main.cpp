/**
 * Smart Irrigation System
 * Soil moisture sensor, rain sensor, automatic and manual watering
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <atomic>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

#define SOIL_PIN 34     // Soil moisture analog
#define PUMP_PIN 25     // Water pump relay
#define RAIN_PIN 26     // Rain sensor

AsyncWebServer server(80);

// Soil sensor calibration: write down the raw value in dry air and in a glass of water
const int SOIL_AIR = 3500;
const int SOIL_WATER = 1500;
const int RAW_MIN = 300, RAW_MAX = 3900;      // outside this the sensor is unplugged or shorted

// Watering limits
const int RUN_MS = 30000;                     // one automatic run
const int MAX_RUN_MS = 120000;                // longest run anyone can ask for
const unsigned long SOAK_MS = 10 * 60000UL;   // wait after an automatic run, so the water reaches the sensor
const int MIN_RISE = 3;                       // % the soil must get wetter after a run...
const int MAX_DRY_RUNS = 3;                   // ...or auto mode gives up after this many runs
const int MAX_RUNS_PER_DAY = 20;              // automatic runs in 24 hours
const unsigned long DAY_MS = 24 * 3600000UL;

Preferences prefs;

// Shared with the web task, which never touches the pump: it leaves the latest request here for loop()
const int NO_REQUEST = -1, STOP_REQUEST = 0;  // anything above 0 is a run time in ms
std::atomic<int> request{NO_REQUEST};
std::atomic<uint32_t> stops{0};               // a start sent before the last Stop is out of date
std::atomic<bool> autoMode{true};             // Stop switches it off, and it is remembered after a restart
std::atomic<int> moistureThreshold{40};       // Water when below this %
std::atomic<const char*> note{""};

// Used by loop(), only read by the web task
bool rainDetected = false;
bool sensorOk = false;
int soilMoisture = 0;
bool pumpRunning = false;
unsigned long pumpStartTime = 0;
int wateringDuration = RUN_MS;

// Dry = 0%, Wet = 100%
void readSensors() {
  int raw = analogRead(SOIL_PIN);
  sensorOk = raw >= RAW_MIN && raw <= RAW_MAX;
  soilMoisture = constrain(map(raw, SOIL_AIR, SOIL_WATER, 0, 100), 0, 100);
  rainDetected = digitalRead(RAIN_PIN) == LOW;
}

// These two are called from loop() only
void startPump(int duration) {
  pumpRunning = true;
  pumpStartTime = millis();
  wateringDuration = duration;
  digitalWrite(PUMP_PIN, HIGH);
  Serial.printf("💧 Pump started for %ds\n", duration / 1000);
}

void stopPump(const char* why) {
  digitalWrite(PUMP_PIN, LOW);
  if (pumpRunning) Serial.printf("🛑 Pump stopped: %s\n", why);
  pumpRunning = false;
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Irrigation</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#10b981,#3b82f6);padding:20px;border-radius:15px}
.moisture{font-size:64px;color:#10b981;margin:20px;font-weight:bold}
.dry{color:#ef4444}
.wet{color:#3b82f6}
button{background:#10b981;color:#000;border:none;padding:15px 30px;margin:10px;font-size:16px;border-radius:10px;cursor:pointer}
.stop{background:#ef4444}
.controls{margin:30px 0}
input{padding:10px;font-size:16px;margin:10px}
.status{background:#1a1a1a;padding:20px;border-radius:10px;margin:20px 0}
</style></head><body>
<div class="header"><h1>🌱 Smart Irrigation</h1></div>
<div class="moisture" id="moisture">--</div>
<div id="status">Checking...</div>
<div id="note" class="dry"></div>
<div class="controls">
  <button onclick="water(30)">💧 Water 30s</button>
  <button onclick="water(60)">💧 Water 60s</button>
  <button class="stop" onclick="stop()">🛑 Stop</button>
  <br>
  <label>Threshold: <input type="number" id="threshold" value="40" min="5" max="80">%</label>
  <button onclick="setThreshold()">Set</button>
  <br>
  <label><input type="checkbox" id="auto" onchange="setAuto(this.checked)"> Auto Mode</label>
</div>
<div class="status" id="info"></div>
<script>
let stops='';
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    stops=d.stops;
    let m=document.getElementById('moisture');
    m.textContent=d.sensor?d.moisture+'%':'no sensor';
    m.className='moisture '+(d.moisture<d.threshold?'dry':'wet');
    document.getElementById('auto').checked=d.auto;
    document.getElementById('note').textContent=d.note;
    document.getElementById('status').textContent=
      (d.rain?'⛈️ Rain - ':'')+(d.pump?'💧 Watering...':'Ready');
    document.getElementById('info').innerHTML=
      `🌍 Soil: ${d.moisture}%<br>🎯 Threshold: ${d.threshold}%<br>
       ⛈️ Rain: ${d.rain?'Yes':'No'}<br>🤖 Auto: ${d.auto?'ON':'OFF'}`;
  }).catch(()=>{document.getElementById('status').textContent='No answer from the board. The values shown are old.';});
}
function send(url){
  return fetch(url).then(r=>r.text().then(t=>{if(!r.ok) alert(t);update();}));
}
function start(url){send(url+'&stops='+stops).catch(()=>alert('The request did not reach the board.'));}
function water(s){start('/pump?duration='+s*1000);}
function stop(){
  fetch('/pump?duration=0').then(r=>{if(!r.ok) throw 0;update();})
    .catch(()=>alert('STOP DID NOT REACH THE BOARD. Unplug the pump.'));
}
function setAuto(on){
  if(on) start('/settings?auto=1');
  else send('/settings?auto=0').catch(()=>alert('AUTO MODE IS STILL ON: the request did not reach the board.'));
}
function setThreshold(){
  let val=document.getElementById('threshold').value;
  send('/settings?threshold='+encodeURIComponent(val)).catch(()=>alert('The request did not reach the board.'));
}
setInterval(update,2000);
update();
</script></body></html>
)rawliteral";

// The whole text must be a number from 0 to max. Returns -1 if not.
int parseNumber(const String& text, int max) {
  if (text.length() == 0) return -1;
  int value = 0;
  for (size_t i = 0; i < text.length(); i++) {
    if (text[i] < '0' || text[i] > '9') return -1;
    value = value * 10 + (text[i] - '0');
    if (value > max) return -1;
  }
  return value;
}

// The page sends the Stop count it last saw, so a start delayed on the network cannot undo a Stop.
bool sentBeforeStop(AsyncWebServerRequest *r) {
  return r->hasParam("stops") && r->getParam("stops")->value() != String(stops.load());
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n🌱 Smart Irrigation\n");
  
  pinMode(SOIL_PIN, INPUT);
  digitalWrite(PUMP_PIN, LOW);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(RAIN_PIN, INPUT_PULLUP);
  readSensors();
  
  prefs.begin("irrigation", false);
  autoMode = prefs.getBool("auto", true);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    String json = "{\"moisture\":" + String(soilMoisture) +
                  ",\"sensor\":" + String(sensorOk) +
                  ",\"threshold\":" + String(moistureThreshold.load()) +
                  ",\"pump\":" + String(pumpRunning) +
                  ",\"rain\":" + String(rainDetected) +
                  ",\"auto\":" + String(autoMode.load()) +
                  ",\"note\":\"" + note.load() + "\"" +
                  ",\"stops\":" + String(stops.load()) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/pump", HTTP_GET, [](AsyncWebServerRequest *r){
    int duration = r->hasParam("duration") ? parseNumber(r->getParam("duration")->value(), MAX_RUN_MS) : -1;
    if (duration < 0) {
      r->send(400, "text/plain", "Duration must be a number of ms from 0 to " + String(MAX_RUN_MS));
    } else if (duration == 0) {
      stops++;
      autoMode = false;
      note = "Stopped. Auto mode stays off until you switch it on.";
      request = STOP_REQUEST;
      r->send(200, "text/plain", "OK");
    } else if (sentBeforeStop(r)) {
      r->send(409, "text/plain", "Stop was pressed after this request was sent. Press Water again.");
    } else if (rainDetected) {
      r->send(409, "text/plain", "Rain detected, not watering");
    } else {
      request = duration;
      r->send(200, "text/plain", "OK");
    }
  });
  
  server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *r){
    int threshold = 0, automatic = 0;
    if (r->hasParam("threshold")) threshold = parseNumber(r->getParam("threshold")->value(), 80);
    if (r->hasParam("auto")) automatic = parseNumber(r->getParam("auto")->value(), 1);
    if ((r->hasParam("threshold") && threshold < 5) || automatic < 0) {
      r->send(400, "text/plain", "Threshold must be 5 to 80, auto must be 0 or 1");
      return;
    }
    if (automatic == 1 && sentBeforeStop(r)) {
      r->send(409, "text/plain", "Stop was pressed after this request was sent. Switch auto mode on again.");
      return;
    }
    if (r->hasParam("threshold")) moistureThreshold = threshold;
    if (r->hasParam("auto")) {
      note = "";
      autoMode = automatic == 1;
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Dashboard ready!\n");
}

void giveUp(const char* why) {
  autoMode = false;
  note = why;
  Serial.printf("⚠️ %s\n", why);
}

// Once a second while auto mode is on and the pump is off
void autoWater() {
  static unsigned long lastRun = 0, dayStart = 0;
  static int runsToday = 0, dryRuns = 0, moistureBefore = 0;
  static bool waited = false, checkRise = false, wasOn = false;
  
  if (!autoMode) {
    wasOn = false;
    return;
  }
  if (!wasOn) {  // just switched on: wait a minute, then start judging the soil afresh
    wasOn = true;
    waited = checkRise = false;
    dryRuns = 0;
    lastRun = millis();
  }
  if (millis() - lastRun < (waited ? SOAK_MS : 60000)) return;
  
  if (!sensorOk) return;  // unplugged or shorted sensor: never water on its word
  if (checkRise) {
    checkRise = false;
    if (soilMoisture >= moistureBefore + MIN_RISE) dryRuns = 0;
    else if (++dryRuns >= MAX_DRY_RUNS) {
      giveUp("Auto mode off: watering did not make the soil wetter. Check the sensor, the pump and the tank.");
      return;
    }
  }
  if (rainDetected || soilMoisture >= moistureThreshold) return;
  
  if (runsToday == 0 || millis() - dayStart >= DAY_MS) {
    dayStart = millis();
    runsToday = 0;
  }
  if (runsToday >= MAX_RUNS_PER_DAY) return;
  runsToday++;
  moistureBefore = soilMoisture;
  checkRise = waited = true;
  lastRun = millis();
  Serial.printf("🌵 Soil dry (%d%%), starting irrigation\n", soilMoisture);
  startPump(RUN_MS);
}

void loop() {
  static unsigned long lastRead = 0;
  static bool savedAuto = autoMode;
  
  if (millis() - lastRead >= 1000) {
    lastRead = millis();
    readSensors();
    if (!pumpRunning) autoWater();
  }
  
  // After the automatic decision, so that a Stop always has the last word
  int wanted = request.exchange(NO_REQUEST);
  if (wanted == STOP_REQUEST) stopPump("stop pressed");
  else if (wanted > 0) startPump(wanted);
  
  if (pumpRunning && rainDetected) stopPump("rain");
  if (pumpRunning && millis() - pumpStartTime >= (unsigned long)wateringDuration) stopPump("time is up");
  if (!pumpRunning) digitalWrite(PUMP_PIN, LOW);
  
  if (savedAuto != autoMode) {
    savedAuto = autoMode;
    prefs.putBool("auto", savedAuto);
  }
  delay(20);
}

/*
 * SENSORS:
 * - Capacitive soil moisture (better than resistive)
 * - Rain sensor (YL-83)
 * - Temperature/humidity (optional)
 * 
 * PUMP:
 * - 12V DC water pump
 * - Relay module (5V)
 * - Check flow rate
 * - Add water level sensor
 * 
 * IMPROVEMENTS:
 * - Solar power
 * - Water level monitoring
 * - Fertilizer injection
 * - Multiple zones
 * - Evapotranspiration calculation
 * - Smart scheduling
 * 
 * APPLICATIONS:
 * - Home garden
 * - Greenhouse
 * - Agriculture
 * - Indoor plants
 * - Rooftop garden
 */
