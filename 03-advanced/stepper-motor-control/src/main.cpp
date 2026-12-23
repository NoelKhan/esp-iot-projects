/**
 * Stepper Motor Controller (A4988/DRV8825)
 * Precise position control with acceleration
 * Multi-axis coordination
 */

#include <Arduino.h>
#include <atomic>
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

// Endstops (optional): a switch to ground on each pin.
// These pins have no pull-up inside the chip. Each needs its own 10k resistor to 3.3 V.
#define ENDSTOP_X 34
#define ENDSTOP_Y 35
#define ENDSTOP_Z 36

// Motor configuration
#define STEPS_PER_REV 200       // 1.8° stepper = 200 steps
#define MICROSTEPS 16           // A4988 microstepping
#define MAX_SPEED 2000          // steps/sec
#define ACCELERATION 1000       // steps/sec²
#define STEPS_PER_MM 80         // Common for a 20-tooth pulley and a GT2 belt

// Limits
#define MAX_TRAVEL_MM 300       // Length of the longest axis. Limits homing, each single move and, once the position is known, the total
#define HOMING_SPEED 500        // steps/sec
#define HOMING_SLOW_SPEED 100   // steps/sec
#define HOMING_BACKOFF 200      // steps
#define ENDSTOP_STABLE_MS 25    // The switch must read pressed for this long, so mains hum on a wire does not count
#define MAX_COMMANDS 64         // Longest G-code program, in commands
#define MAX_GCODE_BYTES 4096

// ============ GLOBALS ============
AsyncWebServer server(80);

AccelStepper motor1(AccelStepper::DRIVER, MOTOR1_STEP, MOTOR1_DIR);
AccelStepper motor2(AccelStepper::DRIVER, MOTOR2_STEP, MOTOR2_DIR);
AccelStepper motor3(AccelStepper::DRIVER, MOTOR3_STEP, MOTOR3_DIR);

MultiStepper multiStepper;

AccelStepper* const motors[3] = {&motor1, &motor2, &motor3};
const int endstopPins[3] = {ENDSTOP_X, ENDSTOP_Y, ENDSTOP_Z};
const char axisNames[3] = {'X', 'Y', 'Z'};

// The web server runs in its own task. Its handlers never touch the motors: they put commands in this queue and
// loop() carries them out one after the other. Only the web task adds and only loop() removes.
enum CommandType { MOVE, JOG, HOME, ABSOLUTE, RELATIVE, ENABLE, DISABLE, ZERO, REPORT, NOTHING };
struct Command {
  CommandType type;
  float mm[3];
  bool given[3];  // Which axes the command names
};
Command queue[MAX_COMMANDS];
std::atomic<uint32_t> queueEnd{0};    // Counts commands added
std::atomic<uint32_t> queueStart{0};  // Counts commands removed

// Stop does not wait in the queue. It also drops everything that was queued before it.
std::atomic<uint32_t> dropUntil{0};
std::atomic<bool> stopRequested{false};
std::atomic<bool> disableRequested{false};

// State for the web page, written by loop()
std::atomic<bool> motorsEnabled{false};
std::atomic<bool> homed{false};
std::atomic<bool> positionKnown{false};  // False until homing or Zero, and again after the motors were off
std::atomic<bool> busy{false};
std::atomic<long> shownSteps[3];
std::atomic<const char*> problem{""};

// State of loop()
bool absoluteMode = true;  // G90/G91
enum Activity { IDLE, MOVING, HOMING_FAST, HOMING_BACK, HOMING_SLOW };
Activity activity = IDLE;
int homingAxis = 0;
long homingStart = 0;
bool endstopLow = false;
unsigned long endstopLowSince = 0;

// ============ MOTOR CONTROL (called from loop() only) ============
void setEnablePins(bool enable) {
  digitalWrite(MOTOR1_ENABLE, !enable);  // Active LOW
  digitalWrite(MOTOR2_ENABLE, !enable);
  digitalWrite(MOTOR3_ENABLE, !enable);
}

void enableMotors(bool enable) {
  if (!enable) {
    // Without current the axes can be pushed by hand or sink
    positionKnown = false;
    homed = false;
  }
  setEnablePins(enable);
  motorsEnabled = enable;
  Serial.printf("Motors %s\n", enable ? "ENABLED" : "DISABLED");
}

