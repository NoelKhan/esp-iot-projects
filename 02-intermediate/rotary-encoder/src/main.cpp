/**
 * Rotary Encoder with Push Button
 * Menu navigation and volume control
 * Interrupts for accurate counting
 */

#include <Arduino.h>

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

// Rotary encoder pins
#define ENCODER_CLK 25      // CLK (A)
#define ENCODER_DT 26       // DT (B)
#define ENCODER_SW 27       // Switch/Button

// Optional outputs
#define LED_PIN 2
#define BUZZER_PIN 4

// ============ GLOBALS ============
AsyncWebServer server(80);

volatile long encoderPosition = 0;
volatile bool lastCLK = HIGH;
volatile unsigned long lastInterruptTime = 0;

int currentValue = 50;      // Current value (0-100)
int currentMenu = 0;         // Menu selection
bool buttonPressed = false;
unsigned long lastButtonTime = 0;

const char* menuItems[] = {
  "Volume",
  "Brightness", 
  "Speed",
  "Temperature",
  "Settings"
};
const int menuCount = 5;

// ============ INTERRUPT HANDLERS ============
void IRAM_ATTR handleEncoder() {
  unsigned long interruptTime = millis();
  
  // Debounce
  if (interruptTime - lastInterruptTime < 5) return;
  lastInterruptTime = interruptTime;
  
  bool currentCLK = digitalRead(ENCODER_CLK);
  bool currentDT = digitalRead(ENCODER_DT);
  
  if (currentCLK != lastCLK) {
    if (currentDT != currentCLK) {
      encoderPosition++;
    } else {
      encoderPosition--;
    }
    lastCLK = currentCLK;
  }
}

void IRAM_ATTR handleButton() {
  unsigned long buttonTime = millis();
  if (buttonTime - lastButtonTime > 200) {  // Debounce
    buttonPressed = true;
    lastButtonTime = buttonTime;
  }
}

// ============ ENCODER READING ============
long getEncoderPosition() {
  long pos;
  noInterrupts();
  pos = encoderPosition;
  interrupts();
  return pos;
}

void setEncoderPosition(long pos) {
  noInterrupts();
  encoderPosition = pos;
  interrupts();
}

// ============ VALUE CONTROL ============
void updateValue(int change) {
  currentValue += change;
  currentValue = constrain(currentValue, 0, 100);
  
  Serial.printf("📊 %s: %d%%\n", menuItems[currentMenu], currentValue);
  
  // Visual feedback
  if (change != 0) {
    digitalWrite(LED_PIN, HIGH);
    tone(BUZZER_PIN, change > 0 ? 1000 : 800, 50);
  }
}

