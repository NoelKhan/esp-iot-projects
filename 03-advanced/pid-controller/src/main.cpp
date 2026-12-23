/**
 * PID Temperature Controller
 * Precise temperature control for heating elements
 * Auto-tune, manual tuning, web dashboard
 */

#include <Arduino.h>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <PID_v1.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Pins
#define TEMP_SENSOR_PIN 4    // DS18B20 data pin
#define HEATER_PIN 25        // SSR/MOSFET control (PWM capable)
#define FAN_PIN 26           // Optional cooling fan

// Temperature settings
#define TEMP_MIN 20.0
#define TEMP_MAX 100.0
#define DEFAULT_SETPOINT 50.0

// PID settings (tune for your system)
#define DEFAULT_KP 2.0
#define DEFAULT_KI 0.5
#define DEFAULT_KD 1.0

// PWM settings
#define PWM_FREQUENCY 1000
#define PWM_RESOLUTION 8     // 0-255
#define PWM_CHANNEL 0

// ============ GLOBALS ============
OneWire oneWire(TEMP_SENSOR_PIN);
DallasTemperature sensors(&oneWire);
AsyncWebServer server(80);

// PID variables
double setpoint = DEFAULT_SETPOINT;
double input = 0;      // Current temperature
double output = 0;     // Heater output (0-255)

double Kp = DEFAULT_KP;
double Ki = DEFAULT_KI;
double Kd = DEFAULT_KD;

PID pid(&input, &output, &setpoint, Kp, Ki, Kd, DIRECT);

// State
bool pidEnabled = false;
bool autoTuning = false;
unsigned long lastTempRead = 0;

// Web requests run on another task, so they only leave a request here and loop() carries it out.
// Otherwise a Stop could land in the middle of the control code and be undone by it.
// Stop has its own flag, so no later request can replace it.
enum Request { NONE, START_PID, START_TUNE };
std::atomic<int> pendingRequest{NONE};
std::atomic<bool> stopRequested{false};
std::atomic<bool> gainsChanged{false};

// Data logging
#define LOG_SIZE 100
float tempLog[LOG_SIZE];
int logIndex = 0;

// ============ TEMPERATURE READING ============
// Updates `input` and returns true. Returns false, leaving `input` alone, if the sensor does not answer.
bool readTemperature() {
  sensors.requestTemperatures();
  float temp = sensors.getTempCByIndex(0);
  
  if (temp == DEVICE_DISCONNECTED_C) {
    Serial.println("⚠️ Sensor missing or disconnected! Heater off.");
    return false;
  }
  
  input = temp;
  return true;
}

// ============ HEATER CONTROL ============
void setHeaterPower(int power) {
  power = constrain(power, 0, 255);
  
  #ifdef ESP32
    ledcWrite(PWM_CHANNEL, power);
  #elif defined(ESP8266)
    analogWrite(HEATER_PIN, power);
  #endif
}

void heaterOff() {
  output = 0;
  setHeaterPower(0);
}

// ============ AUTO-TUNE (Ziegler-Nichols) ============
// Simplified relay-based auto-tune
float tuneKu = 0;
float tunePu = 0;
bool tunePhase = false;
unsigned long tuneStart = 0;
unsigned long tuneCrossing = 0;
int tuneCycles = 0;

void completeAutoTune();

void startAutoTune() {
  Serial.println("🔧 Starting Auto-Tune...");
  Serial.println("   Will oscillate around setpoint");
  Serial.println("   Takes 5-10 minutes");
  
  autoTuning = true;
  tunePhase = false;
  tuneStart = millis();
  tuneCrossing = 0;
  tuneCycles = 0;
  tuneKu = 0;
  tunePu = 0;
  
  pid.SetMode(MANUAL);
}

// Heater, PID and auto-tune all off. Also how an auto-tune ends if it cannot finish.
void stopAll() {
  autoTuning = false;
  pidEnabled = false;
  pid.SetMode(MANUAL);
  heaterOff();
}

void runAutoTune() {
  if (!autoTuning) return;
  
  // Simple relay auto-tune
  bool newPhase = (input > setpoint);
  
  if (newPhase != tunePhase) {
    // Crossed setpoint
    if (tuneCrossing > 0 && tuneCycles < 10) {
      float period = (millis() - tuneCrossing) / 1000.0;
      tunePu = (tunePu * tuneCycles + period) / (tuneCycles + 1);
      tuneCycles++;
      Serial.printf("   Cycle %d: Period = %.1fs\n", tuneCycles, period);
    }
    tuneCrossing = millis();
    tunePhase = newPhase;
  }
  
  // Relay output
  output = tunePhase ? 0 : 255;
  setHeaterPower(output);
  
  // Complete after 10 cycles
  if (tuneCycles >= 10) {
    completeAutoTune();
    return;
  }
  
  // Timeout after 15 minutes
  if (millis() - tuneStart > 900000) {
    Serial.println("⚠️ Auto-tune timeout. Heater and PID off.");
    stopAll();
  }
}