// Stops at once. The motors keep holding their position.
void halt() {
  for (int i = 0; i < 3; i++) motors[i]->setCurrentPosition(motors[i]->currentPosition());
  if (activity > MOVING) {
    homed = false;
    positionKnown = false;
  }
  activity = IDLE;
}

// Something went wrong: stop, and drop the rest, because later commands count on this one
void fail(const char* message) {
  halt();
  queueStart = queueEnd.load();
  problem = message;
  Serial.printf("⚠️ %s\n", message);
}

void startMove(const Command& command, bool relative) {
  if (!motorsEnabled) {
    fail("Motors are off. Switch them on first.");
    return;
  }
  if (!relative && !positionKnown) {
    fail("The position is unknown. Home the axes or press Zero Position first.");
    return;
  }
  
  long target[3];
  for (int i = 0; i < 3; i++) {
    long now = motors[i]->currentPosition();
    long steps = lroundf(command.mm[i] * STEPS_PER_MM);
    target[i] = !command.given[i] ? now : relative ? now + steps : steps;
    if (target[i] == now) continue;
    if (homed && target[i] < 0) {
      fail("That move would go past the endstop.");
      return;
    }
    if (positionKnown && labs(target[i]) > (long)MAX_TRAVEL_MM * STEPS_PER_MM) {
      fail("That move is longer than MAX_TRAVEL_MM allows.");
      return;
    }
  }
  
  Serial.printf("→ Moving to X:%ld Y:%ld Z:%ld steps\n", target[0], target[1], target[2]);
  multiStepper.moveTo(target);
  activity = MOVING;
}

void startHomingPhase(Activity phase, float speed) {
  activity = phase;
  homingStart = motors[homingAxis]->currentPosition();
  endstopLow = false;
  motors[homingAxis]->setSpeed(speed);
}

void startHomingAxis(int axis) {
  homingAxis = axis;
  Serial.printf("🏠 Homing %c axis...\n", axisNames[axis]);
  // Already on its switch, for example because it was homed before: first move off it
  if (digitalRead(endstopPins[axis]) != HIGH) startHomingPhase(HOMING_BACK, HOMING_SPEED);
  else startHomingPhase(HOMING_FAST, -HOMING_SPEED);
}

void startHoming() {
  if (!motorsEnabled) {
    fail("Motors are off. Switch them on first.");
    return;
  }
  homed = false;
  positionKnown = false;
  startHomingAxis(0);
}

// True once the switch has read pressed without a break for ENDSTOP_STABLE_MS
bool endstopPressed() {
  if (digitalRead(endstopPins[homingAxis]) == HIGH) {
    endstopLow = false;
    return false;
  }
  if (!endstopLow) {
    endstopLow = true;
    endstopLowSince = millis();
  }
  return millis() - endstopLowSince >= ENDSTOP_STABLE_MS;
}

void updateHoming() {
  AccelStepper& motor = *motors[homingAxis];
  long travelled = labs(motor.currentPosition() - homingStart);
  
  if (activity == HOMING_BACK) {
    if (travelled < HOMING_BACKOFF) {
      motor.runSpeed();
    } else if (digitalRead(endstopPins[homingAxis]) != HIGH) {
      fail("Homing stopped: an endstop stays pressed, or its resistor is missing.");
    } else {
      startHomingPhase(HOMING_SLOW, -HOMING_SLOW_SPEED);
    }
    return;
  }
  
  if (endstopPressed()) {
    if (activity == HOMING_FAST) {
      startHomingPhase(HOMING_BACK, HOMING_SPEED);
      return;
    }
    motor.setCurrentPosition(0);
    Serial.printf("✅ %c axis homed\n", axisNames[homingAxis]);
    if (homingAxis < 2) {
      startHomingAxis(homingAxis + 1);
    } else {
      activity = IDLE;
      homed = true;
      positionKnown = true;
    }
    return;
  }
  
  long limit = activity == HOMING_FAST ? (long)MAX_TRAVEL_MM * STEPS_PER_MM : 2L * HOMING_BACKOFF;
  if (travelled >= limit) {
    fail("Homing stopped: no endstop found.");
    return;
  }
  motor.runSpeed();
}

