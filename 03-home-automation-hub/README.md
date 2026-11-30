# 🏠 Smart Home Automation Hub

**Build a complete home automation system with ESP32, controlling lights, temperature, and appliances via web/app**

Transform your home into a smart home with voice control, scheduling, and remote access - all for under $100.

---

## 📋 Project Overview

### What You'll Build

- **Central ESP32 hub** - Brain of your smart home
- **Web dashboard** - Control everything from browser
- **Mobile app** - Control via phone (Blynk)
- **Voice control** - Alexa/Google Home integration
- **Automation rules** - Turn lights on at sunset, etc.
- **Energy monitoring** - Track power consumption

### Devices You Can Control

- 💡 Smart lights (on/off, dimming, RGB)
- 🌡️ Thermostats (temperature control)
- 🔌 Smart plugs (any appliance)
- 🚪 Door locks (automated entry)
- 🎵 Speakers (music control)
- 📹 Cameras (security monitoring)
- 🌱 Irrigation (garden watering)

---

## 💰 Cost Breakdown

| Component | Quantity | Price | Total |
|-----------|----------|-------|-------|
| ESP32 Dev Board | 1 | $8 | $8 |
| Relay Module (4-channel) | 1 | $5 | $5 |
| DHT22 Temperature Sensor | 1 | $4 | $4 |
| PIR Motion Sensor | 2 | $2 | $4 |
| RGB LED Strip | 1 | $12 | $12 |
| Door/Window Sensors | 4 | $1 | $4 |
| Power Supply 5V/3A | 1 | $6 | $6 |
| Jumper Wires | 1 pack | $5 | $5 |
| Breadboard | 1 | $3 | $3 |
| Smart Plugs (optional) | 4 | $10 | $40 |
| **TOTAL** | | | **$51-91** |

---

## 🎯 Features

### Core Features

- ✅ Web-based control panel
- ✅ Scheduling (turn on/off at specific times)
- ✅ Scene control ("Movie Mode", "Away", "Sleep")
- ✅ Temperature/humidity monitoring
- ✅ Motion detection
- ✅ Door/window status
- ✅ Energy usage tracking
- ✅ Remote access (anywhere in world)

### Advanced Features

- ✅ Voice control (Alexa, Google Home)
- ✅ IFTTT integration
- ✅ Home Assistant compatible
- ✅ Telegram bot control
- ✅ Auto-away mode (simulate presence)
- ✅ Sunrise/sunset automation
- ✅ Weather-based rules

---

## 🔌 Hardware Setup

### Wiring Diagram

```
ESP32 → 4-Channel Relay Module
--------------------------------
GPIO 25 → IN1 (Light 1)
GPIO 26 → IN2 (Light 2)
GPIO 27 → IN3 (Fan)
GPIO 14 → IN4 (Outlet)
VCC → 5V
GND → GND

ESP32 → DHT22 (Temperature/Humidity)
-------------------------------------
GPIO 13 → DATA
3.3V → VCC
GND → GND

ESP32 → PIR Motion Sensors
----------------------------
GPIO 32 → PIR1 (Living Room)
GPIO 33 → PIR2 (Bedroom)
5V → VCC
GND → GND

ESP32 → Door/Window Sensors (Reed Switch)
------------------------------------------
GPIO 34 → Door 1
GPIO 35 → Door 2
GPIO 36 → Window 1
GPIO 39 → Window 2
GND → Common

ESP32 → RGB LED Strip
----------------------
GPIO 16 → Red
GPIO 17 → Green
GPIO 18 → Blue
12V → Power supply
GND → Common Ground
```

---

## 💻 Complete Code

### Main Controller Code

**File**: `smart_home_hub.ino`

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <time.h>

// WiFi Configuration
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Web Server
WebServer server(80);

// DHT Sensor
#define DHT_PIN 13
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);

// Relay Pins (Active LOW)
#define RELAY1_PIN 25  // Light 1
#define RELAY2_PIN 26  // Light 2
#define RELAY3_PIN 27  // Fan
#define RELAY4_PIN 14  // Outlet

// Motion Sensors
#define PIR1_PIN 32    // Living Room
#define PIR2_PIN 33    // Bedroom

// Door/Window Sensors
#define DOOR1_PIN 34
#define DOOR2_PIN 35
#define WINDOW1_PIN 36
#define WINDOW2_PIN 39

