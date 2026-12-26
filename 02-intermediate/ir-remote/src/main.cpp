/**
 * IR Remote Control Receiver
 * Decode TV remote commands
 * Universal remote learning system
 */

#include <Arduino.h>
#include <IRremote.hpp>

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

// Login for the web page. The page refuses everything until you set your own password (8 characters or more)
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";

// IR receiver pin
#define IR_RECEIVE_PIN 15

// LED feedback
#define LED_PIN 2

// Max stored commands
#define MAX_COMMANDS 50

// ============ GLOBALS ============
AsyncWebServer server(80);

struct IRCommand {
  char name[32];
  uint8_t protocol;
  uint32_t address;
  uint32_t command;
  bool active;
};

IRCommand learnedCommands[MAX_COMMANDS];

String lastProtocol = "";
uint32_t lastAddress = 0;
uint32_t lastCommand = 0;
unsigned long lastReceiveTime = 0;

bool learningMode = false;
String learningName = "";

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

// ============ IR DECODING ============
const char* getProtocolName(uint8_t protocol) {
  switch (protocol) {
    case NEC: return "NEC";
    case SONY: return "SONY";
    case RC5: return "RC5";
    case RC6: return "RC6";
    case SAMSUNG: return "SAMSUNG";
    case LG: return "LG";
    case PANASONIC: return "PANASONIC";
    default: return "UNKNOWN";
  }
}

// First free place in the list, or -1 if it is full
int freeSlot() {
  for (int i = 0; i < MAX_COMMANDS; i++) {
    if (!learnedCommands[i].active) return i;
  }
  return -1;
}

void processIRData() {
  if (IrReceiver.decode()) {
    
    lastProtocol = getProtocolName(IrReceiver.decodedIRData.protocol);
    lastAddress = IrReceiver.decodedIRData.address;
    lastCommand = IrReceiver.decodedIRData.command;
    lastReceiveTime = millis();
    
    // LED feedback
    digitalWrite(LED_PIN, HIGH);
    
    // Print details
    Serial.println("\n📡 IR Signal Received:");
    Serial.printf("   Protocol: %s\n", lastProtocol.c_str());
    Serial.printf("   Address:  0x%04X\n", lastAddress);
    Serial.printf("   Command:  0x%04X\n", lastCommand);
    Serial.printf("   Raw:      0x%08X\n", IrReceiver.decodedIRData.decodedRawData);
    
    // Learning mode
    if (learningMode && learningName.length() > 0) {
      int slot = freeSlot();
      if (slot >= 0) {
        IRCommand& cmd = learnedCommands[slot];
        strncpy(cmd.name, learningName.c_str(), 31);
        cmd.protocol = IrReceiver.decodedIRData.protocol;
        cmd.address = lastAddress;
        cmd.command = lastCommand;
        cmd.active = true;
        
        Serial.printf("✅ Learned: %s\n", learningName.c_str());
        learningMode = false;
        learningName = "";
      }
    }
    
    // Check if matches learned command
    for (int i = 0; i < MAX_COMMANDS; i++) {
      IRCommand& cmd = learnedCommands[i];
      if (cmd.active && 
          cmd.protocol == IrReceiver.decodedIRData.protocol &&
          cmd.address == lastAddress && 
          cmd.command == lastCommand) {
        Serial.printf("🎯 Matched: %s\n", cmd.name);
        // Trigger action here
        break;
      }
    }
    
    IrReceiver.resume();
    
    delay(50);
    digitalWrite(LED_PIN, LOW);
  }
}

// ============ COMMAND MANAGEMENT ============
void clearCommands() {
  for (int i = 0; i < MAX_COMMANDS; i++) {
    learnedCommands[i].active = false;
  }
  Serial.println("🗑️ All commands cleared");
}