void runCommand(const Command& command) {
  problem = "";
  switch (command.type) {
    case MOVE: startMove(command, !absoluteMode); break;
    case JOG: startMove(command, true); break;
    case HOME: startHoming(); break;
    case ABSOLUTE: absoluteMode = true; break;
    case RELATIVE: absoluteMode = false; break;
    case ENABLE: enableMotors(true); break;
    case DISABLE: enableMotors(false); break;
    case ZERO:
      if (!motorsEnabled) {
        fail("Motors are off. Switch them on first.");
        break;
      }
      for (int i = 0; i < 3; i++) motors[i]->setCurrentPosition(0);
      positionKnown = true;
      homed = false;  // Zero is no longer at the endstops
      break;
    case REPORT:
      Serial.printf("Position: X:%.2f Y:%.2f Z:%.2f%s\n",
                    motor1.currentPosition() / (float)STEPS_PER_MM, motor2.currentPosition() / (float)STEPS_PER_MM,
                    motor3.currentPosition() / (float)STEPS_PER_MM, positionKnown ? "" : " (unknown, not homed)");
      break;
    case NOTHING: break;
  }
}

// ============ G-CODE PARSER (no motor access, so the web task may use it) ============
// Reads a plain number such as -12.5 at pos and moves pos behind it. Returns false if there is none.
bool readNumber(const String& text, unsigned int& pos, float& number) {
  unsigned int start = pos;
  int digits = 0;
  if (pos < text.length() && (text.charAt(pos) == '-' || text.charAt(pos) == '+')) pos++;
  while (pos < text.length() && text.charAt(pos) >= '0' && text.charAt(pos) <= '9') { pos++; digits++; }
  if (pos < text.length() && text.charAt(pos) == '.') {
    pos++;
    while (pos < text.length() && text.charAt(pos) >= '0' && text.charAt(pos) <= '9') { pos++; digits++; }
  }
  if (digits == 0 || digits > 9) return false;
  number = text.substring(start, pos).toFloat();
  return true;
}

// Reads a whole text as one distance in mm
bool parseDistance(const String& text, float& mm) {
  unsigned int pos = 0;
  return readNumber(text, pos, mm) && pos == text.length() && fabsf(mm) <= MAX_TRAVEL_MM;
}

// Turns one line into a command. Returns false if any part of the line is not understood.
bool parseGCode(String line, Command& command) {
  command = {NOTHING, {0, 0, 0}, {false, false, false}};
  int comment = line.indexOf(';');
  if (comment >= 0) line = line.substring(0, comment);
  line.trim();
  line.toUpperCase();
  if (line.length() == 0) return true;
  
  char letter = line.charAt(0);
  unsigned int pos = 1;
  float code;
  if ((letter != 'G' && letter != 'M') || !readNumber(line, pos, code)) return false;
  
  if (letter == 'G' && (code == 0 || code == 1)) command.type = MOVE;
  else if (letter == 'G' && code == 28) command.type = HOME;
  else if (letter == 'G' && code == 90) command.type = ABSOLUTE;
  else if (letter == 'G' && code == 91) command.type = RELATIVE;
  else if (letter == 'M' && code == 17) command.type = ENABLE;
  else if (letter == 'M' && (code == 18 || code == 84)) command.type = DISABLE;
  else if (letter == 'M' && code == 114) command.type = REPORT;
  else return false;
  
  bool feedGiven = false;
  while (pos < line.length()) {
    char c = line.charAt(pos++);
    if (c == ' ' || c == '\t') continue;
    float value;
    if (command.type != MOVE || !readNumber(line, pos, value)) return false;
    if (c >= 'X' && c <= 'Z') {
      int axis = c - 'X';
      if (command.given[axis] || fabsf(value) > MAX_TRAVEL_MM) return false;
      command.given[axis] = true;
      command.mm[axis] = value;
    } else if (c == 'F' && !feedGiven) {
      feedGiven = true;  // Accepted but not used: every move runs at MAX_SPEED
    } else {
      return false;
    }
  }
  return true;
}

// ============ COMMAND QUEUE (web task) ============
uint32_t queueSpace() {
  return MAX_COMMANDS - (queueEnd - queueStart);
}

