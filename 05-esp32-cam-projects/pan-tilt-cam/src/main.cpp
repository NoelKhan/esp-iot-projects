/**
 * ESP32-CAM Pan-Tilt Controller
 * Control camera orientation with dual servo mount
 * Features: Presets, auto-patrol, keyboard control
 */

#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "ESPAsyncWebServer.h"
#include <ESP32Servo.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Login for the web page
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";  // At least 8 characters. The web page stays off until you change this

// AI-Thinker ESP32-CAM pins
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define LED_GPIO_NUM       4

// Servo pins (use available GPIOs)
#define PAN_SERVO_PIN     12  // Horizontal servo
#define TILT_SERVO_PIN    13  // Vertical servo

// Servo limits
#define PAN_MIN 0
#define PAN_MAX 180
#define TILT_MIN 30    // Prevent looking too far down
#define TILT_MAX 150   // Prevent looking too far up

// ============ GLOBALS ============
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
Servo panServo;
Servo tiltServo;

int panAngle = 90;      // Current pan position
int tiltAngle = 90;     // Current tilt position
int moveSpeed = 5;      // Degrees per step
bool patrolActive = false;
int patrolDirection = 1;
unsigned long lastPatrolMove = 0;
int patrolDelay = 50;   // ms between patrol moves

// Preset positions
struct Preset {
  const char* name;
  int pan;
  int tilt;
};

Preset presets[] = {
  {"Center", 90, 90},
  {"Left", 30, 90},
  {"Right", 150, 90},
  {"Up", 90, 130},
  {"Down", 90, 50},
  {"Top-Left", 30, 130},
  {"Top-Right", 150, 130},
  {"Bot-Left", 30, 50},
  {"Bot-Right", 150, 50}
};
int presetCount = 9;

