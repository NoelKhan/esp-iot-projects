/**
 * TFT Touchscreen Display (ILI9341)
 * Interactive GUI with touch controls
 * Charts, buttons, sliders, gauges
 */

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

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

// Touch pins
#define TOUCH_CS 22
#define TOUCH_IRQ 21

// Outputs for the RLY button and the slider
#define RELAY_PIN 25
#define RELAY_ON HIGH      // LOW for a relay module that switches on when the pin is low
#define BACKLIGHT_PIN 26   // To the display's LED pin through a transistor, see the README

// Screen dimensions
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

// UI Elements
#define BUTTON_COUNT 6
#define SLIDER_Y 180

// ============ GLOBALS ============
AsyncWebServer server(80);
TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen touch(TOUCH_CS, TOUCH_IRQ);

struct Button {
  int x, y, w, h;
  String label;
  uint16_t color;
  bool pressed;
  void (*callback)();
};

Button buttons[BUTTON_COUNT];

int sliderValue = 50;
bool needsRedraw = true;

// Sensor data for display
float temperature = 23.5;
float humidity = 55.0;
int ledBrightness = 128;
bool relayState = false;

// ============ COLORS ============
#define COLOR_BG 0x0000
#define COLOR_PRIMARY 0x667E
#define COLOR_SUCCESS 0x07E0
#define COLOR_DANGER 0xF800
#define COLOR_WARNING 0xFD20
#define COLOR_TEXT 0xFFFF
#define COLOR_GRAY 0x7BEF

// ============ OUTPUTS ============
void applyRelay() {
  digitalWrite(RELAY_PIN, relayState ? RELAY_ON : !RELAY_ON);
}

void applyBrightness() {
  ledBrightness = max((sliderValue * 255) / 100, 10);  // Never quite dark, or the slider could not be seen
  analogWrite(BACKLIGHT_PIN, ledBrightness);
}

// ============ UI DRAWING ============
void drawButton(int index) {
  Button &btn = buttons[index];
  
  uint16_t color = btn.pressed ? tft.color565(100, 100, 100) : btn.color;
  
  tft.fillRoundRect(btn.x, btn.y, btn.w, btn.h, 8, color);
  tft.drawRoundRect(btn.x, btn.y, btn.w, btn.h, 8, COLOR_TEXT);
  
  tft.setTextColor(COLOR_TEXT);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(btn.label, btn.x + btn.w / 2, btn.y + btn.h / 2, 2);
}

void drawSlider() {
  int sliderX = 20;
  int sliderW = SCREEN_WIDTH - 40;
  int handleX = sliderX + (sliderW * sliderValue) / 100;
  
  // Track
  tft.fillRect(sliderX, SLIDER_Y, sliderW, 4, COLOR_GRAY);
  
  // Filled portion
  tft.fillRect(sliderX, SLIDER_Y, handleX - sliderX, 4, COLOR_PRIMARY);
  
  // Handle
  tft.fillCircle(handleX, SLIDER_Y + 2, 12, COLOR_PRIMARY);
  tft.drawCircle(handleX, SLIDER_Y + 2, 12, COLOR_TEXT);
  
  // Value, next to the word "Brightness": below the slider the buttons would cover it
  tft.setTextColor(COLOR_TEXT);
  tft.setTextDatum(TL_DATUM);
  tft.drawString(String(sliderValue) + "%", 110, SLIDER_Y - 28, 2);
}

void drawGauge(int x, int y, int radius, float value, float maxVal, String label, uint16_t color) {
  // Background circle
  tft.drawCircle(x, y, radius, COLOR_GRAY);
  
  // Value arc (0-180 degrees)
  float angle = (value / maxVal) * 180;
  int segments = 30;
  
  for (int i = 0; i < segments; i++) {
    float a1 = 180 - (i * 180.0 / segments);
    float a2 = 180 - ((i + 1) * 180.0 / segments);
    
    if (a1 >= 180 - angle) {
      int x1 = x + radius * cos(a1 * PI / 180);
      int y1 = y - radius * sin(a1 * PI / 180);
      int x2 = x + radius * cos(a2 * PI / 180);
      int y2 = y - radius * sin(a2 * PI / 180);
      
      tft.drawLine(x1, y1, x2, y2, color);
    }
  }
  
  // Center text
  tft.setTextColor(COLOR_TEXT);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(String(value, 1), x, y - 10, 4);
  tft.drawString(label, x, y + 15, 2);
}

void drawStatusBar() {
  tft.fillRect(0, 0, SCREEN_WIDTH, 30, COLOR_PRIMARY);
  
  tft.setTextColor(COLOR_TEXT);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("ESP32 Dashboard", 10, 8, 2);
  
  // WiFi icon
  if (WiFi.status() == WL_CONNECTED) {
    tft.drawString("WiFi", SCREEN_WIDTH - 50, 8, 2);
  }
}