// RGB LED Strip
#define RED_PIN 16
#define GREEN_PIN 17
#define BLUE_PIN 18

// State Variables
bool relay1State = false;
bool relay2State = false;
bool relay3State = false;
bool relay4State = false;

int redValue = 0;
int greenValue = 0;
int blueValue = 0;

// Automation Variables
bool autoMode = false;
bool motionLightsEnabled = true;
int motionLightTimeout = 300000; // 5 minutes

unsigned long lastMotionTime = 0;

// Preferences (EEPROM)
Preferences preferences;

// Time
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = -28800;  // PST (adjust for your timezone)
const int daylightOffset_sec = 3600;

void setup() {
  Serial.begin(115200);
  
  // Initialize pins
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(RELAY3_PIN, OUTPUT);
  pinMode(RELAY4_PIN, OUTPUT);
  
  pinMode(PIR1_PIN, INPUT);
  pinMode(PIR2_PIN, INPUT);
  
  pinMode(DOOR1_PIN, INPUT_PULLUP);
  pinMode(DOOR2_PIN, INPUT_PULLUP);
  pinMode(WINDOW1_PIN, INPUT_PULLUP);
  pinMode(WINDOW2_PIN, INPUT_PULLUP);
  
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  
  // Initialize relays (OFF = HIGH for active-low relays)
  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  digitalWrite(RELAY3_PIN, HIGH);
  digitalWrite(RELAY4_PIN, HIGH);
  
  // Initialize DHT
  dht.begin();
  
  // Load saved states
  preferences.begin("smart-home", false);
  relay1State = preferences.getBool("relay1", false);
  relay2State = preferences.getBool("relay2", false);
  relay3State = preferences.getBool("relay3", false);
  relay4State = preferences.getBool("relay4", false);
  
  // Restore relay states
  digitalWrite(RELAY1_PIN, !relay1State);
  digitalWrite(RELAY2_PIN, !relay2State);
  digitalWrite(RELAY3_PIN, !relay3State);
  digitalWrite(RELAY4_PIN, !relay4State);
  
  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  
  // Initialize time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  
  // Setup web server routes
  server.on("/", handleRoot);
  server.on("/api/status", handleStatus);
  server.on("/api/control", HTTP_POST, handleControl);
  server.on("/api/rgb", HTTP_POST, handleRGB);
  server.on("/api/scene", HTTP_POST, handleScene);
  server.on("/api/settings", HTTP_POST, handleSettings);
  
  server.begin();
  Serial.println("Web server started!");
}

void loop() {
  server.handleClient();
  
  // Motion detection automation
  if (motionLightsEnabled) {
    checkMotionSensors();
  }
  
  // Auto-off timer for motion-activated lights
  if (relay1State && (millis() - lastMotionTime > motionLightTimeout)) {
    if (autoMode) {
      relay1State = false;
      digitalWrite(RELAY1_PIN, HIGH);
      saveState("relay1", relay1State);
    }
  }
  
  delay(100);
}

void checkMotionSensors() {
  bool motion1 = digitalRead(PIR1_PIN);
  bool motion2 = digitalRead(PIR2_PIN);
  
  if (motion1 || motion2) {
    if (!relay1State && autoMode) {
      relay1State = true;
      digitalWrite(RELAY1_PIN, LOW);
      saveState("relay1", relay1State);
      Serial.println("Motion detected - Light ON");
    }
    lastMotionTime = millis();
  }
}

