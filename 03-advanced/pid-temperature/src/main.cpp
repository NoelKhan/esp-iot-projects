/**
 * PID Temperature Controller
 * Precise heating control with PID algorithm
 * For reflow oven, sous vide, brewing
 */

#include <Arduino.h>
#include <PID_v1.h>
#include <max6675.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <algorithm>
#include <atomic>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// MAX6675 Thermocouple
#define THERMO_DO  19
#define THERMO_CS  23
#define THERMO_CLK 18

MAX6675 thermocouple(THERMO_CLK, THERMO_CS, THERMO_DO);

// SSR (Solid State Relay) for heater
#define SSR_PIN 25

// Safety limits. Set MAX_TARGET to the highest temperature your heater and its surroundings can take.
const float MAX_TARGET = 300;                      // C, higher targets are refused
const float CUTOFF = MAX_TARGET + 25;              // C, heater off above this
const float MIN_VALID = 1, MAX_VALID = 1000;       // C, a dead MAX6675 board reads exactly 0
const int MAX_BAD_READINGS = 5;                    // in the last minute, then heating is cancelled
const float STALL_SECONDS = 5 * 60;                // full power this long (half power: twice as long) must bring...
const float STALL_RISE = 2;                        // ...at least this many degrees, or the sensor has come off
const float STALL_BAND = 5;                        // C, closer to the target than this only full power counts
const unsigned long WIFI_LOST_MS = 60 * 1000UL;    // without Wi-Fi, Stop cannot reach the board

// PID variables
double Setpoint = 25.0;    // Target temperature, used only while heating
double Input = 0;          // Current temperature
double Output = 0;         // PWM output (0-255)

// PID tuning parameters
double Kp = 2.0, Ki = 5.0, Kd = 1.0;

PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

AsyncWebServer server(80);

// Temperature history for graphing
float tempHistory[100];
int historyIndex = 0;

