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
const int MAX_SPREAD = 300;                   // raw values that differ more than this within 10 s: loose or unplugged

// Watering limits
const int RUN_MS = 30000;                     // one automatic run
const int MAX_RUN_MS = 120000;                // longest run anyone can ask for
const unsigned long SOAK_MS = 10 * 60000UL;   // wait after an automatic run, so the water reaches the sensor
const int MIN_RISE = 3;                       // % the soil must get wetter after a run...
const int MAX_DRY_RUNS = 3;                   // ...or auto mode gives up after this many runs
const int MAX_RUNS_PER_DAY = 20;              // automatic runs in any 24 hours
const unsigned long DAY_MS = 24 * 3600000UL;
const unsigned long SAVE_MS = 6 * 3600000UL;  // without a new run, save the age of the old ones this often

Preferences prefs;

// Shared with the web task, which never touches the pump: it leaves the latest request here for loop()
const int NO_REQUEST = -1, STOP_REQUEST = 0;  // anything above 0 is a run time in ms
std::atomic<int> request{NO_REQUEST};
std::atomic<uint32_t> stops{0};               // a start sent before the last Stop is out of date. Random at boot
std::atomic<bool> autoMode{true};             // Stop switches it off, and it is remembered after a restart
std::atomic<int> moistureThreshold{40};       // Water when below this %
std::atomic<const char*> note{""};
std::atomic<bool> notSaved{false};            // the flash did not take the last change of autoMode

// Used by loop(), only read by the web task
bool rainDetected = false;
bool sensorOk = false;
int soilMoisture = 0;
bool pumpRunning = false;
unsigned long pumpStartTime = 0;
int wateringDuration = RUN_MS;
bool savedAuto = true;                        // what the flash holds

// Automatic runs. This is also kept in flash and saved before each run, because the pump itself can reset
// the board (a sagging supply, the kick of the relay). Changing MAX_RUNS_PER_DAY starts the count again.
struct History {
  uint32_t age[MAX_RUNS_PER_DAY];             // ms since each run of the last 24 hours, oldest first
  uint8_t runs;
  uint8_t dryRuns;
};
unsigned long runAt[MAX_RUNS_PER_DAY];        // millis() of each run of the last 24 hours, oldest first
int runs = 0;
int dryRuns = 0;                              // runs in a row without wetter soil. A new run counts until it is checked
int savedDryRuns = 0;                         // what the flash holds
unsigned long historySaved = 0;
bool autoWasOn = false, checkRise = false;
unsigned long waitSince = 0, waitMs = 60000;  // automatic watering waits this long

// Nobody knows how long the board was without power, so after a restart a run can look newer than it is, never older
bool saveHistory() {
  History h = {};
  for (int i = 0; i < runs; i++) h.age[i] = millis() - runAt[i];
  h.runs = runs;
  h.dryRuns = dryRuns;
  if (prefs.putBytes("history", &h, sizeof(h)) != sizeof(h)) return false;
  savedDryRuns = dryRuns;
  historySaved = millis();
  return true;
}

void loadHistory() {
  History h;
  runs = dryRuns = savedDryRuns = 0;
  if (prefs.getBytes("history", &h, sizeof(h)) != sizeof(h) || h.runs > MAX_RUNS_PER_DAY) return;
  for (int i = 0; i < h.runs; i++) runAt[i] = millis() - h.age[i];
  runs = h.runs;
  dryRuns = savedDryRuns = h.dryRuns;
}

