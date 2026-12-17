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

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// MAX6675 Thermocouple
#define THERMO_DO  19
#define THERMO_CS  23
#define THERMO_CLK 18

MAX6675 thermocouple(THERMO_CLK, THERMO_CS, THERMO_DO);

// SSR (Solid State Relay) for heater
#define SSR_PIN 25

// PID variables
double Setpoint = 25.0;    // Target temperature
double Input = 0;          // Current temperature
double Output = 0;         // PWM output (0-255)

// PID tuning parameters
double Kp = 2.0, Ki = 5.0, Kd = 1.0;

PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

AsyncWebServer server(80);

// Temperature history for graphing
float tempHistory[100];
int historyIndex = 0;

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
canvas{max-width:100%;margin:20px 0;border:1px solid #333}
.pid-params{display:grid;grid-template-columns:repeat(3,1fr);gap:15px;margin:20px 0}
.param{background:#1a1a1a;padding:15px;border-radius:10px}
</style></head><body>
<div class="header"><h1>🔥 PID Temperature Controller</h1></div>
<div class="temp" id="temp">--</div>
<div class="target">Target: <span id="target">25.0</span>°C</div>
<div class="controls">
  <label>Setpoint: <input type="number" id="setpoint" value="25" step="0.5"> °C</label>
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
let temps=[];
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('temp').textContent=d.temp.toFixed(1)+'°C';
    document.getElementById('target').textContent=d.setpoint.toFixed(1);
    document.getElementById('output').textContent=(d.output/255*100).toFixed(0);
    temps.push(d.temp);
    if(temps.length>100) temps.shift();
    drawChart();
  });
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
  fetch('/set?temp='+val);
}
function stop(){
  fetch('/set?temp=25');
}
setInterval(update,1000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🔥 PID Temperature Controller\n");
  
  pinMode(SSR_PIN, OUTPUT);
  
  // PID setup
  myPID.SetMode(AUTOMATIC);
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
    String json = "{\"temp\":" + String(Input, 1) + 
                  ",\"setpoint\":" + String(Setpoint, 1) + 
                  ",\"output\":" + String(Output) + 
                  ",\"kp\":" + String(Kp) + 
                  ",\"ki\":" + String(Ki) + 
                  ",\"kd\":" + String(Kd) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/set", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("temp")) {
      Setpoint = r->getParam("temp")->value().toFloat();
      Serial.println("🎯 Target: " + String(Setpoint) + "°C");
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("✅ PID ready\n");
}

void loop() {
  static unsigned long lastRead = 0;
  
  if (millis() - lastRead >= 1000) {
    lastRead = millis();
    
    // Read temperature
    Input = thermocouple.readCelsius();
    
    if (isnan(Input)) {
      Serial.println("❌ Thermocouple error!");
      digitalWrite(SSR_PIN, LOW);
      return;
    }
    
    // Compute PID
    myPID.Compute();
    
    // Apply PWM to SSR
    analogWrite(SSR_PIN, Output);
    
    // Store history
    tempHistory[historyIndex] = Input;
    historyIndex = (historyIndex + 1) % 100;
    
    // Print status
    Serial.printf("🌡️ Temp: %.1f°C | Target: %.1f°C | Output: %d%%\n",
      Input, Setpoint, (int)(Output/255*100));
  }
}

/*
 * PID TUNING:
 * 1. Set Ki and Kd to 0
 * 2. Increase Kp until oscillation
 * 3. Set Kp to 60% of oscillation value
 * 4. Increase Ki to remove steady-state error
 * 5. Increase Kd to reduce overshoot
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
 * - Zero-crossing type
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