// Only loop() switches the heater. The web task leaves the latest request here.
const float NO_REQUEST = -2, STOP_REQUEST = -1;    // anything above 0 is a new target
std::atomic<float> request{NO_REQUEST};
std::atomic<uint32_t> stops{0};                    // a target sent before the last Stop is out of date. Random at boot
bool heating = false;                              // off at power-on, and after Stop or any fault
bool sensorOk = false;
bool pidReady = false;
uint64_t badReadings = 0;                          // the last 60 readings, one bit each, 1 = bad
float lastTemps[5];                                // the no-rise check uses the middle one, so odd readings do not count
int lastTempsIndex = 0;
float stallTemp = 0;                               // lowest temperature since the last real rise
float stallPower = 0;                              // heat since then, in seconds of full power
const char* offReason = "not started";

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PID Controller</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#f59e0b,#ef4444);padding:20px;border-radius:15px}
.temp{font-size:72px;color:#f59e0b;font-weight:bold;margin:20px}
.target{font-size:36px;color:#10b981;margin:10px}
.controls{margin:30px 0}
input[type=number]{width:100px;padding:10px;font-size:18px;margin:5px;background:#1a1a1a;color:#fff;border:2px solid #f59e0b;border-radius:8px}
button{background:#10b981;color:#000;border:none;padding:15px 30px;margin:5px;font-size:16px;border-radius:8px;cursor:pointer}
.stop{background:#ef4444}
#note{min-height:1.5em;color:#f59e0b;font-weight:bold}
canvas{max-width:100%;margin:20px 0;border:1px solid #333}
.pid-params{display:grid;grid-template-columns:repeat(3,1fr);gap:15px;margin:20px 0}
.param{background:#1a1a1a;padding:15px;border-radius:10px}
</style></head><body>
<div class="header"><h1>🔥 PID Temperature Controller</h1></div>
<div class="temp" id="temp">--</div>
<div class="target">Target: <span id="target">off</span></div>
<div id="note"></div>
<div class="controls">
  <label>Setpoint: <input type="number" id="setpoint" value="25" min="1" max="300" step="0.5"> °C</label>
  <br><button onclick="setTarget()">Set Target</button>
  <button class="stop" onclick="stop()">Stop</button>
</div>
<canvas id="chart" width="600" height="200"></canvas>
<div class="pid-params">
  <div class="param"><strong>Kp:</strong> <span id="kp">2.0</span></div>
  <div class="param"><strong>Ki:</strong> <span id="ki">5.0</span></div>
  <div class="param"><strong>Kd:</strong> <span id="kd">1.0</span></div>
</div>
<div><strong>Output:</strong> <span id="output">0</span>%</div>
<script>
const ctx=document.getElementById('chart').getContext('2d');
let temps=[],stops='',poll=null;
function note(t){document.getElementById('note').textContent=t;}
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
    document.getElementById('temp').textContent=d.temp===null?'no sensor':d.temp.toFixed(1)+'°C';
    document.getElementById('target').textContent=d.heating?d.setpoint.toFixed(1)+'°C':'off';
    note(d.heating?'':'Heater off: '+d.reason);
    document.getElementById('output').textContent=(d.output/255*100).toFixed(0);
    if(d.temp!==null) temps.push(d.temp);
    if(temps.length>100) temps.shift();
    drawChart();
  }).catch(()=>{if(poll===mine) note('No answer from the board. The values shown are old.');})
    .finally(()=>{if(poll===mine) poll=null;});
}
function drawChart(){
  ctx.fillStyle='#0a0a0a';
  ctx.fillRect(0,0,600,200);
  ctx.strokeStyle='#f59e0b';
  ctx.lineWidth=2;
  ctx.beginPath();
  for(let i=0;i<temps.length;i++){
    let x=i*6;
    let y=200-(temps[i]*2);
    if(i==0) ctx.moveTo(x,y);
    else ctx.lineTo(x,y);
  }
  ctx.stroke();
}
function setTarget(){
  let val=document.getElementById('setpoint').value;
  ask('/set?temp='+encodeURIComponent(val)+'&stops='+stops).then(r=>{if(!r.ok) alert(r.text);})
    .catch(()=>alert('No answer from the board. The heater may still start. Press Stop if you do not want that.'));
}
function stop(){
  cancelPoll();
  ask('/stop').then(r=>{if(!r.ok) throw 0; stops=r.text; cancelPoll(); update();})
    .catch(()=>alert('NO ANSWER TO STOP. The heater may still be on. Switch it off at its plug.'));
}
setInterval(update,1000);
update();
</script></body></html>
)rawliteral";

// The only place that drives the heater. Always PWM: digitalWrite() does not turn off a pin that analogWrite() uses.
void setHeater(int duty) {
  analogWrite(SSR_PIN, duty);
}

void heaterOff(const char* reason) {
  setHeater(0);
  heating = false;
  Output = 0;
  offReason = reason;
  Serial.printf("🛑 Heater off: %s\n", reason);
}

// Also refuses a target that is still on its way, as Stop does
void heaterFault(const char* reason) {
  stops++;
  heaterOff(reason);
}

void heaterStart(float target) {
  Setpoint = target;
  if (!heating) pidReady = false;
  heating = true;
  badReadings = 0;
  stallTemp = Input;
  for (float& t : lastTemps) t = Input;
  stallPower = 0;
  Serial.printf("🎯 Target: %.1f°C\n", target);
}

// Whole text must be a number from 1 to MAX_TARGET.
bool parseTarget(const String& text, float& target) {
  char* end;
  target = strtof(text.c_str(), &end);
  return end != text.c_str() && *end == 0 && isfinite(target) && target >= 1 && target <= MAX_TARGET;
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n🔥 PID Temperature Controller\n");
  
  digitalWrite(SSR_PIN, LOW);
  pinMode(SSR_PIN, OUTPUT);
  setHeater(0);
  
  // PID setup
  myPID.SetOutputLimits(0, 255);
  myPID.SetSampleTime(1000);  // 1 second
  
  delay(500);  // Let MAX6675 stabilize
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    String json = "{\"temp\":" + (sensorOk ? String(Input, 1) : String("null")) + 
                  ",\"heating\":" + (heating ? "true" : "false") + 
                  ",\"reason\":\"" + offReason + "\"" + 
                  ",\"stops\":" + String(stops.load()) + 
                  ",\"setpoint\":" + String(Setpoint, 1) + 
                  ",\"output\":" + String(Output) + 
                  ",\"kp\":" + String(Kp) + 
                  ",\"ki\":" + String(Ki) + 
                  ",\"kd\":" + String(Kd) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/set", HTTP_GET, [](AsyncWebServerRequest *r){
    float target;
    if (!r->hasParam("temp") || !parseTarget(r->getParam("temp")->value(), target)) {
      r->send(400, "text/plain", "Target must be a number from 1 to " + String(MAX_TARGET, 0));
      return;
    }
    // The page sends the Stop count it last saw, so a target delayed on the network cannot undo a Stop.
    if (!r->hasParam("stops")) {
      r->send(400, "text/plain", "Add &stops= with the number called stops in /data");
      return;
    }
    if (r->getParam("stops")->value() != String(stops.load())) {
      r->send(409, "text/plain", "Stop was pressed, or the board restarted, after this target was sent. Set it again.");
      return;
    }
    request = target;
    r->send(200, "text/plain", "OK");
  });
  
  server.on("/stop", HTTP_GET, [](AsyncWebServerRequest *r){
    stops++;
    request = STOP_REQUEST;
    r->send(200, "text/plain", String(stops.load()));
  });
  
  stops = random(1, 1000000000);  // a target sent before a restart is out of date too
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("✅ PID ready\n");
}

// Once a second: read the sensor, then decide the heater power. Anything doubtful means power 0.
void controlStep() {
  static unsigned long lastWifi = 0;
  if (WiFi.status() == WL_CONNECTED) lastWifi = millis();
  
  float celsius = thermocouple.readCelsius();
  sensorOk = !isnan(celsius) && celsius >= MIN_VALID && celsius <= MAX_VALID;
  if (sensorOk) Input = celsius;
  badReadings = (badReadings << 1 | !sensorOk) & ((1ULL << 60) - 1);
  
  if (!heating) {
    setHeater(0);
    return;
  }
  if (millis() - lastWifi >= WIFI_LOST_MS) {
    heaterFault("Wi-Fi lost");
    return;
  }
  if (!sensorOk) {
    setHeater(0);
    Output = 0;
    pidReady = false;
    Serial.println("❌ Thermocouple error!");
    if (__builtin_popcountll(badReadings) >= MAX_BAD_READINGS) heaterFault("too many bad temperature readings");
    return;
  }
  if (Input > CUTOFF) {
    heaterFault("too hot");
    return;
  }
  
  // Start from zero power, not from whatever the PID added up before a stop or a fault
  if (!pidReady) {
    myPID.SetMode(MANUAL);
    Output = 0;
    myPID.SetMode(AUTOMATIC);
    pidReady = true;
  }
  myPID.Compute();
  setHeater(Output);
  
  // Heat that does not warm the sensor: it has come off, or the heater is broken
  lastTemps[lastTempsIndex] = Input;
  lastTempsIndex = (lastTempsIndex + 1) % 5;
  float sorted[5];
  std::copy(lastTemps, lastTemps + 5, sorted);
  std::sort(sorted, sorted + 5);
  float middle = sorted[2];
  if (middle < stallTemp) stallTemp = middle;  // cold food: measure the rise from the lowest point
  if (middle >= Setpoint || middle >= stallTemp + STALL_RISE) {
    stallTemp = middle;
    stallPower = 0;
  } else if (middle < Setpoint - STALL_BAND || Output >= 250) {
    stallPower += Output / 255;
    if (stallPower >= STALL_SECONDS) {
      heaterFault("heating did not raise the temperature");
      return;
    }
  }
  
  // Store history
  tempHistory[historyIndex] = Input;
  historyIndex = (historyIndex + 1) % 100;
  
  Serial.printf("🌡️ Temp: %.1f°C | Target: %.1f°C | Output: %d%%\n",
    Input, Setpoint, (int)(Output/255*100));
}

void loop() {
  static unsigned long lastRead = 0;
  
  float wanted = request.exchange(NO_REQUEST);
  if (wanted == STOP_REQUEST) heaterOff("stopped");
  else if (wanted > 0) heaterStart(wanted);
  
  if (millis() - lastRead >= 1000) {
    lastRead = millis();
    controlStep();
  }
}

/*
 * PID TUNING:
 * 1. Set Ki and Kd to 0
 * 2. Increase Kp until oscillation
 * 3. Set Kp to 60% of oscillation value
 * 4. Increase Ki to remove steady-state error
 * 5. Increase Kd to reduce overshoot
 * While Ki is 0 the temperature settles below the target. If that is more than 5 C below, the heater switches
 * itself off after a while ("heating did not raise the temperature"). Set the target again to go on.
 * 
 * ZIEGLER-NICHOLS METHOD:
 * - Find Ku (ultimate gain) and Tu (period)
 * - Kp = 0.6 * Ku
 * - Ki = 2 * Kp / Tu
 * - Kd = Kp * Tu / 8
 * 
 * THERMOCOUPLES:
 * - K-type: -200 to 1350°C (common)
 * - MAX6675: 0-1024°C, SPI
 * - MAX31855: -270 to 1800°C, better
 * 
 * SSR (SOLID STATE RELAY):
 * - 25A or 40A rating
 * - Random-turn-on type for this 1 kHz PWM. A zero-crossing SSR needs slow on/off
 *   switching instead (seconds), and gives far more power than asked for with fast PWM
 * - Heatsink required
 * - 3-32V DC control
 * 
 * APPLICATIONS:
 * - Reflow oven (SMD soldering)
 * - Sous vide cooking
 * - Home brewing
 * - 3D printer heated bed
 * - Incubators
 * - Temperature chambers
 * - Coffee roasting
 * 
 * SAFETY:
 * - Thermal fuse (169°C)
 * - Over-temperature alarm
 * - Watchdog timer
 * - Manual cutoff switch
 * - Fire extinguisher nearby
 */