// Dry = 0%, Wet = 100%, average of the last 10 seconds. Called once a second: takes 10 samples over 20 ms, so that
// mains hum on an unplugged pin shows up as jumping values.
void readSensors() {
  static int samples[100];
  static int next = 0;
  static bool full = false;
  for (int i = 0; i < 10; i++) {
    samples[next++] = analogRead(SOIL_PIN);
    delay(2);
  }
  if (next == 100) {
    next = 0;
    full = true;
  }
  int lowest = 4095, highest = 0, count = full ? 100 : next;
  long sum = 0;
  for (int i = 0; i < count; i++) {
    lowest = min(lowest, samples[i]);
    highest = max(highest, samples[i]);
    sum += samples[i];
  }
  sensorOk = full && lowest >= RAW_MIN && highest <= RAW_MAX && highest - lowest <= MAX_SPREAD;
  soilMoisture = constrain(map(sum / count, SOIL_AIR, SOIL_WATER, 0, 100), 0, 100);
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
let stops='',poll=null;
// Gives up after 3 s, so a board that says nothing counts as an error
function ask(url,c=new AbortController()){
  let timer=setTimeout(()=>c.abort(),3000);
  return fetch(url,{signal:c.signal}).then(r=>r.text().then(t=>({ok:r.ok,text:t}))).finally(()=>clearTimeout(timer));
}
// One status request at a time. Its answer is dropped when a button was pressed meanwhile.
function cancelPoll(){if(poll) poll.abort();poll=null;}
function update(){
  if(poll) return;
  let mine=poll=new AbortController();
  ask('/data',mine).then(r=>{
    if(poll!==mine) return;
    let d=JSON.parse(r.text);
    stops=d.stops;
    let m=document.getElementById('moisture');
    m.textContent=d.sensor?d.moisture+'%':'no steady reading';
    m.className='moisture '+(d.moisture<d.threshold?'dry':'wet');
    document.getElementById('auto').checked=d.auto;
    document.getElementById('note').textContent=d.note;
    document.getElementById('status').textContent=
      (d.rain?'⛈️ Rain - ':'')+(d.pump?'💧 Watering...':'Ready');
    document.getElementById('info').innerHTML=
      `🌍 Soil: ${d.sensor?d.moisture+'%':'no steady reading'}<br>🎯 Threshold: ${d.threshold}%<br>
       ⛈️ Rain: ${d.rain?'Yes':'No'}<br>🤖 Auto: ${d.auto?'ON':'OFF'}, ${d.runs} of ${d.maxruns} runs in 24 hours`;
  }).catch(()=>{if(poll===mine) document.getElementById('status').textContent='No answer from the board. The values shown are old.';})
    .finally(()=>{if(poll===mine) poll=null;});
}
function send(url){
  cancelPoll();
  return ask(url).then(r=>{if(!r.ok) alert(r.text);cancelPoll();update();});
}
function start(url){
  send(url+'&stops='+stops).catch(()=>alert('No answer from the board. The pump may still start. Press Stop if you do not want that.'));
}
function water(s){start('/pump?duration='+s*1000);}
function stop(){
  cancelPoll();
  ask('/pump?duration=0').then(r=>{if(!r.ok) throw 0;cancelPoll();update();})
    .catch(()=>alert('NO ANSWER TO STOP. The pump may still be on. Unplug it.'));
}
function setAuto(on){
  if(on) start('/settings?auto=1');
  else send('/settings?auto=0').catch(()=>alert('AUTO MODE MAY STILL BE ON: no answer from the board.'));
}
function setThreshold(){
  let val=document.getElementById('threshold').value;
  send('/settings?threshold='+encodeURIComponent(val)).catch(()=>alert('No answer from the board. The threshold may not have changed.'));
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
// Refuses the request and returns true if the count is missing or old.
bool refuseLateStart(AsyncWebServerRequest *r) {
  if (!r->hasParam("stops")) r->send(400, "text/plain", "Add &stops= with the number called stops in /data");
  else if (r->getParam("stops")->value() != String(stops.load())) r->send(409, "text/plain", "The pump or auto mode was switched off, or the board restarted, after this request was sent. Try again.");
  else return false;
  return true;
}

void giveUp(const char* why) {
  stops++;  // also refuses an auto-on that is still on its way
  autoMode = false;
  note = why;
  Serial.printf("⚠️ %s\n", why);
}

const char NOT_WETTER[] = "Auto mode off: 3 runs in a row did not make the soil wetter, or the board restarted during them. Check the sensor, the pump, its power supply and the tank.";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🌱 Smart Irrigation\n");
  
  pinMode(SOIL_PIN, INPUT);
  digitalWrite(PUMP_PIN, LOW);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(RAIN_PIN, INPUT_PULLUP);
  readSensors();
  
  prefs.begin("irrigation", false);
  savedAuto = prefs.getBool("auto", true);
  autoMode = savedAuto;
  loadHistory();
  if (dryRuns >= MAX_DRY_RUNS) giveUp(NOT_WETTER);
  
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
                  ",\"runs\":" + String(runs) +
                  ",\"maxruns\":" + String(MAX_RUNS_PER_DAY) +
                  ",\"note\":\"" + (notSaved ? "Auto mode could not be saved: a restart will switch it back. Unplug the pump if it must stay off." : note.load()) + "\"" +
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
    } else if (refuseLateStart(r)) {
      return;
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
    if (automatic == 1 && refuseLateStart(r)) return;
    if (r->hasParam("threshold")) moistureThreshold = threshold;
    if (r->hasParam("auto")) {
      if (automatic == 0) stops++;
      note = "";
      autoMode = automatic == 1;
    }
    r->send(200, "text/plain", "OK");
  });
  
  // After a restart the last run may have been cut off, so give its water the full time to soak in
  autoWasOn = autoMode;
  waitSince = millis();
  if (runs > 0) waitMs = SOAK_MS;
  
  stops = random(1, 1000000000);  // a start sent before a restart is out of date too
  server.begin();
  Serial.println("📱 Dashboard ready!\n");
}

