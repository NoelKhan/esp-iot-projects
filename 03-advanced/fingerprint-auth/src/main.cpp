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
#include <WebAuthentication.h>
#include <ArduinoJson.h>
#include <atomic>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Login for the web page. While the password has fewer than 8 characters the page is switched off,
// so nobody can add or delete fingerprints.
const char* ADMIN_USER = "admin";
const char* ADMIN_PASSWORD = "";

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
#define ENROLL_WAIT 20000   // ms to wait for each step of an enrolment
#define QUIET_TIME 5000     // ms of silence after the sensor missed an answer, longer than a late one can take
#define NONCE_TIME 30000    // ms in which a login must be used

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

User users[MAX_USERS + 1];  // by fingerprint ID, 1 to MAX_USERS. 0 is not used

// Only loop() talks to the sensor and changes users[]. The web task leaves one job at a time here.
enum Job : uint8_t { JOB_NONE, JOB_ENROLL, JOB_DELETE, JOB_CLEAR };
std::atomic<uint8_t> job{JOB_NONE};  // set last by the web task, cleared by loop() when the job is finished
int jobID = 0;
char jobName[32] = "";
std::atomic<bool> cancelEnroll{false};
std::atomic<const char*> message{""};  // result of the last job, shown on the page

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
// An answer from the sensor does not say which command it belongs to. If one comes late, it looks like the answer
// to the next command, and "command done" can look like "finger found". So after a missing answer nothing is sent
// until the line was quiet for QUIET_TIME.
bool inStep = false;

bool waitForQuiet() {
  unsigned long start = millis(), lastByte = start;
  while (millis() - lastByte < QUIET_TIME) {
    if (millis() - start > 3 * QUIET_TIME) return false;  // noise on the line, try again later
    if (fpSerial.available()) {
      fpSerial.read();
      lastByte = millis();
    } else {
      delay(1);
    }
  }
  return true;
}

// Every command to the sensor goes through here
template <typename Command>
uint8_t ask(Command command) {
  if (!inStep) inStep = waitForQuiet();
  if (!inStep) return FINGERPRINT_PACKETRECIEVEERR;
  while (fpSerial.available()) fpSerial.read();
  
  uint8_t answer = command();
  if (answer == FINGERPRINT_PACKETRECIEVEERR) {  // the library returns this for no answer and for a broken one
    Serial.println("⚠️  No proper answer from the sensor, waiting a few seconds");
    inStep = false;
  }
  return answer;
}

bool initFingerprint() {
  fpSerial.begin(57600, SERIAL_8N1, FP_RX, FP_TX);
  inStep = false;  // an answer from before a restart may still come
  
  if (ask([] { return finger.verifyPassword() ? FINGERPRINT_OK : FINGERPRINT_PACKETRECIEVEERR; }) == FINGERPRINT_OK) {
    Serial.println("✅ Fingerprint sensor found");
    
    if (ask([] { return finger.getTemplateCount(); }) == FINGERPRINT_OK) {
      Serial.printf("   Stored fingerprints: %d\n", finger.templateCount);
    }
    
    // Sets finger.capacity, the number of places a search looks at. If it fails, use 64 as the library does.
    // Must stay below 256: only then does an answer to another command always show up as confidence 0
    if (ask([] { return finger.getParameters(); }) != FINGERPRINT_OK) finger.capacity = 64;
    if (finger.capacity > MAX_USERS + 1) finger.capacity = MAX_USERS + 1;
    Serial.printf("   Usable IDs: 1 to %d\n", finger.capacity - 1);
    
    return true;
  }
  
  Serial.println("❌ Fingerprint sensor not found!");
  return false;
}

int getFingerprintID() {
  uint8_t p = ask([] { return finger.getImage(); });
  
  if (p != FINGERPRINT_OK) {
    return -1;
  }
  
  p = ask([] { return finger.image2Tz(); });
  if (p != FINGERPRINT_OK) {
    return -1;
  }
  
  p = ask([] { return finger.fingerSearch(); });
  if (p == FINGERPRINT_OK && finger.confidence == 0) {
    // Not a match but the answer to some other command
    Serial.println("⚠️  Sensor answer out of step, ignored");
    inStep = false;
  } else if (p == FINGERPRINT_OK) {
    Serial.printf("✓ Found ID #%d (confidence: %d)\n", 
                  finger.fingerID, finger.confidence);
    return finger.fingerID;
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("✗ Fingerprint not found");
    return -2;
  }
  
  return -1;
}

