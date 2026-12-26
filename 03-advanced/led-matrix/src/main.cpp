/**
 * LED Matrix Display (MAX7219)
 * 8x8 or 32x8 cascaded matrices
 * Scrolling text, animations, games
 */

#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <atomic>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Matrix configuration
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4          // Number of 8x8 matrices
#define CS_PIN 15              // Chip Select

// SPI pins (ESP32 default)
// CLK (SCK) - GPIO18
// DIN (MOSI) - GPIO23
// CS - GPIO15

// ============ GLOBALS ============
AsyncWebServer server(80);
MD_Parola display = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

String currentMessage = "ESP32";
uint8_t scrollSpeed = 50;
uint8_t intensity = 5;      // 0-15

textEffect_t scrollEffect = PA_SCROLL_LEFT;
textPosition_t scrollAlign = PA_LEFT;

bool animationRunning = false;

// ============ REQUESTS FROM THE WEB PAGE ============
// Web handlers only put a request in this line. loop() carries them out in order, because the display library
// must not be used from two places at the same time.
enum Action { SHOW_MESSAGE, SET_SPEED, SET_BRIGHTNESS, SET_EFFECT, SHOW_ICON, SHOW_CLOCK, CLEAR_DISPLAY };

struct WebRequest {
  Action action;
  int number;
  String text;
};

#define MAX_WAITING 8
WebRequest waiting[MAX_WAITING];
std::atomic<int> nextIn(0);   // Only the web handlers change this
std::atomic<int> nextOut(0);  // Only loop() changes this

void askFor(AsyncWebServerRequest *request, Action action, int number, const String& text) {
  int after = (nextIn + 1) % MAX_WAITING;
  if (after == nextOut) {
    request->send(503, "text/plain", "Busy, try again");
    return;
  }
  waiting[nextIn].action = action;
  waiting[nextIn].number = number;
  waiting[nextIn].text = text;
  nextIn = after;
  request->send(202, "text/plain", "OK");
}

// ============ ANIMATIONS ============
const uint8_t PROGMEM heart[] = {
  8, 0b00000000, 0b01100110, 0b11111111, 0b11111111,
     0b11111111, 0b01111110, 0b00111100, 0b00011000
};

const uint8_t PROGMEM smiley[] = {
  8, 0b00111100, 0b01000010, 0b10100101, 0b10000001,
     0b10100101, 0b10011001, 0b01000010, 0b00111100
};

const uint8_t PROGMEM skull[] = {
  8, 0b00111100, 0b01111110, 0b11011011, 0b11111111,
     0b01111110, 0b00111100, 0b00100100, 0b01000010
};

void showCustom(const uint8_t *data) {
  // The first byte is the size, then one byte per row
  display.displayClear();
  MD_MAX72XX *matrix = display.getGraphicObject();
  for (uint8_t row = 0; row < 8; row++) {
    matrix->setRow(0, row, pgm_read_byte(data + 1 + row));
  }
  display.displaySuspend(true);  // or the text animation draws over the icon
}

