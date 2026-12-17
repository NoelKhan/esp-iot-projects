/**
 * Multi-Servo Controller
 * Control up to 16 servos with web interface
 * Smooth movement, preset positions, sequences
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

#define NUM_SERVOS 4
Servo servos[NUM_SERVOS];
int servoPins[NUM_SERVOS] = {12, 13, 14, 15};
int servoPos[NUM_SERVOS] = {90, 90, 90, 90};

AsyncWebServer server(80);

void setServo(int index, int angle, int speed = 10) {
  if (index >= NUM_SERVOS) return;
  
  angle = constrain(angle, 0, 180);
  int current = servoPos[index];
  
  // Smooth movement
  if (current < angle) {
    for (int pos = current; pos <= angle; pos++) {
      servos[index].write(pos);
      delay(speed);
    }
  } else {
    for (int pos = current; pos >= angle; pos--) {
      servos[index].write(pos);
      delay(speed);
    }
  }
  
  servoPos[index] = angle;
  Serial.printf("Servo %d → %d°\n", index + 1, angle);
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
  fetch('/servo?id='+i+'&angle='+angle);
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
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/servo", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("id") && r->hasParam("angle")) {
      int id = r->getParam("id")->value().toInt();
      int angle = r->getParam("angle")->value().toInt();
      setServo(id, angle, 5);
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
}

void loop() {
  delay(10);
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
 * - Door locks
 * - Solar trackers
 */