void drawMainScreen() {
  tft.fillScreen(COLOR_BG);
  
  drawStatusBar();
  
  // Gauges
  drawGauge(80, 100, 50, temperature, 50, "Temp C", COLOR_WARNING);
  drawGauge(240, 100, 50, humidity, 100, "Humid %", COLOR_PRIMARY);
  
  // Slider
  tft.setTextColor(COLOR_TEXT);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("Brightness", 20, SLIDER_Y - 28, 2);
  drawSlider();
  
  // Buttons
  for (int i = 0; i < BUTTON_COUNT; i++) {
    drawButton(i);
  }
}

// ============ BUTTON CALLBACKS ============
void onButton1() {
  Serial.println("Button 1 pressed");
  temperature += 1.0;
  needsRedraw = true;
}

void onButton2() {
  Serial.println("Button 2 pressed");
  temperature -= 1.0;
  needsRedraw = true;
}

void onButton3() {
  Serial.println("Button 3 pressed");
  humidity += 5.0;
  needsRedraw = true;
}

void onButton4() {
  Serial.println("Button 4 pressed");
  humidity -= 5.0;
  needsRedraw = true;
}

void onButton5() {
  relayState = !relayState;
  applyRelay();
  Serial.println("Relay: " + String(relayState ? "ON" : "OFF"));
  buttons[4].color = relayState ? COLOR_SUCCESS : COLOR_DANGER;
  needsRedraw = true;
}

void onButton6() {
  Serial.println("Reset values");
  temperature = 23.5;
  humidity = 55.0;
  sliderValue = 50;
  needsRedraw = true;
}

// ============ TOUCH HANDLING ============
void handleTouch() {
  if (!touch.touched()) {
    // Reset pressed states
    for (int i = 0; i < BUTTON_COUNT; i++) {
      if (buttons[i].pressed) {
        buttons[i].pressed = false;
        needsRedraw = true;
      }
    }
    return;
  }
  
  TS_Point p = touch.getPoint();
  
  // Map touch coordinates to screen coordinates
  int x = map(p.x, 200, 3700, 0, SCREEN_WIDTH);
  int y = map(p.y, 240, 3800, 0, SCREEN_HEIGHT);
  
  // Check buttons
  for (int i = 0; i < BUTTON_COUNT; i++) {
    Button &btn = buttons[i];
    
    if (x >= btn.x && x <= btn.x + btn.w &&
        y >= btn.y && y <= btn.y + btn.h) {
      
      if (!btn.pressed) {
        btn.pressed = true;
        if (btn.callback) {
          btn.callback();
        }
        needsRedraw = true;
      }
      return;
    }
  }
  
  // Check slider
  if (y >= SLIDER_Y - 15 && y <= SLIDER_Y + 15) {
    int sliderX = 20;
    int sliderW = SCREEN_WIDTH - 40;
    
    if (x >= sliderX && x <= sliderX + sliderW) {
      sliderValue = ((x - sliderX) * 100) / sliderW;
      sliderValue = constrain(sliderValue, 0, 100);
      needsRedraw = true;
    }
  }
}