bool addCommand(const Command& command) {
  if (queueSpace() == 0) return false;
  queue[queueEnd % MAX_COMMANDS] = command;
  queueEnd++;  // Only now can loop() see it
  return true;
}

bool addCommand(CommandType type) {
  Command command = {type, {0, 0, 0}, {false, false, false}};
  return addCommand(command);
}

// disableRequested is set before stopRequested, so loop() sees both once it sees the stop
void requestStop(bool alsoDisable) {
  dropUntil = queueEnd.load();
  if (alsoDisable) disableRequested = true;
  stopRequested = true;
}

// Checks the whole program before it queues any of it. Returns an empty text if it was accepted.
String addProgram(const String& program) {
  Command command;
  for (int pass = 0; pass < 2; pass++) {
    unsigned int start = 0;
    unsigned int lineNumber = 0;
    uint32_t count = 0;
    while (start < program.length()) {
      int end = program.indexOf('\n', start);
      if (end < 0) end = program.length();
      lineNumber++;
      if (!parseGCode(program.substring(start, end), command)) {
        return "Line " + String(lineNumber) + " is not understood. Nothing was run.";
      }
      if (command.type != NOTHING) {
        // Written behind the end of the queue, where loop() does not look yet
        if (pass == 1) queue[(queueEnd + count) % MAX_COMMANDS] = command;
        count++;
      }
      start = end + 1;
    }
    if (count > queueSpace()) return "Too many commands at once. Nothing was run.";
    if (pass == 1) queueEnd += count;  // loop() gets the whole program at once, so a failure drops all the rest of it
  }
  return "";
}

