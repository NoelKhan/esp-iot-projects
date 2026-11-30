/**
 * Stepper Motor Controller (A4988/DRV8825)
 * Precise position control with acceleration
 * Multi-axis coordination
 */

#include <Arduino.h>
#include <AccelStepper.h>
#include <MultiStepper.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Motor 1 (X-axis)
#define MOTOR1_STEP 25
#define MOTOR1_DIR 26
#define MOTOR1_ENABLE 27

// Motor 2 (Y-axis)
#define MOTOR2_STEP 32
#define MOTOR2_DIR 33
#define MOTOR2_ENABLE 14

// Motor 3 (Z-axis)
#define MOTOR3_STEP 12
#define MOTOR3_DIR 13
#define MOTOR3_ENABLE 15

// Endstops (optional)
#define ENDSTOP_X 34
#define ENDSTOP_Y 35
#define ENDSTOP_Z 36

// Motor configuration
#define STEPS_PER_REV 200       // 1.8° stepper = 200 steps
#define MICROSTEPS 16           // A4988 microstepping
#define MAX_SPEED 2000          // steps/sec
#define ACCELERATION 1000       // steps/sec²

// ============ GLOBALS ============
AsyncWebServer server(80);

AccelStepper motor1(AccelStepper::DRIVER, MOTOR1_STEP, MOTOR1_DIR);
AccelStepper motor2(AccelStepper::DRIVER, MOTOR2_STEP, MOTOR2_DIR);
AccelStepper motor3(AccelStepper::DRIVER, MOTOR3_STEP, MOTOR3_DIR);

MultiStepper multiStepper;

bool motorsEnabled = false;
long positions[3] = {0, 0, 0};

// G-code parser state
struct GCodeState {
  float feedRate;           // mm/min
  bool absoluteMode;        // G90/G91
  float currentX, currentY, currentZ;
  bool homed;
} gcode;

// ============ MOTOR CONTROL ============
void enableMotors(bool enable) {
  motorsEnabled = enable;
  digitalWrite(MOTOR1_ENABLE, !enable);  // Active LOW
  digitalWrite(MOTOR2_ENABLE, !enable);
  digitalWrite(MOTOR3_ENABLE, !enable);
  
  Serial.printf("Motors %s\n", enable ? "ENABLED" : "DISABLED");
}

void homeAxis(AccelStepper &motor, int endstopPin, const char* axisName) {
  Serial.printf("🏠 Homing %s axis...\n", axisName);
  
  motor.setMaxSpeed(500);
  motor.setAcceleration(500);
  
  // Move toward endstop
  while (digitalRead(endstopPin) == HIGH) {
    motor.move(-1);
    motor.run();
    delay(1);
  }
  
  // Back off slightly
  motor.move(100);
  while (motor.distanceToGo() != 0) {
    motor.run();
  }
  
  // Slow approach
  motor.setMaxSpeed(100);
  while (digitalRead(endstopPin) == HIGH) {
    motor.move(-1);
    motor.run();
    delay(1);
  }
  
  motor.setCurrentPosition(0);
  motor.setMaxSpeed(MAX_SPEED);
  motor.setAcceleration(ACCELERATION);
  
  Serial.printf("✅ %s axis homed\n", axisName);
}

void homeAll() {
  if (digitalRead(ENDSTOP_X) != HIGH || 
      digitalRead(ENDSTOP_Y) != HIGH || 
      digitalRead(ENDSTOP_Z) != HIGH) {
    Serial.println("⚠️ Endstops not configured");
    return;
  }
  
  homeAxis(motor1, ENDSTOP_X, "X");
  homeAxis(motor2, ENDSTOP_Y, "Y");
  homeAxis(motor3, ENDSTOP_Z, "Z");
  
  gcode.currentX = 0;
  gcode.currentY = 0;
  gcode.currentZ = 0;
  gcode.homed = true;
}

void moveToPosition(long x, long y, long z) {
  positions[0] = x;
  positions[1] = y;
  positions[2] = z;
  
  multiStepper.moveTo(positions);
  
  Serial.printf("→ Moving to X:%ld Y:%ld Z:%ld\n", x, y, z);
  
  while (multiStepper.run()) {
    // Block until complete
  }
  
  Serial.println("✓ Move complete");
}