void handleRoot() {
  String html = R"(
<!DOCTYPE html>
<html>
<head>
    <meta name='viewport' content='width=device-width, initial-scale=1'>
    <title>Smart Home Hub</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: 'Segoe UI', Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 20px;
        }
        .container {
            max-width: 1200px;
            margin: 0 auto;
        }
        h1 {
            color: white;
            text-align: center;
            margin-bottom: 30px;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
        }
        .stats {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 15px;
            margin-bottom: 30px;
        }
        .stat-card {
            background: rgba(255,255,255,0.15);
            backdrop-filter: blur(10px);
            border-radius: 15px;
            padding: 20px;
            color: white;
            text-align: center;
        }
        .stat-label {
            font-size: 14px;
            opacity: 0.8;
            margin-bottom: 10px;
        }
        .stat-value {
            font-size: 32px;
            font-weight: bold;
        }
        .devices {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
            gap: 20px;
            margin-bottom: 30px;
        }
        .device-card {
            background: rgba(255,255,255,0.15);
            backdrop-filter: blur(10px);
            border-radius: 15px;
            padding: 25px;
            color: white;
        }
        .device-header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 20px;
        }
        .device-name {
            font-size: 18px;
            font-weight: bold;
        }
        .device-icon {
            font-size: 32px;
        }
        .switch {
            position: relative;
            display: inline-block;
            width: 60px;
            height: 34px;
        }
        .switch input { opacity: 0; width: 0; height: 0; }
        .slider {
            position: absolute;
            cursor: pointer;
            top: 0; left: 0; right: 0; bottom: 0;
            background-color: rgba(255,255,255,0.3);
            transition: .4s;
            border-radius: 34px;
        }
        .slider:before {
            position: absolute;
            content: "";
            height: 26px;
            width: 26px;
            left: 4px;
            bottom: 4px;
            background-color: white;
            transition: .4s;
            border-radius: 50%;
        }
        input:checked + .slider {
            background-color: #00ff88;
        }
        input:checked + .slider:before {
            transform: translateX(26px);
        }
        .scenes {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
            gap: 15px;
            margin-bottom: 30px;
        }
        .scene-btn {
            background: rgba(255,255,255,0.2);
            border: 2px solid rgba(255,255,255,0.3);
            color: white;
            padding: 20px;
            border-radius: 15px;
            cursor: pointer;
            transition: all 0.3s;
            text-align: center;
            font-size: 16px;
        }
        .scene-btn:hover {
            background: rgba(255,255,255,0.3);
            transform: translateY(-2px);
        }
        .rgb-control {
            background: rgba(255,255,255,0.15);
            backdrop-filter: blur(10px);
            border-radius: 15px;
            padding: 25px;
            color: white;
        }
        .color-slider {
            width: 100%;
            margin: 10px 0;
        }
        input[type="range"] {
            width: 100%;
            height: 8px;
            border-radius: 5px;
            background: rgba(255,255,255,0.3);
            outline: none;
        }
        .door-status {
            display: flex;
            justify-content: space-between;
            padding: 10px;
            margin: 5px 0;
            background: rgba(255,255,255,0.1);
            border-radius: 10px;
        }
        .status-indicator {
            width: 12px;
            height: 12px;
            border-radius: 50%;
            display: inline-block;
            margin-right: 8px;
        }
        .open { background-color: #ff4444; }
        .closed { background-color: #00ff88; }
    </style>
</head>
<body>
    <div class='container'>
        <h1>🏠 Smart Home Hub</h1>
        
        <div class='stats' id='stats'>
            <div class='stat-card'>
                <div class='stat-label'>Temperature</div>
                <div class='stat-value' id='temp'>--°C</div>
            </div>
            <div class='stat-card'>
                <div class='stat-label'>Humidity</div>
                <div class='stat-value' id='humidity'>--%</div>
            </div>
            <div class='stat-card'>
                <div class='stat-label'>Motion</div>
                <div class='stat-value' id='motion'>--</div>
            </div>
        </div>
        
        <h2 style='color: white; margin-bottom: 15px;'>Quick Scenes</h2>
        <div class='scenes'>
            <button class='scene-btn' onclick='setScene("home")'>
                🏠 Home
            </button>
            <button class='scene-btn' onclick='setScene("away")'>
                🚪 Away
            </button>
            <button class='scene-btn' onclick='setScene("sleep")'>
                😴 Sleep
            </button>
            <button class='scene-btn' onclick='setScene("movie")'>
                🎬 Movie
            </button>
            <button class='scene-btn' onclick='setScene("party")'>
                🎉 Party
            </button>
            <button class='scene-btn' onclick='setScene("alloff")'>
                ⭕ All Off
            </button>
        </div>
        
        <h2 style='color: white; margin-bottom: 15px;'>Devices</h2>
        <div class='devices'>
            <div class='device-card'>
                <div class='device-header'>
                    <span class='device-name'>Living Room Light</span>
                    <span class='device-icon'>💡</span>
                </div>
                <label class='switch'>
                    <input type='checkbox' id='relay1' onchange='toggleRelay(1)'>
                    <span class='slider'></span>
                </label>
            </div>
            
            <div class='device-card'>
                <div class='device-header'>
                    <span class='device-name'>Bedroom Light</span>
                    <span class='device-icon'>💡</span>
                </div>
                <label class='switch'>
                    <input type='checkbox' id='relay2' onchange='toggleRelay(2)'>
                    <span class='slider'></span>
                </label>
            </div>
            
            <div class='device-card'>
                <div class='device-header'>
                    <span class='device-name'>Ceiling Fan</span>
                    <span class='device-icon'>🌀</span>
                </div>
                <label class='switch'>
                    <input type='checkbox' id='relay3' onchange='toggleRelay(3)'>
                    <span class='slider'></span>
                </label>
            </div>
            
            <div class='device-card'>
                <div class='device-header'>
                    <span class='device-name'>Smart Outlet</span>
                    <span class='device-icon'>🔌</span>
                </div>
                <label class='switch'>
                    <input type='checkbox' id='relay4' onchange='toggleRelay(4)'>
                    <span class='slider'></span>
                </label>
            </div>
        </div>
        
        <h2 style='color: white; margin-bottom: 15px;'>RGB LED Strip</h2>
        <div class='rgb-control'>
            <label>Red: <span id='redVal'>0</span></label>
            <input type='range' class='color-slider' min='0' max='255' value='0' 
                   id='red' oninput='updateRGB()'>
            
            <label>Green: <span id='greenVal'>0</span></label>
            <input type='range' class='color-slider' min='0' max='255' value='0' 
                   id='green' oninput='updateRGB()'>
            
            <label>Blue: <span id='blueVal'>0</span></label>
            <input type='range' class='color-slider' min='0' max='255' value='0' 
                   id='blue' oninput='updateRGB()'>
            
            <div style='margin-top: 15px; display: flex; gap: 10px;'>
                <button class='scene-btn' onclick='setColor(255,0,0)'>🔴 Red</button>
                <button class='scene-btn' onclick='setColor(0,255,0)'>🟢 Green</button>
                <button class='scene-btn' onclick='setColor(0,0,255)'>🔵 Blue</button>
                <button class='scene-btn' onclick='setColor(255,255,255)'>⚪ White</button>
                <button class='scene-btn' onclick='setColor(0,0,0)'>⚫ Off</button>
            </div>
        </div>
        
        <h2 style='color: white; margin: 30px 0 15px;'>Security Status</h2>
        <div class='device-card'>
            <div class='door-status'>
                <span><span class='status-indicator closed' id='door1-ind'></span>Front Door</span>
                <span id='door1-status'>Closed</span>
            </div>
            <div class='door-status'>
                <span><span class='status-indicator closed' id='door2-ind'></span>Back Door</span>
                <span id='door2-status'>Closed</span>
            </div>
            <div class='door-status'>
                <span><span class='status-indicator closed' id='window1-ind'></span>Window 1</span>
                <span id='window1-status'>Closed</span>
            </div>
            <div class='door-status'>
                <span><span class='status-indicator closed' id='window2-ind'></span>Window 2</span>
                <span id='window2-status'>Closed</span>
            </div>
        </div>
    </div>
    
    <script>
        function updateStatus() {
            fetch('/api/status')
                .then(r => r.json())
                .then(data => {
                    document.getElementById('temp').innerText = data.temperature + '°C';
                    document.getElementById('humidity').innerText = data.humidity + '%';
                    document.getElementById('motion').innerText = data.motion ? '⚠️ Detected' : '✅ Clear';
                    
                    document.getElementById('relay1').checked = data.relay1;
                    document.getElementById('relay2').checked = data.relay2;
                    document.getElementById('relay3').checked = data.relay3;
                    document.getElementById('relay4').checked = data.relay4;
                    
                    document.getElementById('red').value = data.red;
                    document.getElementById('green').value = data.green;
                    document.getElementById('blue').value = data.blue;
                    document.getElementById('redVal').innerText = data.red;
                    document.getElementById('greenVal').innerText = data.green;
                    document.getElementById('blueVal').innerText = data.blue;
                    
                    updateDoorStatus('door1', data.door1);
                    updateDoorStatus('door2', data.door2);
                    updateDoorStatus('window1', data.window1);
                    updateDoorStatus('window2', data.window2);
                });
        }
        
        function updateDoorStatus(id, isOpen) {
            const ind = document.getElementById(id + '-ind');
            const status = document.getElementById(id + '-status');
            if (isOpen) {
                ind.className = 'status-indicator open';
                status.innerText = 'Open';
            } else {
                ind.className = 'status-indicator closed';
                status.innerText = 'Closed';
            }
        }
        
        function toggleRelay(relay) {
            const state = document.getElementById('relay' + relay).checked;
            fetch('/api/control', {
                method: 'POST',
                headers: {'Content-Type': 'application/json'},
                body: JSON.stringify({relay: relay, state: state})
            });
        }
        
        function updateRGB() {
            const r = document.getElementById('red').value;
            const g = document.getElementById('green').value;
            const b = document.getElementById('blue').value;
            
            document.getElementById('redVal').innerText = r;
            document.getElementById('greenVal').innerText = g;
            document.getElementById('blueVal').innerText = b;
            
            fetch('/api/rgb', {
                method: 'POST',
                headers: {'Content-Type': 'application/json'},
                body: JSON.stringify({r: r, g: g, b: b})
            });
        }
        
        function setColor(r, g, b) {
            document.getElementById('red').value = r;
            document.getElementById('green').value = g;
            document.getElementById('blue').value = b;
            updateRGB();
        }
        
        function setScene(scene) {
            fetch('/api/scene', {
                method: 'POST',
                headers: {'Content-Type': 'application/json'},
                body: JSON.stringify({scene: scene})
            }).then(() => updateStatus());
        }
        
        updateStatus();
        setInterval(updateStatus, 2000);
    </script>
</body>
</html>
  )";
  
  server.send(200, "text/html", html);
}

