/**
 * Fingerprint Sensor Authentication
 * R307/AS608 optical fingerprint scanner
 * Secure access control system
 */

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
  #include <Preferences.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
  #include <EEPROM.h>
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Fingerprint sensor (UART)
#define FP_RX 16
#define FP_TX 17

// Access control
#define RELAY_PIN 25        // Door lock/relay
#define GREEN_LED 26        // Access granted
#define RED_LED 27          // Access denied
#define BUZZER_PIN 14

// Security settings
#define MAX_USERS 127       // R307 can store 127 fingerprints
#define LOCK_DURATION 5000  // ms to unlock door

// ============ GLOBALS ============
AsyncWebServer server(80);
HardwareSerial fpSerial(1);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fpSerial);

#ifdef ESP32
  Preferences prefs;
#endif

struct User {
  uint8_t id;
  char name[32];
  bool active;
  unsigned long lastAccess;
  uint16_t accessCount;
};

User users[MAX_USERS];
int userCount = 0;

bool enrollMode = false;
uint8_t enrollID = 0;
String enrollName = "";

// Access log
#define LOG_SIZE 50
struct AccessLog {
  uint8_t userID;
  unsigned long timestamp;
  bool granted;
};
AccessLog accessLog[LOG_SIZE];
int logIndex = 0;

// ============ FINGERPRINT FUNCTIONS ============
bool initFingerprint() {
  fpSerial.begin(57600, SERIAL_8N1, FP_RX, FP_TX);
  
  if (finger.verifyPassword()) {
    Serial.println("✅ Fingerprint sensor found");
    
    finger.getTemplateCount();
    Serial.printf("   Stored fingerprints: %d\n", finger.templateCount);
    
    return true;
  }
  
  Serial.println("❌ Fingerprint sensor not found!");
  return false;
}

int getFingerprintID() {
  uint8_t p = finger.getImage();
  
  if (p != FINGERPRINT_OK) {
    return -1;
  }
  
  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) {
    return -1;
  }
  
  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
    Serial.printf("✓ Found ID #%d (confidence: %d)\n", 
                  finger.fingerID, finger.confidence);
    return finger.fingerID;
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("✗ Fingerprint not found");
    return -2;
  }
  
  return -1;
}

bool enrollFingerprint(uint8_t id) {
  int p = -1;
  
  Serial.printf("⏳ Enrolling ID #%d\n", id);
  Serial.println("   Place finger on sensor...");
  
  // Wait for finger
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    delay(50);
  }
  
  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    Serial.println("❌ Error converting image");
    return false;
  }
  
  Serial.println("   Remove finger...");
  delay(2000);
  
  while (finger.getImage() != FINGERPRINT_NOFINGER) {
    delay(50);
  }
  
  Serial.println("   Place same finger again...");
  p = -1;
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    delay(50);
  }
  
  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) {
    Serial.println("❌ Error converting image");
    return false;
  }
  
  // Create model
  p = finger.createModel();
  if (p != FINGERPRINT_OK) {
    Serial.println("❌ Fingerprints don't match");
    return false;
  }
  
  // Store model
  p = finger.storeModel(id);
  if (p == FINGERPRINT_OK) {
    Serial.printf("✅ Fingerprint stored as ID #%d\n", id);
    return true;
  }
  
  Serial.println("❌ Error storing fingerprint");
  return false;
}

bool deleteFingerprint(uint8_t id) {
  uint8_t p = finger.deleteModel(id);
  
  if (p == FINGERPRINT_OK) {
    Serial.printf("🗑️  Deleted ID #%d\n", id);
    return true;
  }
  
  Serial.printf("❌ Error deleting ID #%d\n", id);
  return false;
}

void emptyDatabase() {
  finger.emptyDatabase();
  Serial.println("🗑️  Database cleared");
}

// ============ USER MANAGEMENT ============
void addUser(uint8_t id, const char* name) {
  users[id].id = id;
  strncpy(users[id].name, name, 31);
  users[id].active = true;
  users[id].lastAccess = 0;
  users[id].accessCount = 0;
  
  if (id >= userCount) {
    userCount = id + 1;
  }
  
  Serial.printf("👤 User added: %s (ID: %d)\n", name, id);
}

void removeUser(uint8_t id) {
  users[id].active = false;
  deleteFingerprint(id);
  Serial.printf("👤 User removed: ID %d\n", id);
}

// ============ ACCESS CONTROL ============
void grantAccess(uint8_t userID) {
  Serial.printf("✅ ACCESS GRANTED: %s\n", users[userID].name);
  
  // Update user stats
  users[userID].lastAccess = millis();
  users[userID].accessCount++;
  
  // Log access
  accessLog[logIndex].userID = userID;
  accessLog[logIndex].timestamp = millis();
  accessLog[logIndex].granted = true;
  logIndex = (logIndex + 1) % LOG_SIZE;
  
  // Visual/audio feedback
  digitalWrite(GREEN_LED, HIGH);
  tone(BUZZER_PIN, 2000, 200);
  
  // Unlock door
  digitalWrite(RELAY_PIN, HIGH);
  delay(LOCK_DURATION);
  digitalWrite(RELAY_PIN, LOW);
  
  digitalWrite(GREEN_LED, LOW);
}

