/**
 * Multi-Servo Controller
 * Control up to 16 servos with web interface
 * Smooth movement, preset positions, sequences
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>
#include <atomic>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Login for the web page. The page refuses everything until you set your own password (8 characters or more)
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";

#define NUM_SERVOS 4
Servo servos[NUM_SERVOS];
int servoPins[NUM_SERVOS] = {12, 13, 14, 15};
int servoPos[NUM_SERVOS] = {90, 90, 90, 90};                // Where they are
std::atomic<int> servoTarget[NUM_SERVOS] = {{90}, {90}, {90}, {90}};  // Where the web page wants them

AsyncWebServer server(80);

// ============ LOGIN ============
// Returns 0 if the request may go on, otherwise the HTTP code to refuse it with.
// A request that changes something also needs the X-Web-UI header. Another website cannot add it, so it cannot use a
// login that the browser remembers.
int whyRefused(AsyncWebServerRequest *request) {
  if (strcmp(WEB_PASSWORD, "changeme") == 0 || strlen(WEB_PASSWORD) < 8) return 403;
  if (!request->authenticate(WEB_USER, WEB_PASSWORD)) return 401;
  if (request->method() != HTTP_GET && !request->hasHeader("X-Web-UI")) return 403;
  return 0;
}

// Runs before every page.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}

// Whole numbers from 0 to max only. Anything else is refused, so a typing mistake cannot move a servo
bool parseNumber(const String& text, int max, int& number) {
  if (text.length() < 1 || text.length() > 3) return false;
  for (unsigned int i = 0; i < text.length(); i++) {
    if (text.charAt(i) < '0' || text.charAt(i) > '9') return false;
  }
  number = text.toInt();
  return number <= max;
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Servo Controller</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px}
.servo{background:#1a1a1a;padding:20px;margin:15px 0;border-radius:10px}
.servo h3{color:#10b981;margin:0 0 15px 0}
input[type=range]{width:100%;height:15px;background:#333;border-radius:10px}
.angle{color:#10b981;font-size:24px;font-weight:bold}
button{background:#10b981;color:#000;border:none;padding:10px 20px;margin:5px;cursor:pointer;border-radius:5px}
</style></head><body>
<h1>🎮 Servo Controller</h1>
<div id="servos"></div>
<script>
const CHANGE={method:'POST',headers:{'X-Web-UI':'1'}};  // For requests that change something
const numServos=4;
const servos=document.getElementById('servos');
for(let i=0;i<numServos;i++){
  servos.innerHTML+=`
    <div class="servo">
      <h3>Servo ${i+1} <span class="angle" id="angle${i}">90°</span></h3>
      <input type="range" min="0" max="180" value="90" id="servo${i}" 
        oninput="move(${i},this.value)">
      <button onclick="preset(${i},0)">0°</button>
      <button onclick="preset(${i},90)">90°</button>
      <button onclick="preset(${i},180)">180°</button>
    </div>`;
}
function move(i,angle){
  fetch('/servo?id='+i+'&angle='+angle,CHANGE);
  document.getElementById('angle'+i).textContent=angle+'°';
}
function preset(i,angle){
  document.getElementById('servo'+i).value=angle;
  move(i,angle);
}
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🎮 Servo Controller\n");
  
  // Attach servos
  for (int i = 0; i < NUM_SERVOS; i++) {
    servos[i].attach(servoPins[i]);
    servos[i].write(90);
    Serial.printf("✅ Servo %d on pin %d\n", i + 1, servoPins[i]);
  }
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/servo", HTTP_POST, [](AsyncWebServerRequest *r){
    int id, angle;
    if (!r->hasParam("id") || !parseNumber(r->getParam("id")->value(), NUM_SERVOS - 1, id) ||
        !r->hasParam("angle") || !parseNumber(r->getParam("angle")->value(), 180, angle)) {
      r->send(400, "text/plain", "id must be 0 to 3 and angle 0 to 180");
      return;
    }
    servoTarget[id] = angle;  // loop() moves it there
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
}

void loop() {
  // Smooth movement: one degree at a time
  for (int i = 0; i < NUM_SERVOS; i++) {
    int target = servoTarget[i];
    if (servoPos[i] == target) continue;
    servoPos[i] += servoPos[i] < target ? 1 : -1;
    servos[i].write(servoPos[i]);
    if (servoPos[i] == target) Serial.printf("Servo %d → %d°\n", i + 1, target);
  }
  delay(5);
}

/*
 * SERVO TYPES:
 * - SG90: Micro servo, 180°, 4.8-6V
 * - MG90S: Metal gear, stronger
 * - MG996R: Large servo, high torque
 * - DS3218: Digital, 20kg·cm torque
 * 
 * WIRING:
 * Orange/Yellow → Signal (GPIO)
 * Red → 5-6V (external power!)
 * Brown/Black → GND (common)
 * 
 * POWER:
 * - DO NOT power from ESP32 3.3V!
 * - Use external 5V supply
 * - Common ground essential
 * - Capacitor (100-470µF) helps
 * 
 * ESP32 SERVO LIBRARY:
 * - Uses hardware timers
 * - More precise than Arduino
 * - Up to 16 servos
 * 
 * APPLICATIONS:
 * - Robot arms
 * - Pan/tilt camera
 * - Animatronics
 * - RC vehicles
 * - Solar trackers
 */
