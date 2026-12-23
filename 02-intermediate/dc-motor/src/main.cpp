/**
 * DC Motor Controller with PWM
 * Speed and direction control
 * H-Bridge driver (L298N/L293D/TB6612)
 */

#include <Arduino.h>
#include <ArduinoJson.h>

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

// Motor A pins (L298N)
#define MOTOR_A_EN 25     // Enable/PWM
#define MOTOR_A_IN1 26    // Direction 1
#define MOTOR_A_IN2 27    // Direction 2

// Motor B pins (L298N)
#define MOTOR_B_EN 14     // Enable/PWM
#define MOTOR_B_IN1 12    // Direction 1
#define MOTOR_B_IN2 13    // Direction 2

// PWM settings
#define PWM_FREQ 20000
#define PWM_RESOLUTION 8  // 0-255
#define PWM_CHANNEL_A 0
#define PWM_CHANNEL_B 1

// Speed ramp settings
#define RAMP_STEP 5       // Speed change per step
#define RAMP_DELAY 20     // ms between steps

// ============ GLOBALS ============
AsyncWebServer server(80);

struct Motor {
  int enPin;
  int in1Pin;
  int in2Pin;
  int pwmChannel;
  int speed;          // -255 to 255 (negative = reverse)
  int targetSpeed;
  bool enabled;
} motors[2];

// ============ MOTOR CONTROL ============
// Prototypes (Arduino generates these for .ino sketches)
void initMotor(int index, int enPin, int in1Pin, int in2Pin, int pwmChannel);
void setMotorSpeed(int index, int speed);
void applyMotorSpeed(int index, int speed);
void stopMotor(int index);
void stopAll();
void brakeMotor(int index);
void updateRamps();
void forward(int speed);
void reverse(int speed);
void turnLeft(int speed);
void turnRight(int speed);

void initMotor(int index, int enPin, int in1Pin, int in2Pin, int pwmChannel) {
  motors[index].enPin = enPin;
  motors[index].in1Pin = in1Pin;
  motors[index].in2Pin = in2Pin;
  motors[index].pwmChannel = pwmChannel;
  motors[index].speed = 0;
  motors[index].targetSpeed = 0;
  motors[index].enabled = false;
  
  pinMode(in1Pin, OUTPUT);
  pinMode(in2Pin, OUTPUT);
  
  #ifdef ESP32
    ledcSetup(pwmChannel, PWM_FREQ, PWM_RESOLUTION);
    ledcAttachPin(enPin, pwmChannel);
  #elif defined(ESP8266)
    pinMode(enPin, OUTPUT);
  #endif
}

void setMotorSpeed(int index, int speed) {
  if (index < 0 || index > 1) return;
  
  Motor& m = motors[index];
  
  // Constrain speed
  speed = constrain(speed, -255, 255);
  m.targetSpeed = speed;
  
  // For immediate response, set directly
  applyMotorSpeed(index, speed);
}

void applyMotorSpeed(int index, int speed) {
  Motor& m = motors[index];
  m.speed = speed;
  
  if (speed == 0) {
    // Stop - brake
    digitalWrite(m.in1Pin, LOW);
    digitalWrite(m.in2Pin, LOW);
    #ifdef ESP32
      ledcWrite(m.pwmChannel, 0);
    #else
      analogWrite(m.enPin, 0);
    #endif
  }
  else if (speed > 0) {
    // Forward
    digitalWrite(m.in1Pin, HIGH);
    digitalWrite(m.in2Pin, LOW);
    #ifdef ESP32
      ledcWrite(m.pwmChannel, speed);
    #else
      analogWrite(m.enPin, speed);
    #endif
  }
  else {
    // Reverse
    digitalWrite(m.in1Pin, LOW);
    digitalWrite(m.in2Pin, HIGH);
    #ifdef ESP32
      ledcWrite(m.pwmChannel, -speed);
    #else
      analogWrite(m.enPin, -speed);
    #endif
  }
  
  Serial.printf("🔧 Motor %c: %d%% %s\n", 
                'A' + index, 
                abs(speed) * 100 / 255,
                speed > 0 ? "FWD" : speed < 0 ? "REV" : "STOP");
}

void stopMotor(int index) {
  setMotorSpeed(index, 0);
}

void stopAll() {
  stopMotor(0);
  stopMotor(1);
}