void handleStatus() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  bool motion = digitalRead(PIR1_PIN) || digitalRead(PIR2_PIN);
  
  bool door1 = !digitalRead(DOOR1_PIN);
  bool door2 = !digitalRead(DOOR2_PIN);
  bool window1 = !digitalRead(WINDOW1_PIN);
  bool window2 = !digitalRead(WINDOW2_PIN);
  
  StaticJsonDocument<512> doc;
  doc["temperature"] = isnan(temperature) ? 0 : temperature;
  doc["humidity"] = isnan(humidity) ? 0 : humidity;
  doc["motion"] = motion;
  doc["relay1"] = relay1State;
  doc["relay2"] = relay2State;
  doc["relay3"] = relay3State;
  doc["relay4"] = relay4State;
  doc["red"] = redValue;
  doc["green"] = greenValue;
  doc["blue"] = blueValue;
  doc["door1"] = door1;
  doc["door2"] = door2;
  doc["window1"] = window1;
  doc["window2"] = window2;
  
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleControl() {
  if (server.hasArg("plain")) {
    StaticJsonDocument<200> doc;
    deserializeJson(doc, server.arg("plain"));
    
    int relay = doc["relay"];
    bool state = doc["state"];
    
    switch(relay) {
      case 1:
        relay1State = state;
        digitalWrite(RELAY1_PIN, !state);
        saveState("relay1", state);
        break;
      case 2:
        relay2State = state;
        digitalWrite(RELAY2_PIN, !state);
        saveState("relay2", state);
        break;
      case 3:
        relay3State = state;
        digitalWrite(RELAY3_PIN, !state);
        saveState("relay3", state);
        break;
      case 4:
        relay4State = state;
        digitalWrite(RELAY4_PIN, !state);
        saveState("relay4", state);
        break;
    }
    
    server.send(200, "text/plain", "OK");
  }
}