void moveRelative(long dx, long dy, long dz) {
  long newX = motor1.currentPosition() + dx;
  long newY = motor2.currentPosition() + dy;
  long newZ = motor3.currentPosition() + dz;
  
  moveToPosition(newX, newY, newZ);
}

// ============ G-CODE PARSER ============
void parseGCode(String line) {
  line.trim();
  line.toUpperCase();
  
  if (line.length() == 0 || line.startsWith(";")) {
    return;  // Empty or comment
  }
  
  Serial.println("G-code: " + line);
  
  // G commands
  if (line.startsWith("G0") || line.startsWith("G1")) {
    // Linear move
    float x = gcode.currentX;
    float y = gcode.currentY;
    float z = gcode.currentZ;
    
    int xIdx = line.indexOf("X");
    int yIdx = line.indexOf("Y");
    int zIdx = line.indexOf("Z");
    int fIdx = line.indexOf("F");
    
    if (xIdx >= 0) x = line.substring(xIdx + 1).toFloat();
    if (yIdx >= 0) y = line.substring(yIdx + 1).toFloat();
    if (zIdx >= 0) z = line.substring(zIdx + 1).toFloat();
    if (fIdx >= 0) gcode.feedRate = line.substring(fIdx + 1).toFloat();
    
    // Convert mm to steps (assuming 80 steps/mm for common setup)
    long stepX = x * 80;
    long stepY = y * 80;
    long stepZ = z * 80;
    
    if (gcode.absoluteMode) {
      moveToPosition(stepX, stepY, stepZ);
    } else {
      moveRelative(stepX - gcode.currentX * 80, 
                   stepY - gcode.currentY * 80, 
                   stepZ - gcode.currentZ * 80);
    }
    
    gcode.currentX = x;
    gcode.currentY = y;
    gcode.currentZ = z;
    
  } else if (line.startsWith("G28")) {
    // Home
    homeAll();
    
  } else if (line.startsWith("G90")) {
    // Absolute positioning
    gcode.absoluteMode = true;
    Serial.println("→ Absolute mode");
    
  } else if (line.startsWith("G91")) {
    // Relative positioning
    gcode.absoluteMode = false;
    Serial.println("→ Relative mode");
    
  } else if (line.startsWith("M17")) {
    // Enable motors
    enableMotors(true);
    
  } else if (line.startsWith("M18") || line.startsWith("M84")) {
    // Disable motors
    enableMotors(false);
    
  } else if (line.startsWith("M114")) {
    // Get position
    Serial.printf("Position: X:%.2f Y:%.2f Z:%.2f\n",
                  gcode.currentX, gcode.currentY, gcode.currentZ);
  }
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Stepper Controller</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a1a; color: white; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 800px; margin: 0 auto; padding: 20px; }
    .card { background: #2a2a2a; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .jog-pad { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; max-width: 300px; margin: 20px auto; }
    .jog-btn { padding: 20px; background: #3a3a3a; border: none; border-radius: 10px; color: white; font-size: 1.5em; cursor: pointer; }
    .jog-btn:hover { background: #4a4a4a; }
    .jog-btn:active { background: #667eea; }
    .axis-control { margin: 15px 0; }
    .position { display: flex; justify-content: space-around; margin: 20px 0; }
    .pos-item { text-align: center; }
    .pos-value { font-size: 2em; font-weight: bold; color: #667eea; }
    button { padding: 12px 24px; background: #667eea; color: white; border: none; border-radius: 8px; cursor: pointer; margin: 5px; }
    button:hover { background: #764ba2; }
    textarea { width: 100%; min-height: 200px; background: #0a0a0a; color: #0f0; font-family: 'Courier New'; padding: 15px; border: 2px solid #333; border-radius: 8px; }
    input[type="range"] { width: 100%; }
  </style>
</head>
<body>
  <div class="header">
    <h1>⚙️ Stepper Motor Controller</h1>
  </div>
  <div class="container">
    <div class="card">
      <h3>Current Position</h3>
      <div class="position">
        <div class="pos-item">
          <div class="pos-value" id="posX">0</div>
          <div>X (mm)</div>
        </div>
        <div class="pos-item">
          <div class="pos-value" id="posY">0</div>
          <div>Y (mm)</div>
        </div>
        <div class="pos-item">
          <div class="pos-value" id="posZ">0</div>
          <div>Z (mm)</div>
        </div>
      </div>
      <div style="text-align:center">
        <button onclick="home()">🏠 Home All</button>
        <button onclick="toggleMotors()">⚡ Toggle Motors</button>
        <button onclick="zero()">🎯 Zero Position</button>
      </div>
    </div>
    
    <div class="card">
      <h3>Jog Control</h3>
      <div class="axis-control">
        <label>Step Size: <span id="stepVal">10</span> mm</label>
        <input type="range" id="stepSize" min="1" max="100" value="10" oninput="document.getElementById('stepVal').textContent=this.value">
      </div>
      
      <h4 style="margin-top:20px">XY Plane</h4>
      <div class="jog-pad">
        <div></div>
        <button class="jog-btn" onclick="jog(0,1,0)">↑</button>
        <div></div>
        <button class="jog-btn" onclick="jog(-1,0,0)">←</button>
        <button class="jog-btn" onclick="jog(0,0,0)">●</button>
        <button class="jog-btn" onclick="jog(1,0,0)">→</button>
        <div></div>
        <button class="jog-btn" onclick="jog(0,-1,0)">↓</button>
        <div></div>
      </div>
      
      <h4>Z Axis</h4>
      <div style="text-align:center">
        <button class="jog-btn" onclick="jog(0,0,1)">⬆ Z+</button>
        <button class="jog-btn" onclick="jog(0,0,-1)">⬇ Z-</button>
      </div>
    </div>
    
    <div class="card">
      <h3>G-Code Commands</h3>
      <textarea id="gcode" placeholder="Enter G-code commands...
G28 ; Home all axes
G90 ; Absolute positioning
G0 X10 Y10 Z5 F1000 ; Move to position
G91 ; Relative positioning
G0 X5 ; Move 5mm in X"></textarea>
      <button onclick="sendGCode()">▶️ Execute G-Code</button>
      <button onclick="document.getElementById('gcode').value=''">🗑️ Clear</button>
    </div>
  </div>
  
  <script>
    function jog(x, y, z) {
      const step = document.getElementById('stepSize').value;
      fetch(`/api/jog?x=${x*step}&y=${y*step}&z=${z*step}`);
    }
    
    function home() {
      if (confirm('Home all axes?')) {
        fetch('/api/home');
      }
    }
    
    function toggleMotors() {
      fetch('/api/toggle');
    }
    
    function zero() {
      if (confirm('Set current position as zero?')) {
        fetch('/api/zero');
      }
    }
    
    function sendGCode() {
      const code = document.getElementById('gcode').value;
      fetch('/api/gcode', {
        method: 'POST',
        body: code
      });
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('posX').textContent = d.x.toFixed(2);
          document.getElementById('posY').textContent = d.y.toFixed(2);
          document.getElementById('posZ').textContent = d.z.toFixed(2);
        });
    }
    
    setInterval(update, 500);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n⚙️ Stepper Motor Controller");
  Serial.println("===========================\n");
  
  // Configure motors
  motor1.setMaxSpeed(MAX_SPEED);
  motor1.setAcceleration(ACCELERATION);
  
  motor2.setMaxSpeed(MAX_SPEED);
  motor2.setAcceleration(ACCELERATION);
  
  motor3.setMaxSpeed(MAX_SPEED);
  motor3.setAcceleration(ACCELERATION);
  
  multiStepper.addStepper(motor1);
  multiStepper.addStepper(motor2);
  multiStepper.addStepper(motor3);
  
  // Enable pins
  pinMode(MOTOR1_ENABLE, OUTPUT);
  pinMode(MOTOR2_ENABLE, OUTPUT);
  pinMode(MOTOR3_ENABLE, OUTPUT);
  
  enableMotors(false);  // Start disabled
  
  // Endstops (optional)
  pinMode(ENDSTOP_X, INPUT_PULLUP);
  pinMode(ENDSTOP_Y, INPUT_PULLUP);
  pinMode(ENDSTOP_Z, INPUT_PULLUP);
  
  Serial.println("✅ Motors configured");
  Serial.printf("   Steps/rev: %d (with %dx microstepping)\n", 
                STEPS_PER_REV * MICROSTEPS, MICROSTEPS);
  
  // G-code defaults
  gcode.feedRate = 1000;
  gcode.absoluteMode = true;
  gcode.currentX = 0;
  gcode.currentY = 0;
  gcode.currentZ = 0;
  gcode.homed = false;
  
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
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["x"] = gcode.currentX;
    doc["y"] = gcode.currentY;
    doc["z"] = gcode.currentZ;
    doc["enabled"] = motorsEnabled;
    doc["homed"] = gcode.homed;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/jog", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("x") && request->hasParam("y") && request->hasParam("z")) {
      float x = request->getParam("x")->value().toFloat();
      float y = request->getParam("y")->value().toFloat();
      float z = request->getParam("z")->value().toFloat();
      
      long stepX = x * 80;
      long stepY = y * 80;
      long stepZ = z * 80;
      
      moveRelative(stepX, stepY, stepZ);
      
      gcode.currentX += x;
      gcode.currentY += y;
      gcode.currentZ += z;
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/home", HTTP_GET, [](AsyncWebServerRequest *request){
    homeAll();
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/toggle", HTTP_GET, [](AsyncWebServerRequest *request){
    enableMotors(!motorsEnabled);
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/zero", HTTP_GET, [](AsyncWebServerRequest *request){
    motor1.setCurrentPosition(0);
    motor2.setCurrentPosition(0);
    motor3.setCurrentPosition(0);
    gcode.currentX = 0;
    gcode.currentY = 0;
    gcode.currentZ = 0;
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/gcode", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
      String gcode((char*)data);
      
      // Split by newlines
      int start = 0;
      int end = gcode.indexOf('\n');
      
      while (end >= 0) {
        parseGCode(gcode.substring(start, end));
        start = end + 1;
        end = gcode.indexOf('\n', start);
      }
      
      if (start < gcode.length()) {
        parseGCode(gcode.substring(start));
      }
      
      request->send(200, "text/plain", "OK");
    });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n⚙️ Controller ready\n");
}

// ============ LOOP ============
void loop() {
  // Run motors if moving
  motor1.run();
  motor2.run();
  motor3.run();
}

/*
 * WIRING (A4988/DRV8825):
 *   Driver    ESP32      Stepper
 *   ------    -----      -------
 *   STEP   ── GPIO25  
 *   DIR    ── GPIO26
 *   ENABLE ── GPIO27
 *   VMOT   ── 12-24V     Motor Power
 *   GND    ── GND
 *   1A/1B  ── ──────  ── Coil A
 *   2A/2B  ── ──────  ── Coil B
 * 
 * DRIVER CONFIGURATION:
 * - MS1, MS2, MS3 pins set microstepping:
 *   All LOW  = Full step (200 steps/rev)
 *   MS1 HIGH = Half step (400 steps/rev)
 *   MS1+MS2  = 1/4 step (800 steps/rev)
 *   ALL HIGH = 1/16 step (3200 steps/rev)
 * 
 * - RESET and SLEEP tied to VCC
 * - Current limiting via potentiometer
 * 
 * MOTOR TYPES:
 * - NEMA 17: Common, 200 steps/rev, 1.8°
 * - NEMA 23: Larger, more torque
 * - Bipolar: 4 wires (most common)
 * - Unipolar: 5/6 wires (use bipolar mode)
 * 
 * APPLICATIONS:
 * - CNC machines
 * - 3D printers
 * - Laser engravers
 * - Camera sliders
 * - Robotic arms
 * - Pick-and-place machines
 * 
 * G-CODE BASICS:
 * - G0/G1: Linear move
 * - G28: Home all axes
 * - G90: Absolute positioning
 * - G91: Relative positioning
 * - M17: Enable motors
 * - M18/M84: Disable motors
 * 
 * TIPS:
 * - Add heatsinks to drivers
 * - Tune current limit carefully
 * - Use shielded cables for long runs
 * - Add capacitors across motor supply
 * - Enable motors only when needed
 */