// Waits until a finger is on the sensor (or off it). False when time runs out or the admin cancels.
bool waitForFinger(bool present) {
  unsigned long start = millis();
  while (millis() - start < ENROLL_WAIT && !cancelEnroll) {
    uint8_t p = ask([] { return finger.getImage(); });
    if (p == (present ? FINGERPRINT_OK : FINGERPRINT_NOFINGER)) return true;
    delay(50);
  }
  Serial.println("❌ Enrolment timed out or was cancelled, nothing stored");
  return false;
}

bool enrollFingerprint(uint8_t id) {
  int p;
  
  Serial.printf("⏳ Enrolling ID #%d\n", id);
  Serial.println("   Place finger on sensor...");
  
  message = "Place the finger on the sensor";
  if (!waitForFinger(true)) return false;
  
  p = ask([] { return finger.image2Tz(1); });
  if (p != FINGERPRINT_OK) {
    Serial.println("❌ Error converting image");
    return false;
  }
  
  Serial.println("   Remove finger...");
  message = "Remove the finger";
  delay(2000);
  if (!waitForFinger(false)) return false;
  
  Serial.println("   Place same finger again...");
  message = "Place the same finger again";
  if (!waitForFinger(true)) return false;
  
  p = ask([] { return finger.image2Tz(2); });
  if (p != FINGERPRINT_OK) {
    Serial.println("❌ Error converting image");
    return false;
  }
  
  // Create model
  p = ask([] { return finger.createModel(); });
  if (p != FINGERPRINT_OK) {
    Serial.println("❌ Fingerprints don't match");
    return false;
  }
  
  // Store model
  if (cancelEnroll) return false;
  p = ask([=] { return finger.storeModel(id); });
  if (p == FINGERPRINT_OK) {
    Serial.printf("✅ Fingerprint stored as ID #%d\n", id);
    return true;
  }
  
  Serial.println("❌ Error storing fingerprint");
  return false;
}

bool deleteFingerprint(uint8_t id) {
  uint8_t p = ask([=] { return finger.deleteModel(id); });
  
  if (p == FINGERPRINT_OK) {
    Serial.printf("🗑️  Deleted ID #%d\n", id);
    return true;
  }
  
  Serial.printf("❌ Error deleting ID #%d\n", id);
  return false;
}

// ============ USER MANAGEMENT ============
// The list of allowed users is kept in flash, because the sensor only stores fingerprints, not who may enter.
String userKey(int id) {
  return "u" + String(id);
}

void loadUsers() {
#ifdef ESP32
  prefs.begin("fingerprints", false);
  for (int id = 1; id <= MAX_USERS; id++) {
    if (!prefs.isKey(userKey(id).c_str())) continue;
    users[id].id = id;
    strlcpy(users[id].name, prefs.getString(userKey(id).c_str(), "").c_str(), sizeof(users[id].name));
    users[id].active = true;
  }
#endif
}

// False when the user works now but will be forgotten at the next restart.
bool addUser(uint8_t id, const char* name) {
  users[id].id = id;
  strlcpy(users[id].name, name, sizeof(users[id].name));
  users[id].lastAccess = 0;
  users[id].accessCount = 0;
  users[id].active = true;
  Serial.printf("👤 User added: %s (ID: %d)\n", name, id);
#ifdef ESP32
  return prefs.putString(userKey(id).c_str(), users[id].name) > 0;
#else
  return false;
#endif
}

// Takes the access away first, here and in flash, and only then erases the sensor. If the sensor
// fails, the fingerprint is still stored there but no longer opens the door.
bool removeUser(uint8_t id) {
  users[id].active = false;
  bool saved = true;
#ifdef ESP32
  if (prefs.isKey(userKey(id).c_str())) saved = prefs.remove(userKey(id).c_str());
#endif
  Serial.printf("👤 User removed: ID %d\n", id);
  return deleteFingerprint(id) && saved;
}

