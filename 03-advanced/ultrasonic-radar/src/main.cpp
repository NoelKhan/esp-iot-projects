/**
 * Ultrasonic Radar Display
 * HC-SR04 on servo, real-time visualization
 * Object detection mapping
 */

#include <Arduino.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Ultrasonic sensor
#define TRIG_PIN 5
#define ECHO_PIN 18

// Servo
#define SERVO_PIN 12

Servo servo;
AsyncWebServer server(80);

int distances[181];  // Distance at each angle from 0 to 180. 0: no echo
int currentAngle = 0;
bool sweepDirection = true;  // true = 0->180, false = 180->0

long readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);  // 30ms timeout
  return duration * 0.034 / 2;  // Convert to cm
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ultrasonic Radar</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#0f0;padding:20px;text-align:center}
canvas{border:2px solid #0f0;border-radius:10px;background:#000}
.info{margin:20px;font-size:18px;color:#0f0}
</style></head><body>
<h1>📡 Ultrasonic Radar</h1>
<canvas id="radar" width="600" height="400"></canvas>
<div class="info">Angle: <span id="angle">0</span>° | Distance: <span id="dist">0</span> cm</div>
<script>
const canvas=document.getElementById('radar');
const ctx=canvas.getContext('2d');
const centerX=300,centerY=350,radius=300;
function drawRadar(angle,dist){
  ctx.fillStyle='rgba(0,0,0,0.1)';
  ctx.fillRect(0,0,600,400);
  ctx.strokeStyle='#0f0';
  ctx.lineWidth=1;
  for(let r=50;r<=radius;r+=50){
    ctx.beginPath();
    ctx.arc(centerX,centerY,r,Math.PI,0);
    ctx.stroke();
  }
  for(let a=0;a<=180;a+=30){
    let rad=a*Math.PI/180;
    ctx.beginPath();
    ctx.moveTo(centerX,centerY);
    ctx.lineTo(centerX+Math.cos(rad)*radius,centerY-Math.sin(rad)*radius);
    ctx.stroke();
  }
  let scanRad=angle*Math.PI/180;
  ctx.strokeStyle='#0ff';
  ctx.lineWidth=2;
  ctx.beginPath();
  ctx.moveTo(centerX,centerY);
  ctx.lineTo(centerX+Math.cos(scanRad)*radius,centerY-Math.sin(scanRad)*radius);
  ctx.stroke();
  if(dist>0&&dist<100){
    let objDist=dist*3;
    ctx.fillStyle='#f00';
    ctx.beginPath();
    ctx.arc(centerX+Math.cos(scanRad)*objDist,centerY-Math.sin(scanRad)*objDist,5,0,Math.PI*2);
    ctx.fill();
  }
}
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('angle').textContent=d.angle;
    document.getElementById('dist').textContent=d.distance;
    drawRadar(d.angle,d.distance);
  });
}
setInterval(update,50);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n📡 Ultrasonic Radar\n");
  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  servo.attach(SERVO_PIN);
  servo.write(0);
  delay(1000);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    String json = "{\"angle\":" + String(currentAngle) + 
                  ",\"distance\":" + String(distances[currentAngle]) + "}";
    r->send(200, "application/json", json);
  });
  
  server.begin();
  Serial.println("📱 Radar: http://" + WiFi.localIP().toString());
  Serial.println("✅ Scanning...\n");
}

void loop() {
  // Move servo
  servo.write(currentAngle);
  delay(30);  // Let servo reach position
  
  // Measure distance
  distances[currentAngle] = readDistance();
  
  // Print if object detected
  if (distances[currentAngle] > 0 && distances[currentAngle] < 100) {
    Serial.printf("🎯 Object at %d° - %d cm\n", currentAngle, distances[currentAngle]);
  }
  
  // Sweep pattern
  if (sweepDirection) {
    currentAngle += 2;
    if (currentAngle >= 180) {
      currentAngle = 180;
      sweepDirection = false;
    }
  } else {
    currentAngle -= 2;
    if (currentAngle <= 0) {
      currentAngle = 0;
      sweepDirection = true;
    }
  }
  
  delay(15);
}

/*
 * HARDWARE:
 * - HC-SR04 ultrasonic sensor
 * - SG90 servo motor
 * - Mounting bracket
 * 
 * WIRING:
 * Ultrasonic:
 * VCC → 5V
 * GND → GND
 * TRIG → GPIO5
 * ECHO → GPIO18
 * 
 * Servo:
 * VCC → 5V (external power!)
 * GND → GND
 * Signal → GPIO12
 * 
 * RANGE:
 * - 2cm to 400cm
 * - ±3mm accuracy
 * - 15° beam angle
 * 
 * SCAN PATTERNS:
 * - 180° sweep (implemented)
 * - 360° continuous
 * - Sector scan
 * - Multi-point tracking
 * 
 * IMPROVEMENTS:
 * - Multiple sensors
 * - Object tracking
 * - Collision avoidance
 * - 3D mapping
 * - Data logging
 * - Alert zones
 * 
 * APPLICATIONS:
 * - Robot navigation
 * - Security perimeter
 * - Parking sensors
 * - Room mapping
 * - Obstacle detection
 * - Water level monitoring
 * - Distance measurement
 */
