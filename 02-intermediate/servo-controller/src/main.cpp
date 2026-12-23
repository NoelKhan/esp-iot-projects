/**
 * Servo Motor Controller
 * Multiple servo control with web interface
 * Smooth motion with easing functions
 */

#include <Arduino.h>
#include <atomic>

#ifdef ESP32
  #include <WiFi.h>
  #include <ESP32Servo.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <Servo.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Servo pins
#define SERVO1_PIN 13
#define SERVO2_PIN 12
#define SERVO3_PIN 14
#define SERVO4_PIN 27

#define NUM_SERVOS 4

// Servo limits
#define SERVO_MIN 0
#define SERVO_MAX 180
#define SERVO_CENTER 90

// ============ GLOBALS ============
Servo servos[NUM_SERVOS];
int servoPins[NUM_SERVOS] = {SERVO1_PIN, SERVO2_PIN, SERVO3_PIN, SERVO4_PIN};
int servoPositions[NUM_SERVOS] = {90, 90, 90, 90};
int servoTargets[NUM_SERVOS] = {90, 90, 90, 90};

AsyncWebServer server(80);

// The web server runs in its own task. It only leaves requests here, and loop() moves the servos.
#define NO_REQUEST -1
std::atomic<int> requestedPosition[NUM_SERVOS];
enum Preset { PRESET_NONE, PRESET_CENTER, PRESET_WAVE, PRESET_SWEEP };
std::atomic<int> requestedPreset{PRESET_NONE};

// Reads a whole number from 0 to max. Returns false for anything else, so a missing number never counts as 0.
bool parseNumber(const String& text, int max, int& number) {
  if (text.length() < 1 || text.length() > 3) return false;
  for (unsigned int i = 0; i < text.length(); i++) {
    if (text.charAt(i) < '0' || text.charAt(i) > '9') return false;
  }
  number = text.toInt();
  return number <= max;
}

// True when a new web command is waiting. A running preset then stops where it is.
bool webCommandWaiting() {
  if (requestedPreset != PRESET_NONE) return true;
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (requestedPosition[i] != NO_REQUEST) return true;
  }
  return false;
}

// ============ EASING FUNCTIONS ============
float easeInOut(float t) {
  return t < 0.5 ? 2 * t * t : -1 + (4 - 2 * t) * t;
}

float easeOut(float t) {
  return t * (2 - t);
}

// ============ SERVO CONTROL ============
void setServoPosition(int index, int position) {
  if (index < 0 || index >= NUM_SERVOS) return;
  position = constrain(position, SERVO_MIN, SERVO_MAX);
  servoTargets[index] = position;
}

void setAllServos(int position) {
  for (int i = 0; i < NUM_SERVOS; i++) {
    setServoPosition(i, position);
  }
}

// Moves a servo now. The target moves along, so updateServos() does not pull it back afterwards.
void moveNow(int index, int position) {
  servos[index].write(position);
  servoPositions[index] = position;
  servoTargets[index] = position;
}

// Returns false if a new web command interrupted the move.
bool smoothMove(int index, int target, int duration = 500) {
  if (index < 0 || index >= NUM_SERVOS) return true;
  
  int start = servoPositions[index];
  int distance = target - start;
  unsigned long startTime = millis();
  
  while (millis() - startTime < duration) {
    float t = (float)(millis() - startTime) / duration;
    float eased = easeInOut(t);
    int pos = start + (distance * eased);
    moveNow(index, pos);
    delay(10);
    if (webCommandWaiting()) return false;
  }
  
  moveNow(index, target);
  return true;
}

void updateServos() {
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (servoPositions[i] != servoTargets[i]) {
      // Smooth movement
      int diff = servoTargets[i] - servoPositions[i];
      int step = constrain(diff, -3, 3);  // Max 3 degrees per update
      servoPositions[i] += step;
      servos[i].write(servoPositions[i]);
    }
  }
}

// ============ PRESET MOVEMENTS ============
void waveSequence() {
  Serial.println("👋 Wave sequence");
  for (int cycle = 0; cycle < 3; cycle++) {
    for (int i = 0; i < NUM_SERVOS; i++) {
      if (!smoothMove(i, 45, 200)) return;
    }
    for (int i = 0; i < NUM_SERVOS; i++) {
      if (!smoothMove(i, 135, 200)) return;
    }
  }
  setAllServos(90);
}