void brakeMotor(int index) {
  Motor& m = motors[index];
  
  // Active brake - both inputs HIGH
  digitalWrite(m.in1Pin, HIGH);
  digitalWrite(m.in2Pin, HIGH);
  
  m.speed = 0;
  m.targetSpeed = 0;
  
  Serial.printf("🛑 Motor %c: BRAKE\n", 'A' + index);
}

// ============ RAMP CONTROL ============
void updateRamps() {
  for (int i = 0; i < 2; i++) {
    Motor& m = motors[i];
    
    if (m.speed != m.targetSpeed) {
      int diff = m.targetSpeed - m.speed;
      int step = constrain(diff, -RAMP_STEP, RAMP_STEP);
      applyMotorSpeed(i, m.speed + step);
    }
  }
}

// ============ PRESET MOVEMENTS ============
void forward(int speed = 200) {
  setMotorSpeed(0, speed);
  setMotorSpeed(1, speed);
}

void reverse(int speed = 200) {
  setMotorSpeed(0, -speed);
  setMotorSpeed(1, -speed);
}

void turnLeft(int speed = 150) {
  setMotorSpeed(0, -speed);
  setMotorSpeed(1, speed);
}

void turnRight(int speed = 150) {
  setMotorSpeed(0, speed);
  setMotorSpeed(1, -speed);
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Motor Controller</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #9b59b6 0%, #8e44ad 100%); padding: 20px; text-align: center; }
    .container { max-width: 500px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .motor-control { margin-bottom: 25px; }
    .motor-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 15px; }
    .motor-name { font-size: 1.2em; font-weight: bold; }
    .motor-speed { font-size: 1.5em; color: #9b59b6; }
    .slider-container { display: flex; align-items: center; gap: 10px; }
    input[type="range"] { flex: 1; height: 25px; -webkit-appearance: none; background: linear-gradient(to right, #e74c3c 0%, #333 45%, #333 55%, #27ae60 100%); border-radius: 12px; }
    input[type="range"]::-webkit-slider-thumb { -webkit-appearance: none; width: 30px; height: 30px; background: #fff; border-radius: 50%; cursor: pointer; }
    .quick-btns { display: flex; gap: 5px; margin-top: 10px; }
    .quick-btns button { flex: 1; padding: 10px; font-size: 0.8em; }
    button { background: #9b59b6; color: white; border: none; padding: 15px; border-radius: 10px; cursor: pointer; font-size: 1em; }
    button:hover { background: #8e44ad; }
    button.stop { background: #e74c3c; }
    .direction-pad { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; max-width: 250px; margin: 0 auto; }
    .direction-pad button { aspect-ratio: 1; font-size: 1.5em; }
    .direction-pad .center { background: #e74c3c; }
    .presets { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🔧 DC Motor Controller</h1>
  </div>
  <div class="container">
    <div class="card">
      <h3 style="margin-bottom:20px">Individual Motors</h3>
      
      <div class="motor-control">
        <div class="motor-header">
          <span class="motor-name">Motor A</span>
          <span class="motor-speed" id="speedA">0%</span>
        </div>
        <div class="slider-container">
          <span>REV</span>
          <input type="range" min="-255" max="255" value="0" id="sliderA" oninput="setMotor(0, this.value)">
          <span>FWD</span>
        </div>
        <div class="quick-btns">
          <button onclick="setMotor(0, -255)">-100%</button>
          <button onclick="setMotor(0, -128)">-50%</button>
          <button onclick="setMotor(0, 0)" class="stop">STOP</button>
          <button onclick="setMotor(0, 128)">50%</button>
          <button onclick="setMotor(0, 255)">100%</button>
        </div>
      </div>
      
      <div class="motor-control">
        <div class="motor-header">
          <span class="motor-name">Motor B</span>
          <span class="motor-speed" id="speedB">0%</span>
        </div>
        <div class="slider-container">
          <span>REV</span>
          <input type="range" min="-255" max="255" value="0" id="sliderB" oninput="setMotor(1, this.value)">
          <span>FWD</span>
        </div>
        <div class="quick-btns">
          <button onclick="setMotor(1, -255)">-100%</button>
          <button onclick="setMotor(1, -128)">-50%</button>
          <button onclick="setMotor(1, 0)" class="stop">STOP</button>
          <button onclick="setMotor(1, 128)">50%</button>
          <button onclick="setMotor(1, 255)">100%</button>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">🎮 Direction Control</h3>
      <div class="direction-pad">
        <div></div>
        <button onmousedown="move('forward')" onmouseup="move('stop')" ontouchstart="move('forward')" ontouchend="move('stop')">⬆️</button>
        <div></div>
        <button onmousedown="move('left')" onmouseup="move('stop')" ontouchstart="move('left')" ontouchend="move('stop')">⬅️</button>
        <button class="center" onclick="move('stop')">⏹️</button>
        <button onmousedown="move('right')" onmouseup="move('stop')" ontouchstart="move('right')" ontouchend="move('stop')">➡️</button>
        <div></div>
        <button onmousedown="move('reverse')" onmouseup="move('stop')" ontouchstart="move('reverse')" ontouchend="move('stop')">⬇️</button>
        <div></div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">⚡ Quick Actions</h3>
      <div class="presets">
        <button onclick="move('stop')" class="stop">🛑 STOP ALL</button>
        <button onclick="move('brake')">🔒 BRAKE</button>
      </div>
    </div>
  </div>
  
  <script>
    function setMotor(index, speed) {
      speed = parseInt(speed);
      document.getElementById('slider' + (index === 0 ? 'A' : 'B')).value = speed;
      document.getElementById('speed' + (index === 0 ? 'A' : 'B')).textContent = 
        Math.round(Math.abs(speed) * 100 / 255) + '%' + (speed < 0 ? ' REV' : speed > 0 ? ' FWD' : '');
      fetch('/api/motor?index=' + index + '&speed=' + speed);
    }
    
    function move(dir) {
      fetch('/api/move?dir=' + dir);
      if (dir === 'stop') {
        document.getElementById('sliderA').value = 0;
        document.getElementById('sliderB').value = 0;
        document.getElementById('speedA').textContent = '0%';
        document.getElementById('speedB').textContent = '0%';
      }
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('sliderA').value = d.speedA;
          document.getElementById('sliderB').value = d.speedB;
          document.getElementById('speedA').textContent = 
            Math.round(Math.abs(d.speedA) * 100 / 255) + '%' + (d.speedA < 0 ? ' REV' : d.speedA > 0 ? ' FWD' : '');
          document.getElementById('speedB').textContent = 
            Math.round(Math.abs(d.speedB) * 100 / 255) + '%' + (d.speedB < 0 ? ' REV' : d.speedB > 0 ? ' FWD' : '');
        });
    }
    
    setInterval(update, 1000);
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔧 DC Motor Controller");
  Serial.println("======================\n");
  
  // Initialize motors
  initMotor(0, MOTOR_A_EN, MOTOR_A_IN1, MOTOR_A_IN2, PWM_CHANNEL_A);
  initMotor(1, MOTOR_B_EN, MOTOR_B_IN1, MOTOR_B_IN2, PWM_CHANNEL_B);
  
  Serial.println("✅ Motors initialized");
  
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
  
  server.on("/api/motor", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("index") && request->hasParam("speed")) {
      int index = request->getParam("index")->value().toInt();
      int speed = request->getParam("speed")->value().toInt();
      setMotorSpeed(index, speed);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/move", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("dir")) {
      String dir = request->getParam("dir")->value();
      if (dir == "forward") forward();
      else if (dir == "reverse") reverse();
      else if (dir == "left") turnLeft();
      else if (dir == "right") turnRight();
      else if (dir == "stop") stopAll();
      else if (dir == "brake") { brakeMotor(0); brakeMotor(1); }
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["speedA"] = motors[0].speed;
    doc["speedB"] = motors[1].speed;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   a:100    - Motor A 100 (fwd)");
  Serial.println("   b:-50    - Motor B -50 (rev)");
  Serial.println("   stop     - Stop all");
  Serial.println("   forward  - Both forward");
  Serial.println("   left/right - Turn\n");
}

// ============ LOOP ============
void loop() {
  // Update ramps for smooth acceleration
  static unsigned long lastRamp = 0;
  if (millis() - lastRamp >= RAMP_DELAY) {
    lastRamp = millis();
    updateRamps();
  }
  
  // Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd.startsWith("a:")) {
      int speed = cmd.substring(2).toInt();
      setMotorSpeed(0, speed);
    }
    else if (cmd.startsWith("b:")) {
      int speed = cmd.substring(2).toInt();
      setMotorSpeed(1, speed);
    }
    else if (cmd == "stop") stopAll();
    else if (cmd == "forward" || cmd == "fwd") forward();
    else if (cmd == "reverse" || cmd == "rev") reverse();
    else if (cmd == "left") turnLeft();
    else if (cmd == "right") turnRight();
    else if (cmd == "brake") { brakeMotor(0); brakeMotor(1); }
  }
}