void completeAutoTune() {
  autoTuning = false;
  
  // Calculate Ku from oscillation amplitude
  tuneKu = (4 * 255) / (3.14159 * (TEMP_MAX - TEMP_MIN) * 0.1);  // Approximation
  
  // Ziegler-Nichols PID formula
  Kp = 0.6 * tuneKu;
  Ki = 2 * Kp / tunePu;
  Kd = Kp * tunePu / 8;
  
  Serial.println("\n✅ Auto-Tune Complete!");
  Serial.printf("   Ku = %.2f, Pu = %.2fs\n", tuneKu, tunePu);
  Serial.printf("   New PID: Kp=%.2f Ki=%.2f Kd=%.2f\n", Kp, Ki, Kd);
  
  pid.SetTunings(Kp, Ki, Kd);
  heaterOff();  // PID starts from the current output, so do not hand it full power
  pid.SetMode(AUTOMATIC);
  pidEnabled = true;
}

// ============ REQUESTS FROM THE WEB PAGE ============
void handleRequest() {
  // Each flag is cleared before it is acted on, so a repeat that arrives meanwhile is not lost
  if (stopRequested) {
    stopRequested = false;
    stopAll();
    Serial.println("🔄 PID and auto-tune: OFF");
  }
  
  if (gainsChanged) {
    gainsChanged = false;
    pid.SetTunings(Kp, Ki, Kd);
    if (pidEnabled && !autoTuning) {
      // Start the integral again from 0. With ki at 0 the old value would stay, and keep the heater on.
      pid.SetMode(MANUAL);
      heaterOff();
      pid.SetMode(AUTOMATIC);
    }
  }
  
  int wanted = pendingRequest;
  pendingRequest = NONE;
  switch (wanted) {
    case START_PID:
      if (autoTuning) break;  // auto-tune starts PID itself when it finishes
      pid.SetMode(AUTOMATIC);
      pidEnabled = true;
      Serial.println("🔄 PID: ON");
      break;
    case START_TUNE:
      startAutoTune();
      break;
  }
}