void updateMenu(int change) {
  currentMenu += change;
  
  if (currentMenu < 0) currentMenu = menuCount - 1;
  if (currentMenu >= menuCount) currentMenu = 0;
  
  Serial.printf("📋 Menu: %s\n", menuItems[currentMenu]);
  
  // Feedback
  tone(BUZZER_PIN, 1500, 30);
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Rotary Encoder</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; display: flex; justify-content: center; align-items: center; }
    .container { max-width: 400px; width: 100%; padding: 20px; }
    .card { background: #16213e; border-radius: 20px; padding: 30px; box-shadow: 0 10px 30px rgba(0,0,0,0.5); }
    .encoder-display { text-align: center; margin-bottom: 30px; }
    .menu-name { font-size: 1.2em; color: #f39c12; margin-bottom: 10px; }
    .value-display { font-size: 4em; font-weight: bold; color: #3498db; }
    .knob-container { position: relative; width: 200px; height: 200px; margin: 0 auto 30px; }
    .knob { width: 100%; height: 100%; border-radius: 50%; background: linear-gradient(135deg, #2c3e50, #34495e); border: 8px solid #3498db; position: relative; transition: transform 0.3s; box-shadow: 0 5px 20px rgba(52,152,219,0.3); }
    .knob-pointer { position: absolute; top: 10%; left: 50%; width: 4px; height: 30%; background: #3498db; transform-origin: bottom center; border-radius: 2px; }
    .menu-list { display: flex; flex-direction: column; gap: 10px; }
    .menu-item { padding: 15px; background: #0f0f1a; border-radius: 10px; border-left: 4px solid transparent; transition: all 0.3s; }
    .menu-item.active { background: #2c3e50; border-left-color: #3498db; }
    .stats { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; margin-top: 20px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 1.5em; font-weight: bold; color: #3498db; }
    .stat-label { font-size: 0.8em; color: #666; }
  </style>
</head>
<body>
  <div class="container">
    <div class="card">
      <div class="encoder-display">
        <div class="menu-name" id="menuName">Volume</div>
        <div class="value-display"><span id="value">50</span>%</div>
      </div>
      
      <div class="knob-container">
        <div class="knob" id="knob">
          <div class="knob-pointer"></div>
        </div>
      </div>
      
      <div class="menu-list" id="menuList"></div>
      
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value" id="position">0</div>
          <div class="stat-label">Encoder Position</div>
        </div>
        <div class="stat-box">
          <div class="stat-value" id="clicks">0</div>
          <div class="stat-label">Total Clicks</div>
        </div>
      </div>
    </div>
  </div>
  
  <script>
    const menus = ['Volume', 'Brightness', 'Speed', 'Temperature', 'Settings'];
    let totalClicks = 0;
    
    function renderMenu() {
      const list = document.getElementById('menuList');
      list.innerHTML = menus.map((item, i) => 
        `<div class="menu-item" id="menu${i}">${item}</div>`
      ).join('');
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('value').textContent = d.value;
          document.getElementById('menuName').textContent = menus[d.menu];
          document.getElementById('position').textContent = d.position;
          
          // Update knob rotation
          const knob = document.getElementById('knob');
          const angle = (d.value / 100) * 270 - 135;
          knob.style.transform = `rotate(${angle}deg)`;
          
          // Highlight active menu
          menus.forEach((_, i) => {
            const el = document.getElementById('menu' + i);
            if (el) el.className = 'menu-item' + (i === d.menu ? ' active' : '');
          });
          
          totalClicks = Math.abs(d.position);
          document.getElementById('clicks').textContent = totalClicks;
        });
    }
    
    renderMenu();
    setInterval(update, 500);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🎛️ Rotary Encoder Controller");
  Serial.println("============================\n");
  
  // Initialize pins
  pinMode(ENCODER_CLK, INPUT_PULLUP);
  pinMode(ENCODER_DT, INPUT_PULLUP);
  pinMode(ENCODER_SW, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  lastCLK = digitalRead(ENCODER_CLK);
  
  // Attach interrupts
  attachInterrupt(digitalPinToInterrupt(ENCODER_CLK), handleEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_DT), handleEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_SW), handleButton, FALLING);
  
  Serial.println("✅ Encoder interrupts attached");
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{";
    json += "\"value\":" + String(currentValue) + ",";
    json += "\"menu\":" + String(currentMenu) + ",";
    json += "\"position\":" + String(getEncoderPosition());
    json += "}";
    request->send(200, "application/json", json);
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n🎛️ Rotate encoder to change value");
  Serial.println("🔘 Press button to switch menu\n");
}

// ============ LOOP ============
void loop() {
  static long lastPosition = 0;
  long currentPosition = getEncoderPosition();
  
  // Check for rotation
  if (currentPosition != lastPosition) {
    int change = currentPosition - lastPosition;
    updateValue(change * 2);  // Multiply for faster changes
    lastPosition = currentPosition;
    
    digitalWrite(LED_PIN, LOW);
  }
  
  // Check for button press
  if (buttonPressed) {
    buttonPressed = false;
    updateMenu(1);
    
    // Reset value for new menu
    currentValue = 50;
    
    // Feedback
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
  }
  
  delay(10);
}

/*
 * WIRING:
 *   Encoder    ESP32
 *   -------    -----
 *   CLK (A) ── GPIO25
 *   DT  (B) ── GPIO26
 *   SW      ── GPIO27
 *   +       ── 3.3V
 *   GND     ── GND
 * 
 * NOTES:
 * - Most rotary encoders have pull-up resistors built in
 * - If readings are erratic, add 0.1uF capacitors between pins and GND
 * - Some encoders generate 2-4 pulses per detent (click)
 * - CLK and DT must be interrupt-capable pins
 * - Direction determined by which pin changes first
 */