void denyAccess() {
  Serial.println("❌ ACCESS DENIED: Unknown fingerprint");
  
  // Log failed attempt
  accessLog[logIndex].userID = 255;
  accessLog[logIndex].timestamp = millis();
  accessLog[logIndex].granted = false;
  logIndex = (logIndex + 1) % LOG_SIZE;
  
  // Visual/audio feedback
  for (int i = 0; i < 3; i++) {
    digitalWrite(RED_LED, HIGH);
    tone(BUZZER_PIN, 500, 200);
    delay(300);
    digitalWrite(RED_LED, LOW);
    delay(200);
  }
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Fingerprint Access</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 800px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .status { padding: 20px; background: #27ae60; border-radius: 10px; text-align: center; font-size: 1.2em; font-weight: bold; margin-bottom: 20px; }
    .status.denied { background: #e74c3c; }
    .user-list { display: grid; gap: 10px; }
    .user-item { background: #0f0f1a; padding: 15px; border-radius: 10px; display: flex; justify-content: space-between; align-items: center; }
    .user-info { flex: 1; }
    .user-name { font-weight: bold; font-size: 1.1em; }
    .user-stats { font-size: 0.8em; color: #666; margin-top: 5px; }
    button { padding: 10px 20px; border: none; border-radius: 8px; cursor: pointer; font-size: 1em; }
    .btn-enroll { background: #3498db; color: white; }
    .btn-delete { background: #e74c3c; color: white; margin-left: 10px; }
    .btn-clear { background: #e67e22; color: white; }
    .enroll-form { background: #2c3e50; padding: 20px; border-radius: 10px; margin-bottom: 20px; }
    .enroll-form input { width: 100%; padding: 12px; border: none; border-radius: 8px; background: #0f0f1a; color: white; margin: 10px 0; }
    .log-entry { background: #0f0f1a; padding: 10px; border-radius: 8px; margin-bottom: 8px; font-size: 0.9em; }
    .log-granted { border-left: 4px solid #27ae60; }
    .log-denied { border-left: 4px solid #e74c3c; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🔒 Fingerprint Access Control</h1>
  </div>
  <div class="container">
    <div id="status" class="status" style="display:none"></div>
    
    <div class="card">
      <h2 style="margin-bottom:15px">👥 Registered Users (<span id="userCount">0</span>)</h2>
      <button class="btn-enroll" onclick="toggleEnroll()">➕ Enroll New User</button>
      <button class="btn-clear" onclick="clearAll()">🗑️ Clear All</button>
      
      <div id="enrollForm" class="enroll-form" style="display:none; margin-top:20px">
        <h3>Enroll New Fingerprint</h3>
        <input type="text" id="userName" placeholder="User name">
        <input type="number" id="userId" placeholder="ID (1-127)" min="1" max="127">
        <button class="btn-enroll" onclick="startEnroll()">Start Enrollment</button>
      </div>
      
      <div class="user-list" id="users" style="margin-top:20px"></div>
    </div>
    
    <div class="card">
      <h2 style="margin-bottom:15px">📋 Access Log</h2>
      <div id="log"></div>
    </div>
  </div>
  
  <script>
    function toggleEnroll() {
      const form = document.getElementById('enrollForm');
      form.style.display = form.style.display === 'none' ? 'block' : 'none';
    }
    
    function startEnroll() {
      const name = document.getElementById('userName').value;
      const id = document.getElementById('userId').value;
      
      if (!name || !id) {
        alert('Enter name and ID');
        return;
      }
      
      fetch('/api/enroll?id=' + id + '&name=' + encodeURIComponent(name))
        .then(r => r.text())
        .then(() => {
          document.getElementById('status').textContent = 'Place finger on sensor...';
          document.getElementById('status').style.display = 'block';
          toggleEnroll();
        });
    }
    
    function deleteUser(id) {
      if (confirm('Delete user ID ' + id + '?')) {
        fetch('/api/delete?id=' + id).then(() => update());
      }
    }
    
    function clearAll() {
      if (confirm('Delete ALL fingerprints?')) {
        fetch('/api/clear').then(() => update());
      }
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('userCount').textContent = d.users.length;
          
          const usersList = document.getElementById('users');
          if (d.users.length === 0) {
            usersList.innerHTML = '<div style="text-align:center;color:#666;padding:20px">No users enrolled</div>';
          } else {
            usersList.innerHTML = d.users.map(u => `
              <div class="user-item">
                <div class="user-info">
                  <div class="user-name">👤 ${u.name} (ID: ${u.id})</div>
                  <div class="user-stats">Accesses: ${u.count} | Last: ${u.lastAccess}</div>
                </div>
                <button class="btn-delete" onclick="deleteUser(${u.id})">Delete</button>
              </div>
            `).join('');
          }
          
          const logList = document.getElementById('log');
          logList.innerHTML = d.log.map(l => `
            <div class="log-entry log-${l.granted ? 'granted' : 'denied'}">
              ${l.granted ? '✅' : '❌'} ${l.name || 'Unknown'} - ${l.time}
            </div>
          `).join('');
        });
    }
    
    setInterval(update, 2000);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔒 Fingerprint Access Control");
  Serial.println("==============================\n");
  
  // Initialize pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  digitalWrite(RELAY_PIN, LOW);
  
  // Initialize fingerprint sensor
  if (!initFingerprint()) {
    Serial.println("❌ System halted - check sensor");
    while (1) {
      digitalWrite(RED_LED, HIGH);
      delay(500);
      digitalWrite(RED_LED, LOW);
      delay(500);
    }
  }
  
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
    JsonDocument doc;
    
    JsonArray usersArr = doc["users"].to<JsonArray>();
    for (int i = 0; i < userCount; i++) {
      if (users[i].active) {
        JsonObject u = usersArr.add<JsonObject>();
        u["id"] = users[i].id;
        u["name"] = users[i].name;
        u["count"] = users[i].accessCount;
        u["lastAccess"] = users[i].lastAccess > 0 ? 
          String((millis() - users[i].lastAccess) / 1000) + "s ago" : "Never";
      }
    }
    
    JsonArray logArr = doc["log"].to<JsonArray>();
    for (int i = 0; i < LOG_SIZE; i++) {
      int idx = (logIndex - i - 1 + LOG_SIZE) % LOG_SIZE;
      if (accessLog[idx].timestamp > 0) {
        JsonObject l = logArr.add<JsonObject>();
        l["granted"] = accessLog[idx].granted;
        l["name"] = accessLog[idx].granted ? users[accessLog[idx].userID].name : "Unknown";
        l["time"] = String((millis() - accessLog[idx].timestamp) / 1000) + "s ago";
      }
    }
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  server.on("/api/enroll", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("id") && request->hasParam("name")) {
      enrollID = request->getParam("id")->value().toInt();
      enrollName = request->getParam("name")->value();
      enrollMode = true;
      request->send(200, "text/plain", "OK");
    } else {
      request->send(400, "text/plain", "Missing parameters");
    }
  });
  
  server.on("/api/delete", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("id")) {
      uint8_t id = request->getParam("id")->value().toInt();
      removeUser(id);
      request->send(200, "text/plain", "OK");
    } else {
      request->send(400, "text/plain", "Missing ID");
    }
  });
  
  server.on("/api/clear", HTTP_GET, [](AsyncWebServerRequest *request){
    emptyDatabase();
    userCount = 0;
    request->send(200, "text/plain", "OK");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n🔒 System ready - waiting for fingerprint\n");
}

// ============ LOOP ============
void loop() {
  // Enroll mode
  if (enrollMode) {
    if (enrollFingerprint(enrollID)) {
      addUser(enrollID, enrollName.c_str());
    }
    enrollMode = false;
    enrollName = "";
    return;
  }
  
  // Normal operation - check for fingerprint
  int id = getFingerprintID();
  
  if (id >= 0) {
    if (users[id].active) {
      grantAccess(id);
    } else {
      denyAccess();
    }
    delay(2000);  // Prevent repeated reads
  } else if (id == -2) {
    denyAccess();
    delay(2000);
  }
  
  delay(50);
}

/*
 * WIRING:
 *   R307/AS608   ESP32
 *   ---------    -----
 *   VCC (Red) ── 3.3V or 5V
 *   GND (Blk) ── GND
 *   TX (Yel)  ── GPIO16 (RX)
 *   RX (Grn)  ── GPIO17 (TX)
 *   WAKE      ── (not used)
 *   
 *   Relay     ── GPIO25
 *   Green LED ── GPIO26
 *   Red LED   ── GPIO27
 *   Buzzer    ── GPIO14
 * 
 * SENSOR SPECS (R307):
 * - Optical fingerprint sensor
 * - 500 DPI resolution
 * - Stores up to 127 fingerprints
 * - False Acceptance Rate: <0.001%
 * - False Reject Rate: <1%
 * - Response time: <0.5s
 * - UART interface (9600-115200 baud)
 * 
 * SECURITY FEATURES:
 * - Each fingerprint stored as template (not image)
 * - Templates cannot be reverse-engineered
 * - On-chip flash storage
 * - Password protection available
 * - Multiple confidence levels
 * 
 * APPLICATIONS:
 * - Door access control
 * - Safe/locker security
 * - Attendance systems
 * - PC/device unlock
 * - Payment authorization
 * 
 * NOTES:
 * - Keep sensor clean and dry
 * - Some sensors require 5V
 * - Enrollment takes 2 scans
 * - Works with dry, clean fingers
 * - May struggle with cuts/scars
 */