// Reads a number from the request into `value`, which is left alone if the parameter is missing.
// Returns false for anything that is not a plain number. Text must not count as 0: with all gains at 0 the
// heater stays at its last power. "nan" is refused too, because every comparison with it is false.
bool readNumber(AsyncWebServerRequest *request, const char* name, double& value) {
  if (!request->hasParam(name)) return true;
  String text = request->getParam(name)->value();
  text.trim();
  char* end;
  double number = strtod(text.c_str(), &end);
  if (text.length() == 0 || *end != '\0' || !std::isfinite(number)) return false;
  value = number;
  return true;
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>PID Temperature Controller</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%); padding: 20px; text-align: center; }
    .container { max-width: 800px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .temp-display { text-align: center; padding: 20px; }
    .current-temp { font-size: 4em; font-weight: bold; color: #e74c3c; }
    .setpoint { font-size: 1.5em; color: #3498db; }
    .output-bar { height: 20px; background: #0f0f1a; border-radius: 10px; overflow: hidden; margin: 15px 0; }
    .output-fill { height: 100%; background: linear-gradient(90deg, #27ae60, #f39c12, #e74c3c); transition: width 0.3s; }
    .controls { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; }
    input[type="number"] { background: #0f0f1a; border: 1px solid #333; color: #fff; padding: 10px; border-radius: 8px; width: 100%; }
    button { background: #3498db; color: white; border: none; padding: 12px 20px; border-radius: 8px; cursor: pointer; font-weight: bold; }
    button:hover { background: #2980b9; }
    button.danger { background: #e74c3c; }
    button.success { background: #27ae60; }
    .pid-values { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
    .pid-input { text-align: center; }
    .pid-input label { display: block; margin-bottom: 5px; color: #888; }
    .status { display: flex; gap: 10px; justify-content: center; margin: 15px 0; }
    .status span { padding: 5px 15px; border-radius: 20px; font-size: 0.9em; }
    .on { background: #27ae60; }
    .off { background: #7f8c8d; }
    canvas { width: 100%; height: 200px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🌡️ PID Temperature Controller</h1>
  </div>
  <div class="container">
    <div class="card temp-display">
      <div class="current-temp"><span id="temp">--</span>°C</div>
      <div class="setpoint">Target: <span id="setpoint">50</span>°C</div>
      <div class="output-bar">
        <div class="output-fill" id="outputBar" style="width: 0%"></div>
      </div>
      <div>Output: <span id="output">0</span>%</div>
      <div class="status">
        <span id="pidStatus" class="off">PID OFF</span>
        <span id="tuneStatus" class="off">Auto-Tune OFF</span>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">⚙️ Controls</h3>
      <div class="controls">
        <div>
          <label>Setpoint (°C)</label>
          <input type="number" id="setpointInput" value="50" min="20" max="100" step="0.5">
        </div>
        <div>
          <button onclick="setSetpoint()" style="width:100%;height:100%">Set Temperature</button>
        </div>
      </div>
      <div style="margin-top:15px; display:flex; gap:10px;">
        <button onclick="togglePID()" id="pidBtn" class="success" style="flex:1">Start PID</button>
        <button onclick="startTune()" class="danger" style="flex:1">Auto-Tune</button>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">🎛️ PID Tuning</h3>
      <div class="pid-values">
        <div class="pid-input">
          <label>Kp (Proportional)</label>
          <input type="number" id="kp" value="2.0" step="0.1">
        </div>
        <div class="pid-input">
          <label>Ki (Integral)</label>
          <input type="number" id="ki" value="0.5" step="0.1">
        </div>
        <div class="pid-input">
          <label>Kd (Derivative)</label>
          <input type="number" id="kd" value="1.0" step="0.1">
        </div>
      </div>
      <button onclick="setPID()" style="width:100%; margin-top:15px">Apply PID Values</button>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📈 Temperature History</h3>
      <canvas id="chart"></canvas>
    </div>
  </div>
  
  <script>
    let pidOn = false;
    let tempData = [];
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('temp').textContent = d.temperature.toFixed(1);
          document.getElementById('setpoint').textContent = d.setpoint.toFixed(1);
          document.getElementById('output').textContent = Math.round(d.output / 2.55);
          document.getElementById('outputBar').style.width = (d.output / 2.55) + '%';
          
          pidOn = d.pidEnabled || d.autoTuning;  // the button stops both
          document.getElementById('pidStatus').className = d.pidEnabled ? 'on' : 'off';
          document.getElementById('pidStatus').textContent = d.pidEnabled ? 'PID ON' : 'PID OFF';
          document.getElementById('pidBtn').textContent = pidOn ? 'Stop' : 'Start PID';
          document.getElementById('pidBtn').className = pidOn ? 'danger' : 'success';
          
          document.getElementById('tuneStatus').className = d.autoTuning ? 'on' : 'off';
          document.getElementById('tuneStatus').textContent = d.autoTuning ? 'TUNING...' : 'Auto-Tune OFF';
          
          document.getElementById('kp').value = d.Kp.toFixed(2);
          document.getElementById('ki').value = d.Ki.toFixed(2);
          document.getElementById('kd').value = d.Kd.toFixed(2);
          
          tempData.push(d.temperature);
          if (tempData.length > 60) tempData.shift();
          drawChart();
        });
    }
    
    function drawChart() {
      const canvas = document.getElementById('chart');
      const ctx = canvas.getContext('2d');
      canvas.width = canvas.offsetWidth;
      canvas.height = 200;
      
      ctx.fillStyle = '#0f0f1a';
      ctx.fillRect(0, 0, canvas.width, canvas.height);
      
      if (tempData.length < 2) return;
      
      const min = Math.min(...tempData) - 5;
      const max = Math.max(...tempData) + 5;
      
      ctx.strokeStyle = '#e74c3c';
      ctx.lineWidth = 2;
      ctx.beginPath();
      
      tempData.forEach((t, i) => {
        const x = (i / (tempData.length - 1)) * canvas.width;
        const y = canvas.height - ((t - min) / (max - min)) * canvas.height;
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      });
      ctx.stroke();
      
      // Setpoint line
      const sp = parseFloat(document.getElementById('setpoint').textContent);
      const spY = canvas.height - ((sp - min) / (max - min)) * canvas.height;
      ctx.strokeStyle = '#3498db';
      ctx.setLineDash([5, 5]);
      ctx.beginPath();
      ctx.moveTo(0, spY);
      ctx.lineTo(canvas.width, spY);
      ctx.stroke();
      ctx.setLineDash([]);
    }
    
    function setSetpoint() {
      const sp = document.getElementById('setpointInput').value;
      fetch('/api/setpoint?value=' + sp);
    }
    
    function togglePID() {
      fetch('/api/pid?enable=' + (!pidOn));
    }
    
    function startTune() {
      if (confirm('Start auto-tune? This will oscillate temperature.')) {
        fetch('/api/autotune');
      }
    }
    
    function setPID() {
      const kp = document.getElementById('kp').value;
      const ki = document.getElementById('ki').value;
      const kd = document.getElementById('kd').value;
      fetch('/api/tunings?kp=' + kp + '&ki=' + ki + '&kd=' + kd);
    }
    
    setInterval(update, 1000);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🌡️ PID Temperature Controller");
  Serial.println("==============================\n");
  
  // Initialize temperature sensor
  sensors.begin();
  int deviceCount = sensors.getDeviceCount();
  Serial.printf("Found %d temperature sensor(s)\n", deviceCount);
  
  if (deviceCount == 0) {
    Serial.println("⚠️ No sensors found! Check wiring.");
  }
  
  sensors.setResolution(12);  // 12-bit resolution
  
  // Initialize heater PWM
  #ifdef ESP32
    ledcSetup(PWM_CHANNEL, PWM_FREQUENCY, PWM_RESOLUTION);
    ledcAttachPin(HEATER_PIN, PWM_CHANNEL);
  #elif defined(ESP8266)
    pinMode(HEATER_PIN, OUTPUT);
    analogWriteFreq(PWM_FREQUENCY);
  #endif
  
  setHeaterPower(0);
  
  // Initialize PID
  pid.SetMode(MANUAL);
  pid.SetOutputLimits(0, 255);
  pid.SetSampleTime(1000);  // 1 second
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{";
    json += "\"temperature\":" + String(input, 1) + ",";
    json += "\"setpoint\":" + String(setpoint, 1) + ",";
    json += "\"output\":" + String(output, 0) + ",";
    json += "\"pidEnabled\":" + String(pidEnabled ? "true" : "false") + ",";
    json += "\"autoTuning\":" + String(autoTuning ? "true" : "false") + ",";
    json += "\"Kp\":" + String(Kp, 2) + ",";
    json += "\"Ki\":" + String(Ki, 2) + ",";
    json += "\"Kd\":" + String(Kd, 2);
    json += "}";
    request->send(200, "application/json", json);
  });
  
  server.on("/api/setpoint", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("value")) {
      double target = setpoint;
      if (!readNumber(request, "value", target)) {
        request->send(400, "text/plain", "Not a number");
        return;
      }
      setpoint = constrain(target, TEMP_MIN, TEMP_MAX);
      Serial.printf("🎯 Setpoint: %.1f°C\n", setpoint);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/pid", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("enable")) {
      if (request->getParam("enable")->value() == "true") {
        pendingRequest = START_PID;
      } else {
        pendingRequest = NONE;
        stopRequested = true;
        setHeaterPower(0);  // at once, while loop() may still be waiting for the sensor
      }
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/autotune", HTTP_GET, [](AsyncWebServerRequest *request){
    pendingRequest = START_TUNE;
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/tunings", HTTP_GET, [](AsyncWebServerRequest *request){
    double newKp = Kp, newKi = Ki, newKd = Kd;
    if (!readNumber(request, "kp", newKp) || !readNumber(request, "ki", newKi) || !readNumber(request, "kd", newKd)
        || newKp < 0 || newKi < 0 || newKd < 0 || (newKp == 0 && newKi == 0)) {
      request->send(400, "text/plain", "Gains must be numbers, 0 or more, and kp and ki cannot both be 0");
      return;
    }
    Kp = newKp;
    Ki = newKi;
    Kd = newKd;
    gainsChanged = true;
    Serial.printf("🎛️ PID Tunings: Kp=%.2f Ki=%.2f Kd=%.2f\n", Kp, Ki, Kd);
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
}

// ============ LOOP ============
void loop() {
  handleRequest();
  
  // Read temperature every second
  if (millis() - lastTempRead >= 1000) {
    lastTempRead = millis();
    bool sensorOk = readTemperature();
    handleRequest();  // reading takes most of a second, so a Stop may have arrived meanwhile
    
    // Log temperature
    tempLog[logIndex] = input;
    logIndex = (logIndex + 1) % LOG_SIZE;
    
    // Never heat without a temperature reading
    if (!sensorOk) {
      if (autoTuning) {
        Serial.println("⚠️ Auto-tune stopped: no temperature reading");
        stopAll();
      }
      heaterOff();
    }
    // Run auto-tune if active
    else if (autoTuning) {
      runAutoTune();
    }
    // Run PID if enabled
    else if (pidEnabled) {
      pid.Compute();
      setHeaterPower(output);
    }
    // Nothing is controlling the heater, so keep it off
    else {
      heaterOff();
    }
    
    // Serial output
    Serial.printf("🌡️ %.1f°C → %.1f°C | Output: %d%% | PID: %s\n",
                  input, setpoint, (int)(output / 2.55),
                  pidEnabled ? "ON" : "OFF");
  }
}