// Once a second while auto mode is on and the pump is off
void autoWater() {
  static int moistureBefore = 0;
  
  while (runs > 0 && millis() - runAt[0] >= DAY_MS) {
    runs--;
    for (int i = 0; i < runs; i++) runAt[i] = runAt[i + 1];
  }
  if (runs > 0 && millis() - historySaved >= SAVE_MS && !saveHistory()) historySaved = millis();
  
  if (!autoMode) {
    autoWasOn = false;
    return;
  }
  if (!autoWasOn) {  // just switched on by hand: wait a minute, then start judging the soil afresh
    autoWasOn = true;
    checkRise = false;
    dryRuns = 0;
    if (savedDryRuns > 0) saveHistory();
    waitSince = millis();
    waitMs = 60000;
  }
  if (millis() - waitSince < waitMs) return;
  
  if (!sensorOk) return;  // unplugged, loose or shorted sensor: never water on its word
  if (checkRise) {
    checkRise = false;
    if (soilMoisture >= moistureBefore + MIN_RISE) {
      dryRuns = 0;
      // 1 in flash is harmless and the next run writes it again. More could add up over restarts.
      if (savedDryRuns > 1) saveHistory();
    } else if (dryRuns >= MAX_DRY_RUNS) {
      giveUp(NOT_WETTER);
      return;
    }
  }
  if (rainDetected || soilMoisture >= moistureThreshold) return;
  
  if (runs >= MAX_RUNS_PER_DAY) return;
  runAt[runs++] = millis();
  dryRuns++;
  if (!saveHistory()) {  // it could then not be counted if the pump resets the board
    giveUp("Auto mode off: the flash memory of the board does not work, so runs cannot be counted.");
    return;
  }
  moistureBefore = soilMoisture;
  checkRise = true;
  waitSince = millis();
  waitMs = SOAK_MS;
  Serial.printf("🌵 Soil dry (%d%%), starting irrigation\n", soilMoisture);
  startPump(RUN_MS);
}

void loop() {
  static unsigned long lastRead = 0;
  static unsigned long lastSave = 0;
  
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
  
  // At once, and every 10 seconds again if the flash did not take it
  bool automatic = autoMode;
  if (automatic == savedAuto) {
    notSaved = false;
  } else if (!notSaved || millis() - lastSave >= 10000) {
    lastSave = millis();
    notSaved = prefs.putBool("auto", automatic) == 0;
    if (!notSaved) savedAuto = automatic;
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