bool removeAllUsers() {
  for (User& user : users) user.active = false;
  bool saved = true;
#ifdef ESP32
  saved = prefs.clear();
#endif
  bool erased = ask([] { return finger.emptyDatabase(); }) == FINGERPRINT_OK;
  Serial.println(erased && saved ? "🗑️  Database cleared" : "❌ Database not fully cleared");
  return erased && saved;
}

// Runs in loop(). The ID was checked by the web handler.
void runJob() {
  int id = jobID;
  if (job == JOB_ENROLL) {
    if (!enrollFingerprint(id)) message = "Enrolment failed, timed out or was cancelled. Nobody was added.";
    else if (!addUser(id, jobName)) message = "Enrolled, but not saved: this user is forgotten at the next restart.";
    else message = "Enrolled";
  } else if (job == JOB_DELETE) {
    message = removeUser(id) ? "Deleted" : "Locked out for now, but the board could not erase everything, so this finger may open the door again after a restart. Use Clear All.";
  } else {
    message = removeAllUsers() ? "All fingerprints erased" : "Everybody is locked out for now, but the board could not erase everything, so old fingers may open the door again after a restart. Press Clear All again.";
  }
  job = JOB_NONE;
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
      <button class="btn-clear" onclick="send('cancel')">✋ Cancel Enrolment</button>
      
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
      
      send('enroll', {id, name}).then(ok => { if (ok) toggleEnroll(); });
    }
    
    // The X-Admin header keeps other websites from sending these requests through your browser.
    function send(action, values = {}) {
      return fetch('/api/' + action, {method: 'POST', headers: {'X-Admin': '1'}, body: new URLSearchParams(values)})
        .then(r => r.text().then(t => { if (!r.ok) alert(t); update(); return r.ok; }))
        .catch(() => { alert('No answer from the board. Nothing may have changed.'); return false; });
    }
    
    function deleteUser(id) {
      if (confirm('Delete user ID ' + id + '?')) send('delete', {id});
    }
    
    function clearAll() {
      if (confirm('Delete ALL fingerprints?')) send('clear');
    }
    
    function update() {
      fetch('/api/status')
        .then(r => r.json())
        .then(d => {
          document.getElementById('userCount').textContent = d.users.length;
          const status = document.getElementById('status');
          status.textContent = d.message;
          status.style.display = d.message ? 'block' : 'none';
          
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

// ============ WEB REQUESTS ============
// Digest login with one-time numbers (nonces). The library's own check would accept a login that somebody
// copied from the network, for ever. Here each nonce is good for one request. The browser gets the next one with
// the refusal ("stale") and repeats the request by itself. Only the web task uses these.
const char* REALM = "Fingerprint Access";
struct Nonce {
  char text[33];  // "" = free or used
  unsigned long issued;
};
Nonce nonces[8];
int nextNonce = 0;

// nonce NULL: is the password right, whatever the nonce?
bool checkLogin(AsyncWebServerRequest *request, const char* nonce) {
  return checkDigestAuthentication(request->authChallenge().c_str(), request->methodToString(), ADMIN_USER, ADMIN_PASSWORD,
                                   REALM, false, nonce, NULL, request->url().c_str());
}

// True once for each nonce
bool useLogin(AsyncWebServerRequest *request) {
  for (Nonce& n : nonces) {
    if (n.text[0] == 0 || millis() - n.issued > NONCE_TIME || !checkLogin(request, n.text)) continue;
    n.text[0] = 0;
    return true;
  }
  return false;
}

// Refuses the request and hands out a new nonce in place of the oldest one
void askForLogin(AsyncWebServerRequest *request) {
  Nonce& n = nonces[nextNonce];
  nextNonce = (nextNonce + 1) % 8;
  snprintf(n.text, sizeof(n.text), "%08lx%08lx%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
  n.issued = millis();
  
  String header = String("Digest realm=\"") + REALM + "\", qop=\"auth\", nonce=\"" + n.text + "\"";
  if (checkLogin(request, NULL)) header += ", stale=true";  // right password, so the browser need not ask again
  AsyncWebServerResponse *response = request->beginResponse(401, "text/plain", "Login needed");
  response->addHeader("WWW-Authenticate", header.c_str());
  request->send(response);
}

// Every route needs the admin login, the user list included.
bool isAdmin(AsyncWebServerRequest *request) {
  if (strlen(ADMIN_PASSWORD) < 8) {
    request->send(403, "text/plain", "Set ADMIN_PASSWORD (8 characters or more) in src/main.cpp and flash the board again.");
    return false;
  }
  if (!useLogin(request)) {
    askForLogin(request);
    return false;
  }
  return true;
}

// For requests that change something: also refuses those another website makes the admin's browser send.
bool isAdminAction(AsyncWebServerRequest *request) {
  if (!isAdmin(request)) return false;
  if (!request->hasHeader("X-Admin")) {
    request->send(403, "text/plain", "Missing X-Admin header");
    return false;
  }
  return true;
}

// The whole text must be a number from 1 to MAX_USERS. Returns 0 if not.
int parseID(AsyncWebServerRequest *request) {
  if (!request->hasParam("id", true)) return 0;
  const String& text = request->getParam("id", true)->value();
  int id = 0;
  for (size_t i = 0; i < text.length(); i++) {
    if (text[i] < '0' || text[i] > '9') return 0;
    id = id * 10 + (text[i] - '0');
    if (id > MAX_USERS) return 0;
  }
  return id;
}

void startJob(AsyncWebServerRequest *request, Job wanted, int id = 0, const char* name = "") {
  if (job != JOB_NONE) {
    request->send(409, "text/plain", "Busy. Wait for the running enrolment or cancel it.");
    return;
  }
  jobID = id;
  strlcpy(jobName, name, sizeof(jobName));
  cancelEnroll = false;
  message = "Working...";
  job = wanted;
  request->send(202, "text/plain", "Started");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔒 Fingerprint Access Control");
  Serial.println("==============================\n");
  
  // Initialize pins, door locked
  digitalWrite(RELAY_PIN, LOW);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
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
  
  loadUsers();
  
  // Connect in the background, the door works without Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  if (strlen(ADMIN_PASSWORD) < 8) Serial.println("⚠️  ADMIN_PASSWORD is not set: the web page is off and no fingerprints can be added");
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    if (!isAdmin(request)) return;
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    if (!isAdmin(request)) return;
    JsonDocument doc;
    doc["message"] = message.load();
    
    JsonArray usersArr = doc["users"].to<JsonArray>();
    for (int i = 1; i <= MAX_USERS; i++) {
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
  
  server.on("/api/enroll", HTTP_POST, [](AsyncWebServerRequest *request){
    if (!isAdminAction(request)) return;
    int id = parseID(request);
    if (!id || !request->hasParam("name", true) || request->getParam("name", true)->value().length() == 0) {
      request->send(400, "text/plain", "Needs a name and an ID from 1 to 127");
    } else if (id >= finger.capacity) {
      request->send(400, "text/plain", "This sensor has no place for this ID. Take a lower one.");
    } else if (users[id].active) {
      request->send(409, "text/plain", "This ID is in use. Delete it first or take another one.");
    } else {
      startJob(request, JOB_ENROLL, id, request->getParam("name", true)->value().c_str());
    }
  });
  
  server.on("/api/cancel", HTTP_POST, [](AsyncWebServerRequest *request){
    if (!isAdminAction(request)) return;
    cancelEnroll = true;
    request->send(200, "text/plain", "OK");
  });
  
  server.on("/api/delete", HTTP_POST, [](AsyncWebServerRequest *request){
    if (!isAdminAction(request)) return;
    int id = parseID(request);
    if (id) startJob(request, JOB_DELETE, id);
    else request->send(400, "text/plain", "Needs an ID from 1 to 127");
  });
  
  server.on("/api/clear", HTTP_POST, [](AsyncWebServerRequest *request){
    if (isAdminAction(request)) startJob(request, JOB_CLEAR);
  });
  
  server.begin();
  
  Serial.println("\n🔒 System ready - waiting for fingerprint\n");
}

// ============ LOOP ============
void loop() {
  static bool online = false;
  if (online != (WiFi.status() == WL_CONNECTED)) {
    online = !online;
    if (online) Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
    else Serial.println("❌ WiFi lost, the door keeps working");
  }
  
  if (job != JOB_NONE) {
    runJob();
    return;
  }
  
  // Normal operation - check for fingerprint
  int id = getFingerprintID();
  
  if (id >= 0) {
    if (id >= 1 && id <= MAX_USERS && users[id].active) {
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
