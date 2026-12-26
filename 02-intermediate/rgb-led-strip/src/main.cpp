/**
 * RGB LED Strip Controller (WS2812B/NeoPixel)
 * Addressable LED effects and patterns
 * Web interface for color and animation control
 */

#include <Arduino.h>
#include <FastLED.h>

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

#define LED_PIN 25
#define NUM_LEDS 60
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

// ============ GLOBALS ============
AsyncWebServer server(80);
CRGB leds[NUM_LEDS];

uint8_t brightness = 128;
uint8_t currentEffect = 0;
uint8_t speed = 50;  // 1 to 100

CRGB primaryColor = CRGB::Blue;
CRGB secondaryColor = CRGB::Red;

// ============ LED EFFECTS ============
void rainbow() {
  static uint8_t hue = 0;
  fill_rainbow(leds, NUM_LEDS, hue, 7);
  hue += speed / 10;
}

void rainbowWithGlitter() {
  rainbow();
  if (random8() < 80) {
    leds[random16(NUM_LEDS)] += CRGB::White;
  }
}

void confetti() {
  fadeToBlackBy(leds, NUM_LEDS, 10);
  int pos = random16(NUM_LEDS);
  leds[pos] += CHSV(random8(), 200, 255);
}

void sinelon() {
  fadeToBlackBy(leds, NUM_LEDS, 20);
  int pos = beatsin16(speed, 0, NUM_LEDS - 1);
  leds[pos] += primaryColor;
}

void bpm() {
  uint8_t beat = beatsin8(speed, 64, 255);
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = ColorFromPalette(RainbowColors_p, beat - i * 10);
  }
}

void juggle() {
  fadeToBlackBy(leds, NUM_LEDS, 20);
  uint8_t dothue = 0;
  for (int i = 0; i < 8; i++) {
    leds[beatsin16(i + 7, 0, NUM_LEDS - 1)] |= CHSV(dothue, 200, 255);
    dothue += 32;
  }
}

void fire() {
  static byte heat[NUM_LEDS];
  
  for (int i = 0; i < NUM_LEDS; i++) {
    heat[i] = qsub8(heat[i], random8(0, ((55 * 10) / NUM_LEDS) + 2));
  }
  
  for (int k = NUM_LEDS - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }
  
  if (random8() < 120) {
    int y = random8(7);
    heat[y] = qadd8(heat[y], random8(160, 255));
  }
  
  for (int j = 0; j < NUM_LEDS; j++) {
    byte t192 = scale8(heat[j], 191);
    byte heatramp = t192 & 0x3F;
    heatramp <<= 2;
    
    if (t192 & 0x80) {
      leds[j] = CRGB(255, 255, heatramp);
    } else if (t192 & 0x40) {
      leds[j] = CRGB(255, heatramp, 0);
    } else {
      leds[j] = CRGB(heatramp, 0, 0);
    }
  }
}

void solidColor() {
  fill_solid(leds, NUM_LEDS, primaryColor);
}

void colorWipe() {
  static uint16_t pos = 0;
  leds[pos % NUM_LEDS] = primaryColor;
  pos++;
}

void theaterChase() {
  static uint8_t offset = 0;
  
  for (int i = 0; i < NUM_LEDS; i++) {
    if ((i + offset) % 3 == 0) {
      leds[i] = primaryColor;
    } else {
      leds[i] = CRGB::Black;
    }
  }
  
  offset = (offset + 1) % 3;
}