void showClock() {
  static char timeStr[10];  // MD_Parola keeps the pointer
  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  
  sprintf(timeStr, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  
  display.displaySuspend(false);
  display.displayClear();
  display.displayText(timeStr, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
}

void showTemperature() {
  #ifdef ESP32
    float temp = temperatureRead();
    static char tempStr[10];  // MD_Parola keeps the pointer
    sprintf(tempStr, "%.1fC", temp);
    
    display.displaySuspend(false);
    display.displayClear();
    display.displayText(tempStr, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  #endif
}

// ============ TEXT EFFECTS ============
const char* effectNames[] = {
  "SCROLL_LEFT", "SCROLL_RIGHT", "SCROLL_UP", "SCROLL_DOWN",
  "OPENING", "CLOSING", "GROW_UP", "GROW_DOWN",
  "SLICE", "MESH", "FADE", "BLINDS",
  "RANDOM", "WIPE", "SCAN_HORIZ", "SCAN_VERT"
};

const textEffect_t effects[] = {
  PA_SCROLL_LEFT, PA_SCROLL_RIGHT, PA_SCROLL_UP, PA_SCROLL_DOWN,
  PA_OPENING, PA_CLOSING, PA_GROW_UP, PA_GROW_DOWN,
  PA_SLICE, PA_MESH, PA_FADE, PA_BLINDS,
  PA_RANDOM, PA_WIPE, PA_SCAN_HORIZ, PA_SCAN_VERT
};

const int numEffects = sizeof(effects) / sizeof(effects[0]);

void setEffect(int index) {
  if (index >= 0 && index < numEffects) {
    scrollEffect = effects[index];
    display.displaySuspend(false);
    display.displayText(currentMessage.c_str(), scrollAlign, scrollSpeed, 0, scrollEffect, scrollEffect);
    Serial.printf("Effect: %s\n", effectNames[index]);
  }
}

// ============ GAMES ============
int snakeX = 4, snakeY = 4;
int foodX = 2, foodY = 2;
int score = 0;

void drawSnake() {
  display.displayClear();
  display.getGraphicObject()->setPoint(snakeY, snakeX, true);
  display.getGraphicObject()->setPoint(foodY, foodX, true);
}

void moveSnake(char direction) {
  switch (direction) {
    case 'u': snakeY = (snakeY - 1 + 8) % 8; break;
    case 'd': snakeY = (snakeY + 1) % 8; break;
    case 'l': snakeX = (snakeX - 1 + MAX_DEVICES * 8) % (MAX_DEVICES * 8); break;
    case 'r': snakeX = (snakeX + 1) % (MAX_DEVICES * 8); break;
  }
  
  if (snakeX == foodX && snakeY == foodY) {
    score++;
    foodX = random(MAX_DEVICES * 8);
    foodY = random(8);
  }
  
  drawSnake();
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>LED Matrix</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0a0a0a; color: #0f0; min-height: 100vh; }
    .header { background: #1a1a1a; padding: 20px; text-align: center; border-bottom: 2px solid #0f0; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #1a1a1a; border: 2px solid #0f0; border-radius: 10px; padding: 20px; margin-bottom: 20px; }
    .matrix-preview { background: #000; height: 120px; display: flex; align-items: center; justify-content: center; font-size: 2em; border-radius: 8px; margin-bottom: 20px; }
    input[type="text"], textarea { width: 100%; padding: 12px; background: #0a0a0a; color: #0f0; border: 2px solid #0f0; border-radius: 8px; font-family: 'Courier New', monospace; margin-bottom: 10px; }
    button { width: 100%; padding: 15px; background: #0a0a0a; color: #0f0; border: 2px solid #0f0; border-radius: 8px; font-size: 1em; cursor: pointer; margin-bottom: 10px; font-family: inherit; }
    button:hover { background: #0f0; color: #000; }
    .slider-container { margin: 20px 0; }
    .slider { width: 100%; }
    label { display: block; margin-bottom: 5px; }
    .effect-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
    .effect-btn { padding: 10px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🔳 LED Matrix Display</h1>
  </div>
  <div class="container">
    <div class="card">
      <div class="matrix-preview" id="preview">ESP32</div>
      
      <textarea id="message" placeholder="Enter message..." rows="3">Hello World!</textarea>
      <button onclick="sendMessage()">📤 Send Message</button>
      
      <div class="slider-container">
        <label>Speed: <span id="speedVal">50</span></label>
        <input type="range" class="slider" id="speed" min="10" max="200" value="50" oninput="updateSpeed(this.value)">
      </div>
      
      <div class="slider-container">
        <label>Brightness: <span id="brightVal">5</span></label>
        <input type="range" class="slider" id="brightness" min="0" max="15" value="5" oninput="updateBrightness(this.value)">
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">Effects</h3>
      <div class="effect-grid">
        <button class="effect-btn" onclick="setEffect(0)">← Scroll Left</button>
        <button class="effect-btn" onclick="setEffect(1)">Scroll Right →</button>
        <button class="effect-btn" onclick="setEffect(4)">Opening</button>
        <button class="effect-btn" onclick="setEffect(5)">Closing</button>
        <button class="effect-btn" onclick="setEffect(10)">Fade</button>
        <button class="effect-btn" onclick="setEffect(12)">Random</button>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">Quick Actions</h3>
      <button onclick="showIcon('heart')">❤️ Heart</button>
      <button onclick="showIcon('smiley')">😊 Smiley</button>
      <button onclick="showClock()">🕐 Clock</button>
      <button onclick="clearDisplay()">🗑️ Clear</button>
    </div>
  </div>
  
  <script>
    function sendMessage() {
      const msg = document.getElementById('message').value;
      fetch('/api/message?text=' + encodeURIComponent(msg));
      document.getElementById('preview').textContent = msg;
    }
    
    function updateSpeed(val) {
      document.getElementById('speedVal').textContent = val;
      fetch('/api/speed?value=' + val);
    }
    
    function updateBrightness(val) {
      document.getElementById('brightVal').textContent = val;
      fetch('/api/brightness?value=' + val);
    }
    
    function setEffect(id) {
      fetch('/api/effect?id=' + id);
    }
    
    function showIcon(name) {
      fetch('/api/icon?name=' + name);
      document.getElementById('preview').textContent = name.toUpperCase();
    }
    
    function showClock() {
      fetch('/api/clock');
      document.getElementById('preview').textContent = 'CLOCK';
    }
    
    function clearDisplay() {  // Not "clear": in a button that would be the browser's own document.clear()
      fetch('/api/clear');
      document.getElementById('preview').textContent = '';
    }
  </script>
</body>
</html>
)rawliteral";

// ============ CARRYING OUT REQUESTS ============
void carryOut(const WebRequest& r) {
  switch (r.action) {
    case SHOW_MESSAGE:
      currentMessage = r.text;
      display.displaySuspend(false);
      display.displayText(currentMessage.c_str(), scrollAlign, scrollSpeed, 0, scrollEffect, scrollEffect);
      Serial.println("Message: " + currentMessage);
      break;
    case SET_SPEED:
      scrollSpeed = constrain(r.number, 0, 255);
      display.setSpeed(scrollSpeed);
      Serial.printf("Speed: %d\n", scrollSpeed);
      break;
    case SET_BRIGHTNESS:
      intensity = constrain(r.number, 0, 15);
      display.setIntensity(intensity);
      Serial.printf("Brightness: %d\n", intensity);
      break;
    case SET_EFFECT:
      setEffect(r.number);
      break;
    case SHOW_ICON:
      if (r.text == "heart") showCustom(heart);
      else if (r.text == "smiley") showCustom(smiley);
      else if (r.text == "skull") showCustom(skull);
      break;
    case SHOW_CLOCK:
      showClock();
      break;
    case CLEAR_DISPLAY:
      display.displayClear();
      display.displaySuspend(true);  // stay blank until the next message
      break;
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔳 LED Matrix Display (MAX7219)");
  Serial.println("================================\n");
  
  // Initialize display
  display.begin();
  display.setIntensity(intensity);
  display.displayClear();
  
  Serial.printf("✅ Display initialized (%d modules)\n", MAX_DEVICES);
  Serial.printf("   Total pixels: %dx8\n", MAX_DEVICES * 8);
  
  // Test pattern
  display.displayText("INIT", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  delay(1000);
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Configure time
  configTime(0, 0, "pool.ntp.org");
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/message", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("text")) askFor(request, SHOW_MESSAGE, 0, request->getParam("text")->value());
    else request->send(400, "text/plain", "text is missing");
  });
  
  server.on("/api/speed", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("value")) askFor(request, SET_SPEED, request->getParam("value")->value().toInt(), "");
    else request->send(400, "text/plain", "value is missing");
  });
  
  server.on("/api/brightness", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("value")) askFor(request, SET_BRIGHTNESS, request->getParam("value")->value().toInt(), "");
    else request->send(400, "text/plain", "value is missing");
  });
  
  server.on("/api/effect", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("id")) askFor(request, SET_EFFECT, request->getParam("id")->value().toInt(), "");
    else request->send(400, "text/plain", "id is missing");
  });
  
  server.on("/api/icon", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("name")) askFor(request, SHOW_ICON, 0, request->getParam("name")->value());
    else request->send(400, "text/plain", "name is missing");
  });
  
  server.on("/api/clock", HTTP_GET, [](AsyncWebServerRequest *request){
    askFor(request, SHOW_CLOCK, 0, "");
  });
  
  server.on("/api/clear", HTTP_GET, [](AsyncWebServerRequest *request){
    askFor(request, CLEAR_DISPLAY, 0, "");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n🔳 Matrix ready\n");
  
  // Start with welcome message
  display.displayText(currentMessage.c_str(), scrollAlign, scrollSpeed, 0, scrollEffect, scrollEffect);
}

// ============ LOOP ============
void loop() {
  while (nextOut != nextIn) {
    carryOut(waiting[nextOut]);
    nextOut = (nextOut + 1) % MAX_WAITING;
  }
  
  if (display.displayAnimate()) {
    // Animation complete - restart
    display.displayReset();
  }
}

/*
 * WIRING:
 *   MAX7219   ESP32
 *   -------   -----
 *   VCC    ── 5V
 *   GND    ── GND
 *   DIN    ── GPIO23 (MOSI)
 *   CLK    ── GPIO18 (SCK)
 *   CS     ── GPIO15
 * 
 * CASCADING MULTIPLE MODULES:
 *   Module 1 OUT → Module 2 IN
 *   Module 2 OUT → Module 3 IN
 *   etc.
 * 
 * MATRIX TYPES:
 * - FC-16: Common, dots face forward
 * - Generic: Various orientations
 * - Parola: Optimized hardware
 * 
 * MAX7219 FEATURES:
 * - Controls 64 LEDs (8x8)
 * - Cascade up to 8+ modules
 * - 16 brightness levels
 * - SPI interface
 * - Low power
 * 
 * DISPLAY EFFECTS:
 * - Scrolling (left/right/up/down)
 * - Opening/Closing
 * - Fade/Mesh/Blinds
 * - Wipe/Scan
 * - Custom animations
 * 
 * APPLICATIONS:
 * - Scrolling text signs
 * - Clocks and timers
 * - Notifications
 * - Retro games (Snake, Pong)
 * - Spectrum analyzer display
 * - Status indicators
 * 
 * TIPS:
 * - Use 5V for best brightness
 * - Add capacitor across VCC/GND
 * - Keep wires short
 * - Set lower brightness to reduce power
 * - Custom fonts available
 */