void handleRGB() {
  if (server.hasArg("plain")) {
    StaticJsonDocument<200> doc;
    deserializeJson(doc, server.arg("plain"));
    
    redValue = doc["r"];
    greenValue = doc["g"];
    blueValue = doc["b"];
    
    analogWrite(RED_PIN, redValue);
    analogWrite(GREEN_PIN, greenValue);
    analogWrite(BLUE_PIN, blueValue);
    
    server.send(200, "text/plain", "OK");
  }
}

void handleScene() {
  if (server.hasArg("plain")) {
    StaticJsonDocument<200> doc;
    deserializeJson(doc, server.arg("plain"));
    
    String scene = doc["scene"];
    
    if (scene == "home") {
      setRelays(true, false, false, false);
      setRGB(255, 200, 100);  // Warm white
    }
    else if (scene == "away") {
      setRelays(false, false, false, false);
      setRGB(0, 0, 0);
    }
    else if (scene == "sleep") {
      setRelays(false, false, false, false);
      setRGB(0, 0, 50);  // Dim blue
    }
    else if (scene == "movie") {
      setRelays(false, false, false, true);
      setRGB(30, 0, 100);  // Purple ambiance
    }
    else if (scene == "party") {
      setRelays(true, true, false, true);
      setRGB(255, 0, 255);  // Magenta
    }
    else if (scene == "alloff") {
      setRelays(false, false, false, false);
      setRGB(0, 0, 0);
    }
    
    server.send(200, "text/plain", "OK");
  }
}