void runEffect() {
  switch (currentEffect) {
    case 0: solidColor(); break;
    case 1: rainbow(); break;
    case 2: rainbowWithGlitter(); break;
    case 3: confetti(); break;
    case 4: sinelon(); break;
    case 5: bpm(); break;
    case 6: juggle(); break;
    case 7: fire(); break;
    case 8: colorWipe(); break;
    case 9: theaterChase(); break;
  }
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>RGB LED Controller</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0a0a0a; color: white; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #1a1a1a; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .effect-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; margin: 15px 0; }
    .effect-btn { padding: 15px; background: #2a2a2a; border: none; border-radius: 10px; color: white; cursor: pointer; }
    .effect-btn.active { background: #667eea; }
    .color-picker { width: 100%; height: 50px; border: none; border-radius: 10px; cursor: pointer; }
    input[type="range"] { width: 100%; }
    label { display: block; margin: 10px 0 5px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>💡 RGB LED Controller</h1>
  </div>
  <div class="container">
    <div class="card">
      <h3>Effects</h3>
      <div class="effect-grid">
        <button class="effect-btn" onclick="setEffect(0)">Solid</button>
        <button class="effect-btn" onclick="setEffect(1)">Rainbow</button>
        <button class="effect-btn" onclick="setEffect(2)">Rainbow + Glitter</button>
        <button class="effect-btn" onclick="setEffect(3)">Confetti</button>
        <button class="effect-btn" onclick="setEffect(4)">Sinelon</button>
        <button class="effect-btn" onclick="setEffect(5)">BPM</button>
        <button class="effect-btn" onclick="setEffect(6)">Juggle</button>
        <button class="effect-btn" onclick="setEffect(7)">Fire</button>
        <button class="effect-btn" onclick="setEffect(8)">Wipe</button>
        <button class="effect-btn" onclick="setEffect(9)">Theater</button>
      </div>
    </div>
    
    <div class="card">
      <label>Primary Color</label>
      <input type="color" class="color-picker" id="color1" value="#0000ff" onchange="setColor(1, this.value)">
      
      <label>Brightness: <span id="brightVal">50%</span></label>
      <input type="range" id="brightness" min="0" max="255" value="128" oninput="setBrightness(this.value)">
      
      <label>Speed: <span id="speedVal">50</span></label>
      <input type="range" id="speed" min="1" max="100" value="50" oninput="setSpeed(this.value)">
    </div>
  </div>
  
  <script>
    function setEffect(id) {
      fetch('/api/effect?id=' + id);
      markEffect(id);
    }
    
    function markEffect(id) {
      document.querySelectorAll('.effect-btn').forEach((btn, i) => {
        btn.classList.toggle('active', i === id);
      });
    }
    
    function setColor(num, color) {
      const hex = color.substring(1);
      fetch('/api/color?num=' + num + '&hex=' + hex);
    }
    
    function setBrightness(val) {
      document.getElementById('brightVal').textContent = Math.round(val * 100 / 255) + '%';
      fetch('/api/brightness?val=' + val);
    }
    
    function setSpeed(val) {
      document.getElementById('speedVal').textContent = val;
      fetch('/api/speed?val=' + val);
    }
    
    // Show what the strip is doing now
    fetch('/api/status').then(r => r.json()).then(d => {
      markEffect(d.effect);
      document.getElementById('color1').value = d.color;
      document.getElementById('brightness').value = d.brightness;
      document.getElementById('brightVal').textContent = Math.round(d.brightness * 100 / 255) + '%';
      document.getElementById('speed').value = d.speed;
      document.getElementById('speedVal').textContent = d.speed;
    });
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  Serial.println("\n💡 RGB LED Strip Controller");
  
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(brightness);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);  // Only for the web page. It connects in the background, the light does not wait for it
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    char color[8];
    snprintf(color, sizeof(color), "#%02x%02x%02x", primaryColor.r, primaryColor.g, primaryColor.b);
    JsonDocument doc;
    doc["effect"] = currentEffect;
    doc["color"] = color;
    doc["brightness"] = brightness;
    doc["speed"] = speed;
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/effect", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("id")) {
      currentEffect = request->getParam("id")->value().toInt();
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/color", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("hex")) {
      String hex = request->getParam("hex")->value();
      long number = strtol(hex.c_str(), NULL, 16);
      uint8_t r = number >> 16;
      uint8_t g = number >> 8 & 0xFF;
      uint8_t b = number & 0xFF;
      primaryColor = CRGB(r, g, b);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/brightness", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("val")) {
      brightness = request->getParam("val")->value().toInt();
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/speed", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("val")) {
      speed = request->getParam("val")->value().toInt();
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
}

// ============ LOOP ============
void loop() {
  // Say where the web page is each time Wi-Fi connects
  static bool wasConnected = false;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  wasConnected = connected;
  
  FastLED.setBrightness(brightness);
  runEffect();
  FastLED.show();
  delay(20);
}

/*
 * WIRING (WS2812B):
 *   LED Strip   ESP32     ESP32-C5
 *   ---------   -----     --------
 *   VCC      ── 5V     ── 5V
 *   GND      ── GND    ── GND
 *   DIN      ── GPIO25 ── GPIO25
 * 
 * IMPORTANT:
 * - WS2812B needs 5V power
 * - Each LED draws ~60mA at full white
 * - 60 LEDs = 3.6A max - use external power!
 * - Add 1000µF capacitor across power
 * - Add 470Ω resistor on data line
 * 
 * LED TYPES:
 * - WS2812B: Most common, integrated driver
 * - SK6812: Similar to WS2812B
 * - APA102: SPI-based, more reliable
 * 
 * APPLICATIONS:
 * - Room lighting
 * - Accent lighting
 * - Music visualizer
 * - Notification lights
 * - Gaming setups
 */