void answer(AsyncWebServerRequest *request, bool accepted) {
  if (accepted) request->send(200, "text/plain", "OK");
  else request->send(503, "text/plain", "Too many commands are waiting. This one was not run.");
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
      <div id="message" style="text-align:center;color:#ff6b6b;min-height:1.5em"></div>
      <div style="text-align:center">
        <button style="background:#e74c3c;font-size:1.3em" onclick="stop()">🛑 STOP</button>
        <button onclick="home()">🏠 Home All</button>
        <button id="motorBtn" onclick="switchMotors()">⚡ Motors: --</button>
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
        <button class="jog-btn" onclick="stop()">🛑</button>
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
M17 ; Motors on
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
    let enabled = null;  // What the board last said
    let refused = '';
    
    // Sends a command and shows why it was refused or that it did not arrive
    async function call(name, url, options) {
      try {
        const r = await fetch(url, options);
        refused = r.ok ? '' : await r.text();
      } catch (e) {
        refused = name + ' did not reach the board!';
      }
      document.getElementById('message').textContent = refused;
    }
    
    function stop() {
      call('STOP', '/api/stop');
    }
    
    function jog(x, y, z) {
      const step = document.getElementById('stepSize').value;
      call('Jog', `/api/jog?x=${x*step}&y=${y*step}&z=${z*step}`);
    }
    
    function home() {
      if (confirm('Home all axes?')) {
        call('Home', '/api/home');
      }
    }
    
    function switchMotors() {
      if (enabled === null) return;
      call('Motors ' + (enabled ? 'off' : 'on'), '/api/enable?on=' + (enabled ? 0 : 1));
    }
    
    function zero() {
      if (confirm('Set current position as zero?')) {
        call('Zero', '/api/zero');
      }
    }
    
    function sendGCode() {
      const code = document.getElementById('gcode').value;
      call('The G-code', '/api/gcode', {
        method: 'POST',
        body: code
      });
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          for (const axis of ['x', 'y', 'z']) {
            document.getElementById('pos' + axis.toUpperCase()).textContent = d.known ? d[axis].toFixed(2) : '?';
          }
          enabled = d.enabled;
          document.getElementById('motorBtn').textContent = '⚡ Motors: ' + (enabled ? 'ON' : 'OFF');
          document.getElementById('message').textContent = refused || d.problem;
        })
        .catch(() => {
          enabled = null;
          document.getElementById('motorBtn').textContent = '⚡ Motors: --';
          document.getElementById('message').textContent = refused || 'No connection to the board';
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
  // Motors off first. The level is set before the pins become outputs, so the drivers never switch on by themselves.
  setEnablePins(false);
  pinMode(MOTOR1_ENABLE, OUTPUT);
  pinMode(MOTOR2_ENABLE, OUTPUT);
  pinMode(MOTOR3_ENABLE, OUTPUT);
  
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
  
  enableMotors(false);  // Start disabled
  
  // Endstops (optional)
  pinMode(ENDSTOP_X, INPUT);
  pinMode(ENDSTOP_Y, INPUT);
  pinMode(ENDSTOP_Z, INPUT);
  
  Serial.println("✅ Motors configured");
  Serial.printf("   Steps/rev: %d (with %dx microstepping)\n", 
                STEPS_PER_REV * MICROSTEPS, MICROSTEPS);
  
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
    doc["x"] = shownSteps[0] / (float)STEPS_PER_MM;
    doc["y"] = shownSteps[1] / (float)STEPS_PER_MM;
    doc["z"] = shownSteps[2] / (float)STEPS_PER_MM;
    doc["enabled"] = motorsEnabled.load();
    doc["homed"] = homed.load();
    doc["known"] = positionKnown.load();
    doc["busy"] = busy.load();
    doc["problem"] = problem.load();
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/stop", HTTP_GET, [](AsyncWebServerRequest *request){
    requestStop(false);
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/jog", HTTP_GET, [](AsyncWebServerRequest *request){
    const char* names[3] = {"x", "y", "z"};
    Command command = {JOG, {0, 0, 0}, {true, true, true}};
    for (int i = 0; i < 3; i++) {
      if (!request->hasParam(names[i]) || !parseDistance(request->getParam(names[i])->value(), command.mm[i])) {
        request->send(400, "text/plain", "x, y and z must be distances in mm");
        return;
      }
    }
    answer(request, addCommand(command));
  });
  
  server.on("/api/home", HTTP_GET, [](AsyncWebServerRequest *request){
    answer(request, addCommand(HOME));
  });
  
  server.on("/api/enable", HTTP_GET, [](AsyncWebServerRequest *request){
    String on = request->hasParam("on") ? request->getParam("on")->value() : String("");
    if (on == "1") {
      answer(request, addCommand(ENABLE));
    } else if (on == "0") {
      requestStop(true);  // Off does not wait for a move to end
      request->send(200, "text/plain", "OK");
    } else {
      request->send(400, "text/plain", "on must be 1 or 0");
    }
  });
  
  server.on("/api/zero", HTTP_GET, [](AsyncWebServerRequest *request){
    answer(request, addCommand(ZERO));
  });
  
  // The text can arrive in several parts. They are collected in _tempObject, which the library frees by itself.
  server.on("/api/gcode", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request->_tempObject == nullptr) {
      request->send(400, "text/plain", "Send up to " + String(MAX_GCODE_BYTES) + " bytes of G-code as plain text.");
      return;
    }
    String error = addProgram(String((const char*)request->_tempObject));
    if (error.length() > 0) request->send(400, "text/plain", error);
    else request->send(200, "text/plain", "OK");
  }, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
      if (total > MAX_GCODE_BYTES || index + len > total) return;
      if (index == 0 && request->_tempObject == nullptr) request->_tempObject = calloc(total + 1, 1);
      if (request->_tempObject != nullptr) memcpy((char*)request->_tempObject + index, data, len);
    });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n⚙️ Controller ready\n");
}

// ============ LOOP ============
void loop() {
  // Stop comes first, before any step
  if (stopRequested.exchange(false)) {
    halt();
    uint32_t until = dropUntil;
    if ((int32_t)(until - queueStart) > 0) queueStart = until;
    problem = "";
    Serial.println("🛑 Stopped");
    if (disableRequested.exchange(false)) enableMotors(false);
  }
  
  if (activity == MOVING) {
    if (!multiStepper.run()) activity = IDLE;
  } else if (activity != IDLE) {
    updateHoming();
  } else if (queueStart != queueEnd) {
    Command command = queue[queueStart % MAX_COMMANDS];
    queueStart++;
    runCommand(command);
  }
  
  for (int i = 0; i < 3; i++) shownSteps[i] = motors[i]->currentPosition();
  busy = activity != IDLE || queueStart != queueEnd;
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
 * - G28: Home all axes (needs a switch and a 10k pull-up on every axis)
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