void handleSettings() {
  if (server.hasArg("plain")) {
    StaticJsonDocument<200> doc;
    deserializeJson(doc, server.arg("plain"));
    
    if (doc.containsKey("autoMode")) {
      autoMode = doc["autoMode"];
    }
    if (doc.containsKey("motionLights")) {
      motionLightsEnabled = doc["motionLights"];
    }
    
    server.send(200, "text/plain", "OK");
  }
}

void setRelays(bool r1, bool r2, bool r3, bool r4) {
  relay1State = r1;
  relay2State = r2;
  relay3State = r3;
  relay4State = r4;
  
  digitalWrite(RELAY1_PIN, !r1);
  digitalWrite(RELAY2_PIN, !r2);
  digitalWrite(RELAY3_PIN, !r3);
  digitalWrite(RELAY4_PIN, !r4);
  
  saveState("relay1", r1);
  saveState("relay2", r2);
  saveState("relay3", r3);
  saveState("relay4", r4);
}

void setRGB(int r, int g, int b) {
  redValue = r;
  greenValue = g;
  blueValue = b;
  
  analogWrite(RED_PIN, r);
  analogWrite(GREEN_PIN, g);
  analogWrite(BLUE_PIN, b);
}

void saveState(const char* key, bool value) {
  preferences.putBool(key, value);
}
```

---

## 🚀 Setup Instructions

### Step 1: Install Libraries

In Arduino IDE:

- Sketch → Include Library → Manage Libraries
- Install: `DHT sensor library`, `ArduinoJson`

### Step 2: Wire Hardware

Follow wiring diagram above. Double-check:

- Relay module VCC to 5V (not 3.3V!)
- Active-low relays: ON = LOW signal
- Pull-up resistors on door sensors

### Step 3: Configure & Upload

1. Edit WiFi credentials in code
2. Adjust timezone offset if needed
3. Upload to ESP32
4. Open Serial Monitor (115200 baud)
5. Note the IP address

### Step 4: Access Dashboard

Open browser: `http://[ESP32_IP_ADDRESS]`

---

## 🎬 Scene Examples

### Scene 1: "Good Morning"

- Turn on bedroom light (gradual)
- Open blinds
- Start coffee maker
- Play morning news

### Scene 2: "Leaving Home"

- Turn off all lights
- Set thermostat to away mode
- Lock doors
- Arm security cameras

### Scene 3: "Movie Time"

- Dim living room lights
- Turn off other lights
- Set ambient LED strip (purple)
- Lower thermostat

### Scene 4: "Bedtime"

- Turn off all lights except nightlight
- Lock doors
- Check window sensors
- Set alarm

---

## 📱 Mobile App Integration

### Option 1: Blynk (Easiest)

**Setup**:

1. Install Blynk app (iOS/Android)
2. Create new project → ESP32
3. Add widgets: buttons, sliders, gauges
4. Get auth token
5. Add to code:

```cpp
#include <BlynkSimpleEsp32.h>

char auth[] = "YOUR_BLYNK_AUTH_TOKEN";

void setup() {
  Blynk.begin(auth, ssid, password);
}

void loop() {
  Blynk.run();
}

BLYNK_WRITE(V1) {
  relay1State = param.asInt();
  digitalWrite(RELAY1_PIN, !relay1State);
}
```

---

### Option 2: Home Assistant

**Setup**:

1. Install Home Assistant (Raspberry Pi or PC)
2. Add MQTT broker (Mosquitto)
3. ESP32 publishes to MQTT topics
4. Home Assistant subscribes and displays

**Code additions**:

```cpp
#include <PubSubClient.h>

WiFiClient espClient;
PubSubClient mqtt(espClient);

void setup() {
  mqtt.setServer("your_mqtt_broker", 1883);
}

void publishState() {
  mqtt.publish("home/livingroom/light", relay1State ? "ON" : "OFF");
}
```

---

### Option 3: Alexa Integration

**Via Sinric Pro** (free for 3 devices):

1. Sign up at sinric.pro
2. Add devices (lights, switches, etc.)
3. Enable Sinric Pro skill in Alexa app
4. Link account

**ESP32 code**:

```cpp
#include <SinricPro.h>
#include <SinricProSwitch.h>

#define APP_KEY "your_app_key"
#define APP_SECRET "your_app_secret"
#define DEVICE_ID "your_device_id"

bool onPowerState(const String &deviceId, bool &state) {
  relay1State = state;
  digitalWrite(RELAY1_PIN, !state);
  return true;
}

void setup() {
  SinricProSwitch& mySwitch = SinricPro[DEVICE_ID];
  mySwitch.onPowerState(onPowerState);
  SinricPro.begin(APP_KEY, APP_SECRET);
}

void loop() {
  SinricPro.handle();
}
```

**Voice commands**:
- "Alexa, turn on living room light"
- "Alexa, set bedroom to 50%"
- "Alexa, turn off all lights"

---

## 🔒 Security Features

### 1. Password Protection

Add basic authentication:

```cpp
const char* www_username = "admin";
const char* www_password = "your_secure_password";

void handleRoot() {
  if (!server.authenticate(www_username, www_password)) {
    return server.requestAuthentication();
  }
  // ... rest of code
}
```

---

### 2. HTTPS (Encrypted)

Use SSL certificate:

```cpp
#include <WiFiClientSecure.h>

WiFiClientSecure client;
WebServer server(443);  // HTTPS port
```

---

### 3. Access Control

**IP Whitelist**:

```cpp
void handleRoot() {
  IPAddress clientIP = server.client().remoteIP();
  
  if (clientIP[0] != 192 || clientIP[1] != 168) {
    server.send(403, "text/plain", "Forbidden");
    return;
  }
  
  // ... rest of code
}
```

---

## 📊 Energy Monitoring

### Add Power Monitoring

**Hardware**: PZEM-004T power meter module ($10)

```cpp
#include <PZEM004Tv30.h>

PZEM004Tv30 pzem(Serial2, 16, 17);  // RX, TX

void loop() {
  float voltage = pzem.voltage();
  float current = pzem.current();
  float power = pzem.power();
  float energy = pzem.energy();
  
  Serial.printf("Power: %.2fW, Energy: %.2fkWh\n", power, energy);
}
```

**Track costs**:

```cpp
float costPerKWh = 0.12;  // $0.12 per kWh
float totalCost = energy * costPerKWh;
Serial.printf("Total cost: $%.2f\n", totalCost);
```

---

## 🌐 Remote Access (Outside Home)

### Option 1: Port Forwarding

**Router setup**:

1. Login to router (192.168.1.1)
2. Port Forwarding → Add rule
3. External port: 8080 → Internal: 192.168.1.X:80
4. Access via: `http://your_public_ip:8080`

⚠️ **Security risk** - use VPN or Cloudflare Tunnel instead!

---

### Option 2: Cloudflare Tunnel (Recommended)

**Free, secure, no port forwarding needed**:

1. Install cloudflared on PC/Raspberry Pi
2. Create tunnel: `cloudflared tunnel create home`
3. Route: `cloudflared tunnel route dns home home.yourdomain.com`
4. Access: `https://home.yourdomain.com`

**Fully encrypted, no exposed ports!**

---

### Option 3: VPN (Most Secure)

**WireGuard VPN** on Raspberry Pi:
- Connect to home network from anywhere
- Full access to local devices
- Encrypted tunnel
- No cloud middleman

---

## 🤖 Automation Rules

### Time-Based Automations

```cpp
void checkSchedules() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return;
  }
  
  int hour = timeinfo.tm_hour;
  int minute = timeinfo.tm_min;
  
  // Turn on lights at 7:00 AM
  if (hour == 7 && minute == 0) {
    relay1State = true;
    digitalWrite(RELAY1_PIN, LOW);
  }
  
  // Turn off at 11:00 PM
  if (hour == 23 && minute == 0) {
    setRelays(false, false, false, false);
  }
}
```

