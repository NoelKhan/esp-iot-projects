/**
 * PWM Motor Controller
 * DC motor speed control with web dashboard
 * L298N driver, brake, direction control
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <atomic>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// L298N pins
#define ENA 25  // PWM speed control
#define IN1 26  // Direction 1
#define IN2 27  // Direction 2

// The page repeats its command every 250 ms. The motor stops when none has come for this long
#define RUN_MS 1000

// Motor state. Only loop() drives the motor
std::atomic<int> motorSpeed{0};  // -255 to 255
std::atomic<bool> running{false};
unsigned long lastCommand = 0;

// The web handler leaves its wishes here for loop()
std::atomic<uint32_t> driveRequest{0};  // see packRequest()
std::atomic<bool> brakeWanted{false};   // whether the last web stop was a brake

// Every stop raises the stop number. The page sends the number it knows with each start, so a start that was
// on its way when the motor was stopped is refused. Two counters, because each may only have one writer
std::atomic<uint32_t> webStops{0};      // changed by the web handler
std::atomic<uint32_t> boardStops{0};    // changed by loop()

long stopNumber() {
  return webStops + boardStops;
}

AsyncWebServer server(80);

void setMotor(int speed) {
  int before = motorSpeed;
  if ((speed > 0) != (before > 0) || (speed < 0) != (before < 0) || speed == 0) {
    ledcWrite(0, 0);
    digitalWrite(IN1, speed > 0 ? HIGH : LOW);
    digitalWrite(IN2, speed < 0 ? HIGH : LOW);
  }
  ledcWrite(0, abs(speed));
  running = speed != 0;
  lastCommand = millis();
  if (speed == before) return;  // a repeat, nothing to report
  
  motorSpeed = speed;
  Serial.printf("Motor: %d%% %s\n", abs(speed)*100/255, 
    speed > 0 ? "FORWARD" : speed < 0 ? "REVERSE" : "STOP");
}

// Active brake: both inputs HIGH at full duty. Lasts until the next command
void brakeMotor() {
  setMotor(0);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
  ledcWrite(0, 255);
  Serial.println("Motor: BRAKE");
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Motor Control</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
h1{color:#10b981}
.slider{width:80%;max-width:400px;margin:30px auto}
input[type=range]{width:100%;height:20px;background:#333;border-radius:10px;outline:none}
.speed{font-size:48px;color:#10b981;margin:20px}
button{background:#ef4444;color:#fff;border:none;padding:15px 40px;font-size:18px;border-radius:10px;cursor:pointer;margin:20px 10px}
button.brake{background:#6366f1}
.direction{color:#999;font-size:20px}
.message{min-height:1.4em;color:#f1c40f}
</style></head><body>
<h1>🚗 Motor Controller</h1>
<div class="speed" id="speed">0%</div>
<div class="direction" id="dir">STOPPED</div>
<p class="message" id="message"></p>
<div class="slider">
  <input type="range" min="-255" max="255" value="0" id="slider" oninput="updateMotor(this.value)">
</div>
<button onpointerdown="stop()" onclick="stop()">🛑 STOP</button>
<button class="brake" onclick="stop('&brake=1')">BRAKE</button>
<script>
// While the motor should run, this page repeats the speed four times a second. The board stops the motor
// one second after the last one, so it also stops when the page, the phone or the Wi-Fi is gone
const pageId = 1 + Math.floor(Math.random() * 1.9e9);
const LOST = '⚠️ No connection to the board';
const DROPPED = '⚠️ No answer from the board. The motor stops by itself after one second. Move the slider again to start';
let wanted = 0;        // the speed while this page drives, otherwise 0
let stopping = null;   // '' or '&brake=1' until the board has confirmed the stop
let stops = null;      // the stop number of the board, sent with each start
let number = 0;        // rises with each request, so the board can ignore older ones
let driving = null;    // the request on its way. Only one at a time
let confirmed = 0;     // when the start was pressed, or the board last confirmed it
let actions = 0;       // rises with each press, to spot a status answer that is older

const el = id => document.getElementById(id);
function say(text) { el('message').textContent = text; }

function show(speed) {
  el('speed').textContent = Math.round(Math.abs(speed) * 100 / 255) + '%';
  el('dir').textContent = speed > 0 ? 'FORWARD ⬆️' : speed < 0 ? 'REVERSE ⬇️' : 'STOPPED 🛑';
  el('slider').value = speed;
}

async function ask(url, ms, control = new AbortController()) {
  const timer = setTimeout(() => control.abort(), ms);
  try {
    const r = await fetch(url, { signal: control.signal, cache: 'no-store', keepalive: true });
    return { code: r.status, ...await r.json() };
  } finally {
    clearTimeout(timer);
  }
}

function updateMotor(value) {
  const speed = parseInt(value);
  if (speed === 0) return stop();
  if (!wanted) confirmed = Date.now();
  actions++;
  wanted = speed;
  show(speed);
  pump();
}

// A start that the board has not confirmed for a second is dropped. Otherwise the motor could start
// minutes later, when the network returns and nobody expects it. The browser may still deliver a request
// that was given up here, so the board gets a STOP too: that makes the request out of date
function giveUp() {
  wanted = 0;
  if (driving) driving.abort();
  show(0);
  if (stopping !== null) return;  // nothing was sent, and a BRAKE on its way must stay one
  say(DROPPED);
  stopping = '';
  sendStop();
}

async function pump() {
  if (wanted && Date.now() - confirmed > 1000) giveUp();
  if (!wanted || stopping !== null || driving || stops === null) return;
  const sent = wanted, sentAt = Date.now(), control = driving = new AbortController();
  try {
    const d = await ask('/motor?speed=' + sent + '&stops=' + stops + '&page=' + pageId + '&n=' + (++number), 400, control);
    if (wanted && d.code === 200) {
      confirmed = sentAt;
      say('');
    }
    if (wanted && d.code !== 200) {
      wanted = 0;
      stops = d.stops;
      show(d.speed);
      say('⚠️ ' + d.error);
    }
  } catch (e) {
    if (wanted) say('⚠️ No answer from the board, trying again');
  }
  driving = null;
  if (wanted && wanted !== sent) pump();
}

function stop(brake = '') {
  actions++;
  wanted = 0;
  if (driving) driving.abort();
  stopping = brake;
  say('');
  show(0);
  sendStop();
}

async function sendStop() {
  const kind = stopping;
  try {
    const d = await ask('/motor?speed=0' + kind + '&page=' + pageId + '&n=' + (++number), 1000);
    if (stopping !== kind || d.code !== 200) return;
    stopping = null;
    stops = d.stops;
    if (el('message').textContent !== DROPPED) say('');
    pump();
  } catch (e) {
    if (stopping !== null && el('message').textContent !== DROPPED) say('⚠️ STOP has not reached the board, trying again. A motor this page started stops by itself after one second');
  }
}

async function refresh() {
  const before = actions;
  try {
    const d = await ask('/status', 900);
    if (stops === null) stops = d.stops;
    if (wanted) pump();
    if (wanted || stopping !== null || before !== actions) return;
    stops = d.stops;
    show(d.speed);
    if (el('message').textContent === LOST) say('');
  } catch (e) {
    if (!wanted && stopping === null) say(LOST);  // more important than any older message
  }
}

window.addEventListener('pagehide', () => { if (wanted) stop(); });
document.addEventListener('visibilitychange', () => { if (document.hidden && wanted) stop(); });

let ticks = 0;
setInterval(() => {
  ticks++;
  pump();
  if (stopping !== null) sendStop();
  if ((stops === null && wanted) || (!wanted && stopping === null && ticks % 4 === 0)) refresh();
}, 250);
refresh();
</script></body></html>
)rawliteral";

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
  char json[200];
  snprintf(json, sizeof(json), "{\"speed\":%d,\"stops\":%ld,\"error\":\"%s\"}", motorSpeed.load(), stopNumber(), error);
  request->send(code, "application/json", json);
}

// Everything loop() must know, in one number, so it can never read half of a request.
// The count makes two equal requests different, the stop number shows whether a stop came in between
uint32_t packRequest(uint32_t count, uint32_t stops, int speed) {
  return (count & 0xff) << 17 | (stops & 0xff) << 9 | (uint32_t)(speed + 255);
}

// speed=0 always stops, with brake=1 it brakes. Any other speed runs the motor for RUN_MS
void handleMotor(AsyncWebServerRequest* request) {
  static uint32_t count = 0;
  static long ownerPage = 0, lastNumber = 0, stopPage = 0, lastStop = 0;
  const long NONE = -1000;
  long speed = NONE, brake = 0, stops = NONE, page = 0, number = 0;
  if (!readParam(request, "speed", -255, 255, speed) || speed == NONE || !readParam(request, "brake", 0, 1, brake) ||
      (brake && speed != 0) || !readParam(request, "stops", 0, 2000000000, stops) ||
      (stops == NONE && speed != 0) ||
      !readParam(request, "page", 0, 2000000000, page) || !readParam(request, "n", 0, 2000000000, number)) {
    sendStatus(request, 400, "Needs speed from -255 to 255, and stops from /status to start. brake=1 only with speed=0");
  } else if (speed == 0) {
    // An older request from the same page still stops, but it does not release a newer BRAKE
    if (page == 0 || page != stopPage || number > lastStop) {
      brakeWanted = brake == 1;
      stopPage = page;
      lastStop = number;
    }
    webStops = webStops + 1;
    sendStatus(request, 200, "");
  } else if (stops != stopNumber()) {
    sendStatus(request, 409, "The motor was stopped. Start it again");
  } else if (running && page != ownerPage) {
    sendStatus(request, 409, "Another page is driving. Press STOP first");
  } else if (page != 0 && page == ownerPage && number <= lastNumber) {
    sendStatus(request, 409, "An older request");
  } else {
    ownerPage = page;
    lastNumber = number;
    driveRequest = packRequest(++count, stops, speed);
    sendStatus(request, 200, "");
  }
}

void setup() {
  // Motor first, so it is off before anything else happens. Set the level before the pin becomes an output
  for (int pin : {ENA, IN1, IN2}) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  ledcSetup(0, 5000, 8);  // Channel 0, 5kHz, 8-bit resolution
  ledcAttachPin(ENA, 0);
  setMotor(0);
  
  // A different stop number after each restart. A page that is still open then cannot start the motor again
  boardStops = random(1, 1000000000);
  
  Serial.begin(115200);
  Serial.println("\n🚗 PWM Motor Control\n");
  
  // Not waiting for it, loop() reports the address
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  server.on("/motor", HTTP_GET, handleMotor);
  server.on("/status", HTTP_GET, [](AsyncWebServerRequest *r){
    sendStatus(r, 200, "");
  });
  server.begin();
}

void loop() {
  static bool online = false;
  if (online != (WiFi.status() == WL_CONNECTED)) {
    online = !online;
    if (online) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
    else Serial.println("❌ WiFi lost");
  }
  
  // A new start, unless something stopped the motor after it was accepted
  static uint32_t lastRequest = 0;
  uint32_t request = driveRequest;
  if (request != lastRequest) {
    lastRequest = request;
    if ((request >> 9 & 0xff) == (stopNumber() & 0xff)) setMotor((int)(request & 0x1ff) - 255);
  }
  
  if (running && millis() - lastCommand >= RUN_MS) {
    Serial.println("⏱️ No new command, stopping");
    boardStops = boardStops + 1;
    setMotor(0);
  }
  
  // Last, so that a web stop always has the final word
  static uint32_t stopsDone = 0;
  uint32_t stopsNow = webStops;
  if (stopsNow != stopsDone) {
    stopsDone = stopsNow;
    if (brakeWanted) brakeMotor();
    else setMotor(0);
  }
  
  delay(10);
}

/*
 * WIRING (L298N):
 * ENA → ESP32 GPIO25 (PWM)
 * IN1 → ESP32 GPIO26
 * IN2 → ESP32 GPIO27
 * Motor → OUT1, OUT2
 * Power → 12V battery
 * GND → Common ground
 * 
 * MOTOR DRIVER:
 * - L298N: 2 motors, 2A each, 5-35V
 * - L293D: 2 motors, 600mA, 4.5-36V
 * - TB6612: 2 motors, 1.2A, 2.5-13.5V
 * - DRV8833: 2 motors, 1.5A, 2.7-10.8V
 * 
 * PWM FREQUENCY:
 * - 5kHz: Most DC motors
 * - 20kHz: Silent (ultrasonic)
 * - Higher = smoother, less torque
 * 
 * APPLICATIONS:
 * - Robot car
 * - Conveyor belt
 * - Fan speed control
 * - Linear actuators
 * - CNC machines
 */