void deleteCommand(int index) {
  if (index >= 0 && index < MAX_COMMANDS && learnedCommands[index].active) {
    learnedCommands[index].active = false;
    Serial.printf("🗑️ Deleted: %s\n", learnedCommands[index].name);
  }
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>IR Remote Control</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #8e44ad 0%, #9b59b6 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .signal-display { text-align: center; padding: 30px; background: #0f0f1a; border-radius: 10px; margin-bottom: 20px; }
    .protocol { font-size: 1.5em; color: #9b59b6; font-weight: bold; }
    .code { font-family: monospace; font-size: 1.2em; color: #3498db; margin: 10px 0; }
    .learn-section { background: #2c3e50; padding: 20px; border-radius: 10px; margin-bottom: 20px; }
    .learn-section input { width: 100%; padding: 12px; border: none; border-radius: 8px; background: #0f0f1a; color: white; margin-bottom: 10px; }
    button { width: 100%; padding: 15px; border: none; border-radius: 10px; font-size: 1em; cursor: pointer; margin-bottom: 10px; }
    .btn-learn { background: #9b59b6; color: white; }
    .btn-clear { background: #e74c3c; color: white; }
    .command-list { display: flex; flex-direction: column; gap: 10px; }
    .command-item { background: #0f0f1a; padding: 15px; border-radius: 10px; display: flex; justify-content: space-between; align-items: center; }
    .command-name { font-weight: bold; }
    .command-code { font-family: monospace; font-size: 0.8em; color: #666; }
    .btn-delete { padding: 8px 15px; background: #e74c3c; border: none; border-radius: 5px; color: white; cursor: pointer; }
    .status { padding: 10px; border-radius: 8px; text-align: center; margin-bottom: 15px; }
    .status.learning { background: #f39c12; color: #000; }
    .status.idle { background: #27ae60; }
  </style>
</head>
<body>
  <div class="header">
    <h1>📡 IR Remote Control</h1>
  </div>
  <div class="container">
    <div class="card">
      <div id="status" class="status idle">Ready - Point remote at sensor</div>
      
      <div class="signal-display">
        <div class="protocol" id="protocol">-</div>
        <div class="code">Address: <span id="address">-</span></div>
        <div class="code">Command: <span id="command">-</span></div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">🎓 Learn New Command</h3>
      <div class="learn-section">
        <input type="text" id="learnName" placeholder="Command name (e.g., 'Power', 'Volume Up')">
        <button class="btn-learn" onclick="startLearning()">📖 Learn Command</button>
      </div>
    </div>
    
    <div class="card">
      <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:15px">
        <h3>📚 Learned Commands (<span id="count">0</span>)</h3>
        <button class="btn-clear" onclick="clearAll()" style="width:auto; padding:10px 20px">Clear All</button>
      </div>
      <div class="command-list" id="commands"></div>
    </div>
  </div>
  
  <script>
    const CHANGE={method:'POST',headers:{'X-Web-UI':'1'}};  // For requests that change something
    let learning = false;
    
    function startLearning() {
      const name = document.getElementById('learnName').value.trim();
      if (!name) {
        alert('Please enter a command name');
        return;
      }
      
      fetch('/api/learn?name=' + encodeURIComponent(name), CHANGE)
        .then(r => {
          if (!r.ok) return r.text().then(alert);
          learning = true;
          document.getElementById('status').className = 'status learning';
          document.getElementById('status').textContent = 'Learning: ' + name + ' - Press button on remote';
        });
    }
    
    function clearAll() {
      if (confirm('Delete all learned commands?')) {
        fetch('/api/clear', CHANGE).then(() => update());
      }
    }
    
    function deleteCmd(index) {
      fetch('/api/delete?index=' + index, CHANGE).then(() => update());
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('protocol').textContent = d.protocol || '-';
          document.getElementById('address').textContent = d.address ? '0x' + d.address.toString(16).toUpperCase() : '-';
          document.getElementById('command').textContent = d.command ? '0x' + d.command.toString(16).toUpperCase() : '-';
          
          if (d.learning) {
            learning = true;
            document.getElementById('status').className = 'status learning';
            document.getElementById('status').textContent = 'Learning mode active...';
          } else {
            // Clear the name only when learning has just finished, not while somebody types
            if (learning) document.getElementById('learnName').value = '';
            learning = false;
            document.getElementById('status').className = 'status idle';
            document.getElementById('status').textContent = 'Ready - Point remote at sensor';
          }
          
          document.getElementById('count').textContent = d.commands.length;
          
          const list = document.getElementById('commands');
          if (d.commands.length === 0) {
            list.innerHTML = '<div style="text-align:center;color:#666;padding:20px">No commands learned yet</div>';
          } else {
            list.innerHTML = d.commands.map(cmd => `
              <div class="command-item">
                <div>
                  <div class="command-name">${cmd.name}</div>
                  <div class="command-code">${cmd.protocol} - 0x${cmd.address.toString(16).toUpperCase()} / 0x${cmd.command.toString(16).toUpperCase()}</div>
                </div>
                <button class="btn-delete" onclick="deleteCmd(${cmd.index})">Delete</button>
              </div>
            `).join('');
          }
        });
    }
    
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
  
  Serial.println("\n📡 IR Remote Control Receiver");
  Serial.println("==============================\n");
  
  // Initialize IR
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  Serial.printf("✅ IR Receiver on GPIO %d\n", IR_RECEIVE_PIN);
  Serial.println("   Ready to receive at 38kHz");
  
  pinMode(LED_PIN, OUTPUT);
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Web routes
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["protocol"] = lastProtocol;
    doc["address"] = lastAddress;
    doc["command"] = lastCommand;
    doc["learning"] = learningMode;
    
    JsonArray cmds = doc["commands"].to<JsonArray>();
    for (int i = 0; i < MAX_COMMANDS; i++) {
      if (learnedCommands[i].active) {
        JsonObject cmd = cmds.add<JsonObject>();
        cmd["index"] = i;  // For /api/delete
        cmd["name"] = learnedCommands[i].name;
        cmd["protocol"] = getProtocolName(learnedCommands[i].protocol);
        cmd["address"] = learnedCommands[i].address;
        cmd["command"] = learnedCommands[i].command;
      }
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/learn", HTTP_POST, [](AsyncWebServerRequest *request){
    if (freeSlot() < 0) {
      request->send(409, "text/plain", "The list is full, delete a command first");
      return;
    }
    if (request->hasParam("name")) {
      learningName = request->getParam("name")->value();
      learningMode = true;
      Serial.println("🎓 Learning mode: " + learningName);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/clear", HTTP_POST, [](AsyncWebServerRequest *request){
    clearCommands();
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/delete", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request->hasParam("index")) {
      int index = request->getParam("index")->value().toInt();
      deleteCommand(index);
    }
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📡 Point your remote at the sensor and press buttons\n");
}

// ============ LOOP ============
void loop() {
  processIRData();
}

/*
 * WIRING:
 *   IR Receiver   ESP32
 *   -----------   -----
 *   OUT/Signal ── GPIO15
 *   VCC        ── 3.3V
 *   GND        ── GND
 * 
 * COMMON IR RECEIVERS:
 * - TSOP38238 (38kHz, most common)
 * - TSOP4838
 * - VS1838B
 * 
 * SUPPORTED PROTOCOLS:
 * - NEC (most TVs, fans)
 * - Sony
 * - Samsung
 * - LG
 * - RC5/RC6
 * - Panasonic
 * 
 * NOTES:
 * - Keep receiver away from sunlight
 * - Add 100uF capacitor near receiver if power unstable
 * - Most remotes use 38kHz carrier frequency
 * - Each button press sends unique code
 */