void sweepAll() {
  Serial.println("🔄 Sweep all");
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (!smoothMove(i, 0, 500)) return;
  }
  for (int pos = 0; pos <= 180; pos += 5) {
    for (int i = 0; i < NUM_SERVOS; i++) moveNow(i, pos);
    delay(30);
    if (webCommandWaiting()) return;
  }
  for (int pos = 180; pos >= 0; pos -= 5) {
    for (int i = 0; i < NUM_SERVOS; i++) moveNow(i, pos);
    delay(30);
    if (webCommandWaiting()) return;
  }
}

void centerAll() {
  Serial.println("⚖️ Center all");
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (!smoothMove(i, 90, 500)) return;
  }
}

void runWebRequests() {
  for (int i = 0; i < NUM_SERVOS; i++) {
    int position = requestedPosition[i].exchange(NO_REQUEST);
    if (position == NO_REQUEST) continue;
    setServoPosition(i, position);
    Serial.printf("🎮 Servo %d → %d°\n", i + 1, position);
  }
  int preset = requestedPreset.exchange(PRESET_NONE);
  if (preset == PRESET_CENTER) centerAll();
  else if (preset == PRESET_WAVE) waveSequence();
  else if (preset == PRESET_SWEEP) sweepAll();
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Servo Controller</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #2ecc71 0%, #27ae60 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .servo-control { margin-bottom: 20px; }
    .servo-header { display: flex; justify-content: space-between; margin-bottom: 10px; }
    .servo-name { font-weight: bold; }
    .servo-value { color: #2ecc71; font-size: 1.2em; }
    input[type="range"] { width: 100%; height: 20px; -webkit-appearance: none; background: #0f0f1a; border-radius: 10px; outline: none; }
    input[type="range"]::-webkit-slider-thumb { -webkit-appearance: none; width: 30px; height: 30px; background: #2ecc71; border-radius: 50%; cursor: pointer; }
    .presets { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
    button { background: #3498db; color: white; border: none; padding: 15px; border-radius: 10px; cursor: pointer; font-size: 1em; }
    button:hover { background: #2980b9; }
    button.center { background: #2ecc71; }
    button.wave { background: #9b59b6; }
    button.sweep { background: #e67e22; }
    .quick-btns { display: flex; gap: 5px; margin-top: 10px; }
    .quick-btns button { flex: 1; padding: 8px; font-size: 0.8em; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🎮 Servo Controller</h1>
  </div>
  <div class="container">
    <div class="card">
      <h3 style="margin-bottom:20px">Individual Control</h3>
      <div id="servos"></div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">Presets</h3>
      <div class="presets">
        <button class="center" onclick="preset('center')">⚖️ Center All</button>
        <button class="wave" onclick="preset('wave')">👋 Wave</button>
        <button class="sweep" onclick="preset('sweep')">🔄 Sweep</button>
        <button onclick="preset('random')">🎲 Random</button>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">All Servos</h3>
      <input type="range" min="0" max="180" value="90" id="allSlider" oninput="setAll(this.value)">
      <div class="quick-btns">
        <button onclick="setAll(0)">0°</button>
        <button onclick="setAll(45)">45°</button>
        <button onclick="setAll(90)">90°</button>
        <button onclick="setAll(135)">135°</button>
        <button onclick="setAll(180)">180°</button>
      </div>
    </div>
  </div>
  
  <script>
    const NUM_SERVOS = 4;
    let positions = [90, 90, 90, 90];
    
    function init() {
      const container = document.getElementById('servos');
      for (let i = 0; i < NUM_SERVOS; i++) {
        container.innerHTML += `
          <div class="servo-control">
            <div class="servo-header">
              <span class="servo-name">Servo ${i + 1}</span>
              <span class="servo-value" id="val${i}">90°</span>
            </div>
            <input type="range" min="0" max="180" value="90" 
                   id="servo${i}" oninput="setServo(${i}, this.value)">
            <div class="quick-btns">
              <button onclick="setServo(${i}, 0)">0°</button>
              <button onclick="setServo(${i}, 90)">90°</button>
              <button onclick="setServo(${i}, 180)">180°</button>
            </div>
          </div>
        `;
      }
    }
    
    function setServo(index, value) {
      positions[index] = parseInt(value);
      document.getElementById('val' + index).textContent = value + '°';
      document.getElementById('servo' + index).value = value;
      fetch('/api/servo?index=' + index + '&pos=' + value);
    }
    
    function setAll(value) {
      for (let i = 0; i < NUM_SERVOS; i++) {
        setServo(i, value);
      }
      document.getElementById('allSlider').value = value;
    }
    
    function preset(name) {
      if (name !== 'random') {
        fetch('/api/preset?name=' + name);
      } else {
        for (let i = 0; i < NUM_SERVOS; i++) {
          setServo(i, Math.floor(Math.random() * 180));
        }
      }
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          for (let i = 0; i < NUM_SERVOS; i++) {
            document.getElementById('val' + i).textContent = d.positions[i] + '°';
            document.getElementById('servo' + i).value = d.positions[i];
          }
        });
    }
    
    init();
    setInterval(update, 1000);
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  for (int i = 0; i < NUM_SERVOS; i++) requestedPosition[i] = NO_REQUEST;
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🎮 Servo Motor Controller");
  Serial.println("=========================\n");
  
  // Initialize servos
  #ifdef ESP32
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);
  #endif
  
  for (int i = 0; i < NUM_SERVOS; i++) {
    servos[i].attach(servoPins[i]);
    servos[i].write(90);
    Serial.printf("✅ Servo %d attached to GPIO %d\n", i + 1, servoPins[i]);
  }
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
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
  
  server.on("/api/servo", HTTP_GET, [](AsyncWebServerRequest *request){
    int index, pos;
    if (!request->hasParam("index") || !request->hasParam("pos") ||
        !parseNumber(request->getParam("index")->value(), NUM_SERVOS - 1, index) ||
        !parseNumber(request->getParam("pos")->value(), SERVO_MAX, pos)) {
      request->send(400, "text/plain", "index must be 0 to 3 and pos 0 to 180");
      return;
    }
    requestedPosition[index] = pos;
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/preset", HTTP_GET, [](AsyncWebServerRequest *request){
    String name = request->hasParam("name") ? request->getParam("name")->value() : String("");
    if (name == "center") requestedPreset = PRESET_CENTER;
    else if (name == "wave") requestedPreset = PRESET_WAVE;
    else if (name == "sweep") requestedPreset = PRESET_SWEEP;
    else {
      request->send(400, "text/plain", "unknown preset");
      return;
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{\"positions\":[";
    for (int i = 0; i < NUM_SERVOS; i++) {
      if (i > 0) json += ",";
      json += String(servoPositions[i]);
    }
    json += "]}";
    request->send(200, "application/json", json);
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   s1:90    - Set servo 1 to 90°");
  Serial.println("   all:45   - Set all to 45°");
  Serial.println("   center   - Center all servos");
  Serial.println("   wave     - Wave sequence");
  Serial.println("   sweep    - Sweep all\n");
}

// ============ SERIAL COMMANDS ============
void runCommand(const String& cmd) {
  int servo, pos;
  int colon = cmd.indexOf(':');
  
  if (cmd == "center") centerAll();
  else if (cmd == "wave") waveSequence();
  else if (cmd == "sweep") sweepAll();
  else if (colon > 0 && parseNumber(cmd.substring(colon + 1), SERVO_MAX, pos)) {
    if (cmd.startsWith("all:")) {
      setAllServos(pos);
      Serial.printf("All servos → %d°\n", pos);
    } else if (cmd.startsWith("s") && parseNumber(cmd.substring(1, colon), NUM_SERVOS, servo) && servo >= 1) {
      setServoPosition(servo - 1, pos);
      Serial.printf("Servo %d → %d°\n", servo, pos);
    } else {
      Serial.println("❌ Unknown servo, nothing moved");
    }
  } else {
    Serial.println("❌ Not understood, nothing moved. Angles are whole numbers from 0 to 180");
  }
}

// ============ LOOP ============
void loop() {
  runWebRequests();
  
  // Smooth servo updates
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate >= 20) {
    lastUpdate = millis();
    updateServos();
  }
  
  // Serial commands: collect a whole line, however long the typing takes
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.length() < 32) line += c;  // No command is this long, so a cut-off line is refused
      continue;
    }
    String cmd = line;
    line = "";
    cmd.trim();
    cmd.toLowerCase();
    if (cmd.length() > 0) runCommand(cmd);
  }
}