// ============ WEB UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Pan-Tilt Camera</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:Arial,sans-serif;background:#1a1a2e;color:white;min-height:100vh}
    .container{max-width:1000px;margin:0 auto;padding:20px}
    h1{text-align:center;margin-bottom:20px;color:#e94560}
    .main-grid{display:grid;grid-template-columns:1fr 300px;gap:20px}
    @media(max-width:800px){.main-grid{grid-template-columns:1fr}}
    .video-container{background:#16213e;border-radius:12px;overflow:hidden;position:relative}
    #stream{width:100%;display:block}
    .position-indicator{position:absolute;top:10px;right:10px;background:rgba(0,0,0,0.7);padding:8px 12px;border-radius:6px;font-family:monospace}
    .sidebar{display:flex;flex-direction:column;gap:15px}
    .card{background:#16213e;border-radius:12px;padding:20px}
    .card h3{margin-bottom:15px;color:#0f3460;font-size:14px;text-transform:uppercase;letter-spacing:1px}
    
    /* D-pad Control */
    .dpad{display:grid;grid-template-columns:repeat(3,60px);grid-template-rows:repeat(3,60px);gap:5px;justify-content:center}
    .dpad-btn{background:#0f3460;border:none;border-radius:8px;color:white;font-size:24px;cursor:pointer;display:flex;align-items:center;justify-content:center}
    .dpad-btn:hover{background:#e94560}
    .dpad-btn:active{transform:scale(0.95)}
    .dpad-btn.center{background:#e94560}
    
    /* Sliders */
    .slider-group{margin:15px 0}
    .slider-label{display:flex;justify-content:space-between;margin-bottom:8px;font-size:13px}
    input[type="range"]{width:100%;height:8px;border-radius:4px;-webkit-appearance:none;background:#0f3460}
    input[type="range"]::-webkit-slider-thumb{-webkit-appearance:none;width:20px;height:20px;border-radius:50%;background:#e94560;cursor:pointer}
    
    /* Presets */
    .preset-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
    .preset-btn{padding:12px 8px;border:none;border-radius:6px;background:#0f3460;color:white;font-size:11px;cursor:pointer}
    .preset-btn:hover{background:#e94560}
    
    /* Patrol */
    .patrol-controls{display:flex;gap:10px;flex-wrap:wrap}
    .btn{padding:12px 20px;border:none;border-radius:8px;cursor:pointer;font-weight:bold}
    .btn-primary{background:#e94560;color:white}
    .btn-secondary{background:#0f3460;color:white}
    .btn.active{background:#3fc1c9}
    
    /* Stats */
    .stats{display:grid;grid-template-columns:repeat(2,1fr);gap:10px;margin-top:15px}
    .stat{text-align:center;padding:10px;background:#0f3460;border-radius:8px}
    .stat-value{font-size:20px;font-weight:bold;color:#e94560}
    .stat-label{font-size:10px;color:#888;margin-top:3px}
    
    /* Keyboard hints */
    .keyboard-hints{font-size:11px;color:#666;text-align:center;margin-top:10px}
    kbd{background:#0f3460;padding:3px 8px;border-radius:4px;margin:0 2px}
  </style>
</head>
<body>
  <div class="container">
    <h1>🎥 Pan-Tilt Camera</h1>
    
    <div class="main-grid">
      <div>
        <div class="video-container">
          <img id="stream" src="/stream.mjpg">
          <div class="position-indicator">
            Pan: <span id="pan-val">90</span>° | Tilt: <span id="tilt-val">90</span>°
          </div>
        </div>
        
        <div class="keyboard-hints">
          Keyboard: <kbd>←</kbd><kbd>→</kbd><kbd>↑</kbd><kbd>↓</kbd> to move, <kbd>Space</kbd> to center, <kbd>P</kbd> to patrol
        </div>
      </div>
      
      <div class="sidebar">
        <div class="card">
          <h3>Direction Control</h3>
          <div class="dpad">
            <div></div>
            <button class="dpad-btn" onclick="move('up')">↑</button>
            <div></div>
            <button class="dpad-btn" onclick="move('left')">←</button>
            <button class="dpad-btn center" onclick="center()">⊙</button>
            <button class="dpad-btn" onclick="move('right')">→</button>
            <div></div>
            <button class="dpad-btn" onclick="move('down')">↓</button>
            <div></div>
          </div>
        </div>
        
        <div class="card">
          <h3>Position</h3>
          <div class="slider-group">
            <div class="slider-label">
              <span>Pan (Horizontal)</span>
              <span id="pan-display">90°</span>
            </div>
            <input type="range" id="pan-slider" min="0" max="180" value="90" oninput="setPan(this.value)">
          </div>
          <div class="slider-group">
            <div class="slider-label">
              <span>Tilt (Vertical)</span>
              <span id="tilt-display">90°</span>
            </div>
            <input type="range" id="tilt-slider" min="30" max="150" value="90" oninput="setTilt(this.value)">
          </div>
        </div>
        
        <div class="card">
          <h3>Presets</h3>
          <div class="preset-grid">
            <button class="preset-btn" onclick="preset(30,130)">↖ TL</button>
            <button class="preset-btn" onclick="preset(90,130)">↑ Up</button>
            <button class="preset-btn" onclick="preset(150,130)">↗ TR</button>
            <button class="preset-btn" onclick="preset(30,90)">← Left</button>
            <button class="preset-btn" onclick="preset(90,90)">⊙ Center</button>
            <button class="preset-btn" onclick="preset(150,90)">→ Right</button>
            <button class="preset-btn" onclick="preset(30,50)">↙ BL</button>
            <button class="preset-btn" onclick="preset(90,50)">↓ Down</button>
            <button class="preset-btn" onclick="preset(150,50)">↘ BR</button>
          </div>
        </div>
        
        <div class="card">
          <h3>Auto Patrol</h3>
          <div class="patrol-controls">
            <button class="btn btn-primary" id="patrol-btn" onclick="togglePatrol()">▶️ Start Patrol</button>
            <button class="btn btn-secondary" onclick="toggleFlash()">💡 Flash</button>
          </div>
          <div class="slider-group" style="margin-top:15px">
            <div class="slider-label">
              <span>Patrol Speed</span>
              <span id="speed-display">Medium</span>
            </div>
            <input type="range" id="speed-slider" min="20" max="200" value="50" oninput="setSpeed(this.value)">
          </div>
        </div>
        
        <div class="card">
          <h3>Status</h3>
          <div class="stats">
            <div class="stat">
              <div class="stat-value" id="wifi-strength">--</div>
              <div class="stat-label">WiFi dBm</div>
            </div>
            <div class="stat">
              <div class="stat-value" id="uptime">--</div>
              <div class="stat-label">Uptime</div>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
  
  <script>
    let currentPan = 90, currentTilt = 90;
    let patrolling = false;
    
    function move(dir) {
      fetch('/move?dir=' + dir);
    }
    
    function setPan(val) {
      document.getElementById('pan-display').textContent = val + '°';
      fetch('/position?pan=' + val);
    }
    
    function setTilt(val) {
      document.getElementById('tilt-display').textContent = val + '°';
      fetch('/position?tilt=' + val);
    }
    
    function center() {
      fetch('/position?pan=90&tilt=90');
      document.getElementById('pan-slider').value = 90;
      document.getElementById('tilt-slider').value = 90;
      document.getElementById('pan-display').textContent = '90°';
      document.getElementById('tilt-display').textContent = '90°';
    }
    
    function preset(pan, tilt) {
      fetch('/position?pan=' + pan + '&tilt=' + tilt);
      document.getElementById('pan-slider').value = pan;
      document.getElementById('tilt-slider').value = tilt;
      document.getElementById('pan-display').textContent = pan + '°';
      document.getElementById('tilt-display').textContent = tilt + '°';
    }
    
    function togglePatrol() {
      patrolling = !patrolling;
      fetch('/patrol?active=' + (patrolling ? '1' : '0'));
      document.getElementById('patrol-btn').textContent = patrolling ? '⏹️ Stop Patrol' : '▶️ Start Patrol';
      document.getElementById('patrol-btn').classList.toggle('active', patrolling);
    }
    
    function setSpeed(val) {
      let label = val < 50 ? 'Fast' : val < 100 ? 'Medium' : 'Slow';
      document.getElementById('speed-display').textContent = label;
      fetch('/patrol?speed=' + val);
    }
    
    function toggleFlash() {
      fetch('/flash');
    }
    
    // Poll status
    setInterval(async () => {
      try {
        const res = await fetch('/status');
        const data = await res.json();
        document.getElementById('pan-val').textContent = data.pan;
        document.getElementById('tilt-val').textContent = data.tilt;
        document.getElementById('wifi-strength').textContent = data.rssi;
        document.getElementById('uptime').textContent = Math.floor(data.uptime / 60) + 'm';
        
        if (!document.activeElement.matches('input[type="range"]')) {
          document.getElementById('pan-slider').value = data.pan;
          document.getElementById('tilt-slider').value = data.tilt;
          document.getElementById('pan-display').textContent = data.pan + '°';
          document.getElementById('tilt-display').textContent = data.tilt + '°';
        }
      } catch(e) {}
    }, 500);
    
    // Keyboard controls
    document.addEventListener('keydown', (e) => {
      switch(e.key) {
        case 'ArrowLeft': move('left'); break;
        case 'ArrowRight': move('right'); break;
        case 'ArrowUp': move('up'); break;
        case 'ArrowDown': move('down'); break;
        case ' ': e.preventDefault(); center(); break;
        case 'p': case 'P': togglePatrol(); break;
      }
    });
  </script>
</body>
</html>
)rawliteral";

// ============ CAMERA INIT ============
bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST;
  
  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
  }
  
  return esp_camera_init(&config) == ESP_OK;
}

// ============ SERVO FUNCTIONS ============
void moveServo(int &current, int target, int minVal, int maxVal, Servo &servo) {
  current = constrain(target, minVal, maxVal);
  servo.write(current);
}

void smoothMove(int &current, int target, int minVal, int maxVal, Servo &servo) {
  // Smooth movement to target
  while (current != target) {
    if (current < target) current++;
    else current--;
    current = constrain(current, minVal, maxVal);
    servo.write(current);
    delay(10);
  }
}

// ============ STREAM HANDLER ============
#define PART_BOUNDARY "123456789000000000000987654321"
static const char* STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

void handleStream(AsyncWebServerRequest *request) {
  AsyncWebServerResponse *response = request->beginChunkedResponse(STREAM_CONTENT_TYPE,
    [](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
      camera_fb_t *fb = esp_camera_fb_get();
      if (!fb) return 0;
      
      char header[64];
      size_t headerLen = snprintf(header, sizeof(header), STREAM_PART, fb->len);
      size_t boundaryLen = strlen(STREAM_BOUNDARY);
      size_t totalLen = boundaryLen + headerLen + fb->len;
      
      if (totalLen > maxLen) {
        esp_camera_fb_return(fb);
        return 0;
      }
      
      memcpy(buffer, STREAM_BOUNDARY, boundaryLen);
      memcpy(buffer + boundaryLen, header, headerLen);
      memcpy(buffer + boundaryLen + headerLen, fb->buf, fb->len);
      
      esp_camera_fb_return(fb);
      return totalLen;
    }
  );
  
  response->addHeader("Access-Control-Allow-Origin", "*");
  request->send(response);
}

// ============ API HANDLERS ============
void handleMove(AsyncWebServerRequest *request) {
  if (request->hasParam("dir")) {
    String dir = request->getParam("dir")->value();
    
    if (dir == "left") moveServo(panAngle, panAngle - moveSpeed, PAN_MIN, PAN_MAX, panServo);
    else if (dir == "right") moveServo(panAngle, panAngle + moveSpeed, PAN_MIN, PAN_MAX, panServo);
    else if (dir == "up") moveServo(tiltAngle, tiltAngle + moveSpeed, TILT_MIN, TILT_MAX, tiltServo);
    else if (dir == "down") moveServo(tiltAngle, tiltAngle - moveSpeed, TILT_MIN, TILT_MAX, tiltServo);
    
    Serial.printf("🎯 Position: Pan=%d° Tilt=%d°\n", panAngle, tiltAngle);
  }
  
  request->send(200, "text/plain", "OK");
}

void handlePosition(AsyncWebServerRequest *request) {
  if (request->hasParam("pan")) {
    int p = request->getParam("pan")->value().toInt();
    moveServo(panAngle, p, PAN_MIN, PAN_MAX, panServo);
  }
  
  if (request->hasParam("tilt")) {
    int t = request->getParam("tilt")->value().toInt();
    moveServo(tiltAngle, t, TILT_MIN, TILT_MAX, tiltServo);
  }
  
  request->send(200, "text/plain", "OK");
}

void handlePatrol(AsyncWebServerRequest *request) {
  if (request->hasParam("active")) {
    patrolActive = request->getParam("active")->value() == "1";
    Serial.printf("🔄 Patrol: %s\n", patrolActive ? "Active" : "Stopped");
  }
  
  if (request->hasParam("speed")) {
    patrolDelay = request->getParam("speed")->value().toInt();
  }
  
  request->send(200, "text/plain", "OK");
}

void handleStatus(AsyncWebServerRequest *request) {
  String json = "{";
  json += "\"pan\":" + String(panAngle) + ",";
  json += "\"tilt\":" + String(tiltAngle) + ",";
  json += "\"patrol\":" + String(patrolActive ? "true" : "false") + ",";
  json += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"uptime\":" + String(millis() / 1000);
  json += "}";
  
  request->send(200, "application/json", json);
}

void handleFlash(AsyncWebServerRequest *request) {
  static bool flashOn = false;
  flashOn = !flashOn;
  digitalWrite(LED_GPIO_NUM, flashOn ? HIGH : LOW);
  request->send(200, "text/plain", flashOn ? "on" : "off");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🎥 ESP32-CAM Pan-Tilt Controller");
  Serial.println("==================================");
  
  // Initialize LED
  pinMode(LED_GPIO_NUM, OUTPUT);
  digitalWrite(LED_GPIO_NUM, LOW);
  
  // Initialize servos
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  
  panServo.setPeriodHertz(50);
  tiltServo.setPeriodHertz(50);
  
  panServo.attach(PAN_SERVO_PIN, 500, 2400);
  tiltServo.attach(TILT_SERVO_PIN, 500, 2400);
  
  // Move to center
  panServo.write(panAngle);
  tiltServo.write(tiltAngle);
  Serial.printf("🔧 Servos initialized: Pan=%d° Tilt=%d°\n", panAngle, tiltAngle);
  
  // Initialize camera
  if (!initCamera()) {
    Serial.println("❌ Camera init failed!");
    return;
  }
  Serial.println("✅ Camera ready");
  
  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📶 Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ IP: %s\n", WiFi.localIP().toString().c_str());
  
  // Setup routes
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  server.on("/stream.mjpg", HTTP_GET, handleStream);
  server.on("/move", HTTP_GET, handleMove);
  server.on("/position", HTTP_GET, handlePosition);
  server.on("/patrol", HTTP_GET, handlePatrol);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/flash", HTTP_GET, handleFlash);
  
  server.begin();
  
  Serial.println("\n🌐 Web UI: http://" + WiFi.localIP().toString());
  Serial.println("🎮 Use arrow keys or touch controls to move camera");
}

// ============ MAIN LOOP ============
void loop() {
  // Handle auto patrol
  if (patrolActive) {
    unsigned long now = millis();
    if (now - lastPatrolMove >= patrolDelay) {
      panAngle += patrolDirection * 2;
      
      // Reverse at limits
      if (panAngle >= PAN_MAX || panAngle <= PAN_MIN) {
        patrolDirection *= -1;
      }
      
      panAngle = constrain(panAngle, PAN_MIN, PAN_MAX);
      panServo.write(panAngle);
      lastPatrolMove = now;
    }
  }
  
  delay(1);
}
