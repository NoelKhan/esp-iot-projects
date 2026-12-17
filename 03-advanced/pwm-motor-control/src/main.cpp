/**
 * PWM Motor Controller
 * DC motor speed control with web dashboard
 * L298N driver, brake, direction control
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// L298N pins
#define ENA 25  // PWM speed control
#define IN1 26  // Direction 1
#define IN2 27  // Direction 2

// Motor state
int motorSpeed = 0;  // -255 to 255
bool isBraking = false;

AsyncWebServer server(80);

void setMotor(int speed) {
  motorSpeed = constrain(speed, -255, 255);
  
  if (motorSpeed == 0) {
    // Brake
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    ledcWrite(0, 0);
    isBraking = true;
  } else if (motorSpeed > 0) {
    // Forward
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    ledcWrite(0, motorSpeed);
    isBraking = false;
  } else {
    // Reverse
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    ledcWrite(0, -motorSpeed);
    isBraking = false;
  }
  
  Serial.printf("Motor: %d%% %s\n", abs(motorSpeed)*100/255, 
    motorSpeed > 0 ? "FORWARD" : motorSpeed < 0 ? "REVERSE" : "BRAKE");
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Motor Control</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
h1{color:#10b981}
.slider{width:80%;max-width:400px;margin:30px auto}
input[type=range]{width:100%;height:20px;background:#333;border-radius:10px;outline:none}
.speed{font-size:48px;color:#10b981;margin:20px}
button{background:#ef4444;color:#fff;border:none;padding:15px 40px;font-size:18px;border-radius:10px;cursor:pointer;margin:20px}
.direction{color:#999;font-size:20px}
</style></head><body>
<h1>🚗 Motor Controller</h1>
<div class="speed" id="speed">0%</div>
<div class="direction" id="dir">STOPPED</div>
<div class="slider">
  <input type="range" min="-255" max="255" value="0" id="slider" oninput="updateMotor(this.value)">
</div>
<button onclick="updateMotor(0)">🛑 BRAKE</button>
<script>
function updateMotor(speed){
  fetch('/motor?speed='+speed);
  let pct=Math.abs(speed)*100/255;
  document.getElementById('speed').textContent=Math.round(pct)+'%';
  document.getElementById('dir').textContent=speed>0?'FORWARD ⬆️':speed<0?'REVERSE ⬇️':'STOPPED 🛑';
  document.getElementById('slider').value=speed;
}
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🚗 PWM Motor Control\n");
  
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  
  // Setup PWM on ENA pin
  ledcSetup(0, 5000, 8);  // Channel 0, 5kHz, 8-bit resolution
  ledcAttachPin(ENA, 0);
  
  setMotor(0);  // Start stopped
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/motor", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("speed")) {
      int speed = r->getParam("speed")->value().toInt();
      setMotor(speed);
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