// ============ WEB API ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>TFT Display</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a1a; color: white; padding: 20px; }
    .card { background: #2a2a2a; border-radius: 10px; padding: 20px; margin-bottom: 20px; }
    .value { font-size: 2em; font-weight: bold; color: #667eea; }
    input[type="range"] { width: 100%; }
    button { padding: 10px 20px; background: #667eea; border: none; border-radius: 5px; color: white; cursor: pointer; }
  </style>
</head>
<body>
  <h1>TFT Display Control</h1>
  <div class="card">
    <h3>Temperature</h3>
    <div class="value" id="temp">23.5°C</div>
    <button onclick="adjust('temp', 1)">+</button>
    <button onclick="adjust('temp', -1)">-</button>
  </div>
  <div class="card">
    <h3>Humidity</h3>
    <div class="value" id="humid">55%</div>
    <button onclick="adjust('humid', 5)">+</button>
    <button onclick="adjust('humid', -5)">-</button>
  </div>
  <div class="card">
    <h3>Brightness</h3>
    <input type="range" id="bright" min="0" max="100" value="50" oninput="setBrightness(this.value)">
    <div class="value" id="brightVal">50%</div>
  </div>
  
  <script>
    function adjust(type, val) {
      fetch('/api/adjust?type=' + type + '&val=' + val).then(() => update());
    }
    
    function setBrightness(val) {
      document.getElementById('brightVal').textContent = val + '%';
      fetch('/api/brightness?val=' + val);
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('temp').textContent = d.temp.toFixed(1) + '°C';
          document.getElementById('humid').textContent = d.humid.toFixed(0) + '%';
        });
    }
    
    setInterval(update, 2000);
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🖥️ TFT Touchscreen Display");
  Serial.println("==========================\n");
  
  // Relay off before its pin becomes an output, so that it does not click at the start
  applyRelay();
  pinMode(RELAY_PIN, OUTPUT);
  applyBrightness();
  
  // Initialize display
  tft.init();
  tft.setRotation(1);  // Landscape
  tft.fillScreen(COLOR_BG);
  
  tft.setTextColor(COLOR_TEXT);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Initializing...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, 4);
  
  Serial.println("✅ Display initialized");
  
  // Initialize touch
  touch.begin();
  touch.setRotation(1);
  Serial.println("✅ Touch initialized");
  
  // Setup buttons (bottom row)
  int btnW = 45;
  int btnH = 30;
  int btnY = SCREEN_HEIGHT - btnH - 5;
  int spacing = 8;
  
  buttons[0] = {10 + (btnW + spacing) * 0, btnY, btnW, btnH, "T+", COLOR_WARNING, false, onButton1};
  buttons[1] = {10 + (btnW + spacing) * 1, btnY, btnW, btnH, "T-", COLOR_PRIMARY, false, onButton2};
  buttons[2] = {10 + (btnW + spacing) * 2, btnY, btnW, btnH, "H+", COLOR_WARNING, false, onButton3};
  buttons[3] = {10 + (btnW + spacing) * 3, btnY, btnW, btnH, "H-", COLOR_PRIMARY, false, onButton4};
  buttons[4] = {10 + (btnW + spacing) * 4, btnY, btnW, btnH, "RLY", COLOR_DANGER, false, onButton5};
  buttons[5] = {10 + (btnW + spacing) * 5, btnY, btnW, btnH, "RST", COLOR_GRAY, false, onButton6};
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n⚠️ WiFi not connected");
  }
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["temp"] = temperature;
    doc["humid"] = humidity;
    doc["brightness"] = sliderValue;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/adjust", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("type") && request->hasParam("val")) {
      String type = request->getParam("type")->value();
      float val = request->getParam("val")->value().toFloat();
      
      if (type == "temp") temperature += val;
      else if (type == "humid") humidity += val;
      
      needsRedraw = true;
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/brightness", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("val")) {
      sliderValue = constrain(request->getParam("val")->value().toInt(), 0, 100);
      needsRedraw = true;
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n🖥️ Display ready\n");
  
  drawMainScreen();
}

// ============ LOOP ============
void loop() {
  handleTouch();
  
  if (needsRedraw) {
    needsRedraw = false;
    applyBrightness();
    drawMainScreen();
  }
  
  delay(50);
}

/*
 * WIRING (ILI9341 + XPT2046):
 *   Display   ESP32     ESP32-C5
 *   -------   -----     --------
 *   VCC    ── 3.3V   ── 3.3V
 *   GND    ── GND    ── GND
 *   CS     ── GPIO15 ── GPIO15
 *   RESET  ── GPIO4  ── GPIO4
 *   DC     ── GPIO2  ── GPIO2
 *   MOSI   ── GPIO23 ── GPIO23
 *   SCK    ── GPIO18 ── GPIO18
 *   LED    ── GPIO26 through a transistor, or 3.3V (then the slider does not dim)
 *   Relay  ── GPIO25 (IN of a relay module)
 *   MISO   ── GPIO19 ── GPIO19
 *   
 *   Touch     ESP32     ESP32-C5
 *   -------   -----     --------
 *   T_CS   ── GPIO22 ── GPIO22
 *   T_IRQ  ── GPIO21 ── GPIO21
 *   T_DIN  ── GPIO23 ── GPIO23 (shared)
 *   T_CLK  ── GPIO18 ── GPIO18 (shared)
 *   T_DO   ── GPIO19 ── GPIO19 (shared)
 * 
 * TFT_eSPI CONFIGURATION:
 * - The driver, pins and SPI frequency are build_flags in platformio.ini ([env:esp32])
 * - Other boards need the same flags with their own pins
 * 
 * DISPLAY SPECS:
 * - Resolution: 320x240 pixels
 * - Colors: 65K (RGB565)
 * - Touch: Resistive (XPT2046)
 * - Viewing angle: 160°
 * - Backlight: LED
 * 
 * UI CAPABILITIES:
 * - Buttons with callbacks
 * - Sliders with live feedback
 * - Gauges and charts
 * - Custom graphics
 * - Multi-page interfaces
 * - Touch gestures
 * 
 * APPLICATIONS:
 * - Control panels
 * - Smart home displays
 * - Weather stations
 * - Audio visualizers
 * - Game interfaces
 * - Industrial HMI
 * 
 * TIPS:
 * - Calibrate touch for accuracy
 * - Use sprites for smooth animations
 * - Implement double buffering
 * - Add debouncing for buttons
 * - Optimize drawing calls
 * - Consider LVGL for complex UIs
 */