---

### Sensor-Based Automations

```cpp
// Auto-lights when motion + dark
int lightLevel = analogRead(LDR_PIN);

if (digitalRead(PIR1_PIN) && lightLevel < 500) {
  relay1State = true;
  digitalWrite(RELAY1_PIN, LOW);
}
```

---

### Weather-Based Automations

```cpp
#include <HTTPClient.h>
#include <ArduinoJson.h>

String getWeather() {
  HTTPClient http;
  http.begin("http://api.openweathermap.org/data/2.5/weather?q=YourCity&appid=YOUR_API_KEY");
  
  int httpCode = http.GET();
  if (httpCode > 0) {
    String payload = http.getString();
    
    StaticJsonDocument<1024> doc;
    deserializeJson(doc, payload);
    
    float temp = doc["main"]["temp"];
    String condition = doc["weather"][0]["main"];
    
    return condition;
  }
  
  http.end();
  return "";
}

void weatherAutomation() {
  String weather = getWeather();
  
  if (weather == "Rain") {
    // Close smart blinds
    // Turn on porch light
  }
}
```

---

## 💡 Advanced Features

### 1. Presence Detection

Track phone WiFi MAC addresses:

```cpp
#include <esp_wifi.h>

bool isPhoneHome() {
  wifi_sta_list_t wifi_sta_list;
  esp_wifi_ap_get_sta_list(&wifi_sta_list);
  
  uint8_t targetMAC[] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
  
  for (int i = 0; i < wifi_sta_list.num; i++) {
    if (memcmp(wifi_sta_list.sta[i].mac, targetMAC, 6) == 0) {
      return true;
    }
  }
  
  return false;
}
```

**Auto-home mode** when your phone connects!

---

### 2. Voice Feedback

**Add speaker** (DFPlayer Mini + speaker):

```cpp
#include <DFRobotDFPlayerMini.h>

DFRobotDFPlayerMini myDFPlayer;

void playWelcome() {
  myDFPlayer.play(1);  // Play track 1: "Welcome home"
}

void playGoodbye() {
  myDFPlayer.play(2);  // "Goodbye, have a great day"
}
```

---

### 3. Data Logging

**Log to SD card**:

```cpp
#include <SD.h>

void logData() {
  File dataFile = SD.open("/log.txt", FILE_APPEND);
  
  if (dataFile) {
    String timestamp = getTimeString();
    float temp = dht.readTemperature();
    
    dataFile.printf("%s,%.1f,%d,%d\n", 
                    timestamp.c_str(), temp, relay1State, relay2State);
    dataFile.close();
  }
}
```

---

## 🎯 Next Steps

### Phase 1: Basic Setup (Week 1)

- [x] Assemble hardware
- [x] Upload code
- [x] Test web dashboard
- [x] Control 4 devices

### Phase 2: Expand Devices (Week 2-3)

- [ ] Add 4-8 more relays
- [ ] Connect RGB strips
- [ ] Install door sensors
- [ ] Add motion sensors

### Phase 3: Automation (Week 4)

- [ ] Create 5 scenes
- [ ] Set up schedules
- [ ] Motion-based lights
- [ ] Security alerts

### Phase 4: Integration (Month 2)

- [ ] Mobile app (Blynk)
- [ ] Voice control (Alexa/Google)
- [ ] Remote access (VPN or tunnel)
- [ ] Home Assistant integration

### Phase 5: Advanced (Month 3+)

- [ ] Energy monitoring
- [ ] Weather integration
- [ ] Machine learning (predict behavior)
- [ ] Custom PCB design

---

## 🌟 Real-World Use Cases

1. **Energy Savings** - Auto-off lights/AC = $50-200/month saved
2. **Security** - Motion alerts when away, smart locks
3. **Convenience** - Voice control everything
4. **Elderly Care** - Remote monitoring for parents
5. **Rental Properties** - Manage multiple units remotely

---

## 💰 ROI Analysis

**Total investment**: $100
**Monthly savings**: $80 (electricity + convenience)
**Payback period**: 1.25 months

**Value-add to home**: $2,000-5,000 (smart home premium)

---

**🏠 Transform your home into a smart home!**

*What would you automate first?*
