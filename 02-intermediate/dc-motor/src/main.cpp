/**
 * DC Motor Controller with PWM
 * Speed and direction control
 * H-Bridge driver (L298N/L293D/TB6612)
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <atomic>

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

// How long the motors run on one command
#define WEB_RUN_MS 1000      // The page repeats its command every 250 ms. Without repeats the motors stop
#define SERIAL_RUN_MS 10000  // Nothing repeats a serial command, so it ends after this time

// ============ GLOBALS ============
AsyncWebServer server(80);

struct Motor {
  int enPin;
  int in1Pin;
  int in2Pin;
  int pwmChannel;
  std::atomic<int> speed;  // -255 to 255 (negative = reverse)
} motors[2];

// Only loop() drives the motors. It alone changes these four
bool running = false;
unsigned long lastCommand = 0;
unsigned long runFor = 0;
std::atomic<bool> webRunning{false};    // running for a web page, not for a serial command

// The web handlers leave their wishes here for loop()
std::atomic<uint32_t> driveRequest{0};  // see packRequest()
std::atomic<bool> brakeWanted{false};   // whether the last web stop was a brake

// Every stop raises the stop number. A page sends the number it knows with each start, so a start that was
// on its way when the motors were stopped is refused. Two counters, because each may only have one writer
std::atomic<uint32_t> webStops{0};      // changed by the web handlers
std::atomic<uint32_t> boardStops{0};    // changed by loop()

long stopNumber() {
  return webStops + boardStops;
}

// ============ MOTOR CONTROL ============
void setPwm(int index, int duty) {
  #ifdef ESP32
    ledcWrite(motors[index].pwmChannel, duty);
  #else
    analogWrite(motors[index].enPin, duty);
  #endif
}

void initMotor(int index, int enPin, int in1Pin, int in2Pin, int pwmChannel) {
  motors[index].enPin = enPin;
  motors[index].in1Pin = in1Pin;
  motors[index].in2Pin = in2Pin;
  motors[index].pwmChannel = pwmChannel;
  motors[index].speed = 0;
  
  // Set the level first, or the pins could be high for a moment
  for (int pin : {enPin, in1Pin, in2Pin}) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  #ifdef ESP32
    ledcSetup(pwmChannel, PWM_FREQ, PWM_RESOLUTION);
    ledcAttachPin(enPin, pwmChannel);
  #else
    analogWriteRange(255);
    analogWriteFreq(PWM_FREQ);
  #endif
  setPwm(index, 0);
}

void setMotorSpeed(int index, int speed) {
  Motor& m = motors[index];
  if ((speed > 0) != (m.speed > 0) || (speed < 0) != (m.speed < 0) || speed == 0) {
    setPwm(index, 0);
    digitalWrite(m.in1Pin, speed > 0 ? HIGH : LOW);
    digitalWrite(m.in2Pin, speed < 0 ? HIGH : LOW);
  }
  setPwm(index, abs(speed));
  if (speed == m.speed) return;  // a repeat, nothing to report
  
  m.speed = speed;
  Serial.printf("🔧 Motor %c: %d%% %s\n", 
                'A' + index, 
                abs(speed) * 100 / 255,
                speed > 0 ? "FWD" : speed < 0 ? "REV" : "STOP");
}

void drive(int speedA, int speedB, unsigned long ms, bool fromWeb) {
  setMotorSpeed(0, speedA);
  setMotorSpeed(1, speedB);
  running = speedA != 0 || speedB != 0;
  lastCommand = millis();
  runFor = ms;
  webRunning = running && fromWeb;
}

// The motors turn freely
void stopAll() {
  drive(0, 0, 0, false);
}

// Active brake: both inputs HIGH at full duty. Lasts until the next command
void brakeAll() {
  stopAll();
  for (int i = 0; i < 2; i++) {
    digitalWrite(motors[i].in1Pin, HIGH);
    digitalWrite(motors[i].in2Pin, HIGH);
    setPwm(i, 255);
  }
  Serial.println("🛑 BRAKE");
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
    .direction-pad button { aspect-ratio: 1; font-size: 1.5em; touch-action: none; user-select: none; -webkit-user-select: none; -webkit-touch-callout: none; }
    .message { min-height: 1.4em; margin-bottom: 10px; color: #f1c40f; }
    .direction-pad .center { background: #e74c3c; }
    .presets { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🔧 DC Motor Controller</h1>
  </div>
  <div class="container">
    <p class="message" id="message"></p>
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
          <button onpointerdown="setMotor(0, 0)" onclick="setMotor(0, 0)" class="stop">STOP</button>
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
          <button onpointerdown="setMotor(1, 0)" onclick="setMotor(1, 0)" class="stop">STOP</button>
          <button onclick="setMotor(1, 128)">50%</button>
          <button onclick="setMotor(1, 255)">100%</button>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">🎮 Direction Control</h3>
      <div class="direction-pad">
        <div></div>
        <button data-dir="forward">⬆️</button>
        <div></div>
        <button data-dir="left">⬅️</button>
        <button class="center" onpointerdown="stop('stop')" onclick="stop('stop')">⏹️</button>
        <button data-dir="right">➡️</button>
        <div></div>
        <button data-dir="reverse">⬇️</button>
        <div></div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">⚡ Quick Actions</h3>
      <div class="presets">
        <button onpointerdown="stop('stop')" onclick="stop('stop')" class="stop">🛑 STOP ALL</button>
        <button onclick="stop('brake')">🔒 BRAKE</button>
      </div>
    </div>
  </div>
  
  <script>
    // While a motor should run, this page repeats the speeds four times a second. The board stops the motors
    // one second after the last one, so they also stop when the page, the phone or the Wi-Fi is gone
    const pageId = 1 + Math.floor(Math.random() * 1.9e9);
    const DIRECTIONS = { forward: [200, 200], reverse: [-200, -200], left: [-150, 150], right: [150, -150] };
    const LOST = '⚠️ No connection to the board';
    const DROPPED = '⚠️ No answer from the board. The motors stop by themselves after one second. Press again to start';
    let wanted = null;     // [A, B] while this page drives
    let held = false;      // a direction button is held down
    let stopping = '';     // 'stop' or 'brake' until the board has confirmed it
    let stops = null;      // the stop number of the board, sent with each start
    let number = 0;        // rises with each request, so the board can ignore older ones
    let driving = null;    // the request on its way. Only one at a time
    let confirmed = 0;     // when the start was pressed, or the board last confirmed it
    let actions = 0;       // rises with each press, to spot a status answer that is older
    
    const el = id => document.getElementById(id);
    function say(text) { el('message').textContent = text; }
    
    async function ask(url, ms, control = new AbortController()) {
      const timer = setTimeout(() => control.abort(), ms);
      try {
        const r = await fetch(url, { signal: control.signal, cache: 'no-store', keepalive: true });
        return { code: r.status, ...await r.json() };
      } finally {
        clearTimeout(timer);
      }
    }
    
    function show(speeds) {
      ['A', 'B'].forEach((name, i) => {
        const v = speeds[i];
        el('slider' + name).value = v;
        el('speed' + name).textContent = Math.round(Math.abs(v) * 100 / 255) + '%' + (v < 0 ? ' REV' : v > 0 ? ' FWD' : '');
      });
    }
    
    function drive(speeds) {
      if (!wanted) confirmed = Date.now();
      actions++;
      wanted = speeds;
      show(speeds);
      pump();
    }
    
    // A start that the board has not confirmed for a second is dropped. Otherwise the motors could start
    // minutes later, when the network returns and nobody expects it. The browser may still deliver a request
    // that was given up here, so the board gets a STOP too: that makes the request out of date
    function giveUp() {
      wanted = null;
      held = false;
      if (driving) driving.abort();
      show([0, 0]);
      if (stopping) return;  // nothing was sent, and a BRAKE on its way must stay one
      say(DROPPED);
      stopping = 'stop';
      sendStop();
    }
    
    async function pump() {
      if (wanted && Date.now() - confirmed > 1000) giveUp();
      if (!wanted || stopping || driving || stops === null) return;
      const sent = wanted, sentAt = Date.now(), control = driving = new AbortController();
      try {
        const d = await ask('/api/drive?a=' + sent[0] + '&b=' + sent[1] + '&stops=' + stops + '&page=' + pageId + '&n=' + (++number), 400, control);
        if (wanted && d.code === 200) {
          confirmed = sentAt;
          say('');
        }
        if (wanted && d.code !== 200) {
          wanted = null;
          held = false;
          stops = d.stops;
          show([d.speedA, d.speedB]);
          say('⚠️ ' + d.error);
        }
      } catch (e) {
        if (wanted) say('⚠️ No answer from the board, trying again');
      }
      driving = null;
      if (wanted && wanted !== sent) pump();
    }
    
    function stop(kind) {
      actions++;
      wanted = null;
      held = false;
      if (driving) driving.abort();
      stopping = kind;
      say('');
      show([0, 0]);
      sendStop();
    }
    
    async function sendStop() {
      const kind = stopping;
      try {
        const d = await ask('/api/move?dir=' + kind + '&page=' + pageId + '&n=' + (++number), 1000);
        if (stopping !== kind || d.code !== 200) return;
        stopping = '';
        stops = d.stops;
        if (el('message').textContent !== DROPPED) say('');
        pump();
      } catch (e) {
        if (stopping && el('message').textContent !== DROPPED) say('⚠️ STOP has not reached the board, trying again. Motors this page started stop by themselves after one second');
      }
    }
    
    function setMotor(index, speed) {
      const next = wanted && !held ? wanted.slice() : [0, 0];
      next[index] = parseInt(speed);
      held = false;
      if (next[0] === 0 && next[1] === 0) stop('stop');
      else drive(next);
    }
    
    async function refresh() {
      const before = actions;
      try {
        const d = await ask('/api/status', 900);
        if (stops === null) stops = d.stops;
        if (wanted) pump();
        if (wanted || stopping || before !== actions) return;
        stops = d.stops;
        show([d.speedA, d.speedB]);
        if (el('message').textContent === LOST) say('');
      } catch (e) {
        if (!wanted && !stopping) say(LOST);  // more important than any older message
      }
    }
    
    // Direction buttons drive while they are held. Whatever ends the touch stops the motors
    document.querySelectorAll('button[data-dir]').forEach(button => {
      button.addEventListener('pointerdown', e => {
        e.preventDefault();
        button.setPointerCapture(e.pointerId);
        held = true;
        drive(DIRECTIONS[button.dataset.dir]);
      });
      ['pointerup', 'pointercancel', 'lostpointercapture'].forEach(type =>
        button.addEventListener(type, () => { if (held) stop('stop'); }));
      button.addEventListener('contextmenu', e => e.preventDefault());
    });
    window.addEventListener('blur', () => { if (held) stop('stop'); });
    window.addEventListener('pagehide', () => { if (wanted) stop('stop'); });
    document.addEventListener('visibilitychange', () => { if (document.hidden && wanted) stop('stop'); });
    
    let ticks = 0;
    setInterval(() => {
      ticks++;
      pump();
      if (stopping) sendStop();
      if ((stops === null && wanted) || (!wanted && !stopping && ticks % 4 === 0)) refresh();
    }, 250);
    refresh();
  </script>
</body>
</html>
)rawliteral";

// ============ WEB REQUESTS ============
// The whole text must be a number in the range, "12x" and "" are not
bool parseNumber(const String& text, long min, long max, long& value) {
  const char* p = text.c_str();
  if (*p == '-') p++;
  if (*p == 0 || strlen(p) > 10) return false;
  for (; *p; p++) {
    if (*p < '0' || *p > '9') return false;
  }
  long number = strtol(text.c_str(), nullptr, 10);
  if (number < min || number > max) return false;
  value = number;
  return true;
}

// False when the parameter is wrong. A missing one leaves the value as it is
bool readParam(AsyncWebServerRequest* request, const char* name, long min, long max, long& value) {
  return !request->hasParam(name) || parseNumber(request->getParam(name)->value(), min, max, value);
}

void sendStatus(AsyncWebServerRequest* request, int code, const char* error) {
  JsonDocument doc;
  if (error) doc["error"] = error;
  doc["speedA"] = motors[0].speed.load();
  doc["speedB"] = motors[1].speed.load();
  doc["stops"] = stopNumber();
  
  String response;
  serializeJson(doc, response);
  request->send(code, "application/json", response);
}

// Everything loop() must know, in one number, so it can never read half of a request.
// The count makes two equal requests different, the stop number shows whether a stop came in between
uint32_t packRequest(uint32_t count, uint32_t stops, int speedA, int speedB) {
  return (count & 0x3f) << 26 | (stops & 0xff) << 18 | (uint32_t)(speedA + 255) << 9 | (uint32_t)(speedB + 255);
}

void handleDrive(AsyncWebServerRequest* request) {
  static uint32_t count = 0;
  static long ownerPage = 0, lastNumber = 0;
  const long NONE = -1000;
  long a = NONE, b = NONE, stops = NONE, page = 0, number = 0;
  if (!readParam(request, "a", -255, 255, a) || !readParam(request, "b", -255, 255, b) || a == NONE || b == NONE ||
      !readParam(request, "stops", 0, 2000000000, stops) || stops == NONE || !readParam(request, "page", 0, 2000000000, page) ||
      !readParam(request, "n", 0, 2000000000, number)) {
    sendStatus(request, 400, "Needs a and b from -255 to 255, and stops from /api/status");
  } else if (stops != stopNumber()) {
    sendStatus(request, 409, "The motors were stopped. Start them again");
  } else if (webRunning && page != ownerPage) {
    sendStatus(request, 409, "Another page is driving. Press STOP first");
  } else if (page != 0 && page == ownerPage && number <= lastNumber) {
    sendStatus(request, 409, "An older request");
  } else {
    ownerPage = page;
    lastNumber = number;
    driveRequest = packRequest(++count, stops, a, b);
    sendStatus(request, 200, nullptr);
  }
}

void handleMove(AsyncWebServerRequest* request) {
  String dir = request->hasParam("dir") ? request->getParam("dir")->value() : String();
  if (dir != "stop" && dir != "brake") {
    sendStatus(request, 400, "dir must be stop or brake. To drive, use /api/drive");
    return;
  }
  // An older request from the same page still stops, but it does not release a newer BRAKE
  static long stopPage = 0, lastStop = 0;
  long page = 0, number = 0;
  readParam(request, "page", 0, 2000000000, page);
  readParam(request, "n", 0, 2000000000, number);
  if (page == 0 || page != stopPage || number > lastStop) {
    brakeWanted = dir == "brake";
    stopPage = page;
    lastStop = number;
  }
  webStops = webStops + 1;
  sendStatus(request, 200, nullptr);
}

// ============ SERIAL ============
// A serial command takes over from a web page
void serialDrive(int speedA, int speedB) {
  boardStops = boardStops + 1;
  drive(speedA, speedB, SERIAL_RUN_MS, false);
}

void runLine(String line) {
  line.trim();
  line.toLowerCase();
  if (line.length() == 0) return;
  
  int otherA = webRunning ? 0 : motors[0].speed.load();
  int otherB = webRunning ? 0 : motors[1].speed.load();
  long speed;
  if (line.startsWith("a:") && parseNumber(line.substring(2), -255, 255, speed)) serialDrive(speed, otherB);
  else if (line.startsWith("b:") && parseNumber(line.substring(2), -255, 255, speed)) serialDrive(otherA, speed);
  else if (line == "stop") serialDrive(0, 0);
  else if (line == "forward" || line == "fwd") serialDrive(200, 200);
  else if (line == "reverse" || line == "rev") serialDrive(-200, -200);
  else if (line == "left") serialDrive(-150, 150);
  else if (line == "right") serialDrive(150, -150);
  else if (line == "brake") {
    boardStops = boardStops + 1;
    brakeAll();
  }
  else Serial.println("❓ Not understood, nothing changed. Speeds go from -255 to 255");
}

// Collects a line until Enter, however slowly it is typed
void readSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      runLine(line);
      line = "";
    } else if (line.length() < 80) {
      line += c;
    }
  }
}

// ============ SETUP ============
void setup() {
  // Motors first, so they are off before anything else happens
  initMotor(0, MOTOR_A_EN, MOTOR_A_IN1, MOTOR_A_IN2, PWM_CHANNEL_A);
  initMotor(1, MOTOR_B_EN, MOTOR_B_IN1, MOTOR_B_IN2, PWM_CHANNEL_B);
  
  // A different stop number after each restart. A page that is still open then cannot start the motors again
  boardStops = random(1, 1000000000);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔧 DC Motor Controller");
  Serial.println("======================\n");
  
  // Not waiting for it: serial commands work without Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  server.on("/api/drive", HTTP_GET, handleDrive);
  server.on("/api/move", HTTP_GET, handleMove);
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    sendStatus(request, 200, nullptr);
  });
  server.begin();
  
  Serial.println("📋 Serial Commands:");
  Serial.println("   stop       - Stop both, they turn freely");
  Serial.println("   brake      - Brake both");
  Serial.println("   a:100      - Motor A 100 (fwd)");
  Serial.println("   b:-50      - Motor B -50 (rev)");
  Serial.println("   forward / reverse / left / right");
  Serial.printf("   Motors stop %d seconds after the last command\n\n", SERIAL_RUN_MS / 1000);
}

// ============ LOOP ============
void loop() {
  static bool online = false;
  if (online != (WiFi.status() == WL_CONNECTED)) {
    online = !online;
    if (online) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
    else Serial.println("❌ WiFi lost");
  }
  
  readSerial();
  
  // A new start from the web, unless something stopped the motors after it was accepted
  static uint32_t lastRequest = 0;
  uint32_t request = driveRequest;
  if (request != lastRequest) {
    lastRequest = request;
    if ((request >> 18 & 0xff) == (stopNumber() & 0xff)) {
      drive((int)(request >> 9 & 0x1ff) - 255, (int)(request & 0x1ff) - 255, WEB_RUN_MS, true);
    }
  }
  
  if (running && millis() - lastCommand >= runFor) {
    Serial.println("⏱️ No new command, stopping");
    boardStops = boardStops + 1;
    stopAll();
  }
  
  // Last, so that a web stop always has the final word
  static uint32_t stopsDone = 0;
  uint32_t stopsNow = webStops;
  if (stopsNow != stopsDone) {
    stopsDone = stopsNow;
    if (brakeWanted) brakeAll();
    else stopAll();
  }
}
