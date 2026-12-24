/**
 * PIR Motion Detector with Notifications
 * Motion detection with webhook alerts
 * Activity logging and statistics
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
  #include <HTTPClient.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
  #include <ESP8266HTTPClient.h>
#endif

#include <ESPAsyncWebServer.h>
#include <WiFiClientSecure.h>
#include <time.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Your time zone. "Today" and the hourly chart start again at midnight there.
// For example "AEST-10AEDT,M10.1.0,M4.1.0/3" for Sydney
const char* TIME_ZONE = "UTC0";

// PIR Sensor pin
#define PIR_PIN 14

// Optional outputs
#define LED_PIN 2
#define BUZZER_PIN 4

// Motion detection settings
#define COOLDOWN_MS 5000      // Minimum time between detections
#define NOTIFICATION_COOLDOWN 60000  // Min time between notifications

// Notifications (optional - set empty to disable)
// For Pushover, IFTTT, or custom webhook
// An https address also needs WEBHOOK_CA, the certificate (PEM text) of the authority that signed the server's one
const char* WEBHOOK_CA = "";
const char* WEBHOOK_URL = "";  // e.g., "https://maker.ifttt.com/trigger/motion/with/key/YOUR_KEY"

// ============ GLOBALS ============
AsyncWebServer server(80);

// Motion tracking
unsigned long motionCount = 0;
unsigned long lastMotionTime = 0;
unsigned long lastNotificationTime = 0UL - NOTIFICATION_COOLDOWN;  // So the first motion is sent too
bool motionDetected = false;

// Activity log
#define LOG_SIZE 20
struct MotionEvent {
  unsigned long timestamp;
  bool valid;
} motionLog[LOG_SIZE];
int logIndex = 0;

// Statistics
unsigned long todayCount = 0;
unsigned long hourlyCount[24] = {0};
int currentDay = -1;

// ============ TIME FUNCTIONS ============
String getTimeString(unsigned long epochTime = 0) {
  if (epochTime == 0) {
    epochTime = time(nullptr);
  }
  
  time_t t = epochTime;
  struct tm *timeinfo = localtime(&t);
  char buffer[30];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
  return String(buffer);
}

int getCurrentHour() {
  time_t now = time(nullptr);
  struct tm *timeinfo = localtime(&now);
  return timeinfo->tm_hour;
}

// Starts the counts for "today" again after midnight
void checkNewDay() {
  time_t now = time(nullptr);
  int day = localtime(&now)->tm_yday;
  if (day == currentDay) return;
  currentDay = day;
  todayCount = 0;
  for (int i = 0; i < 24; i++) hourlyCount[i] = 0;
}

// ============ NOTIFICATIONS ============
void sendNotification() {
  if (strlen(WEBHOOK_URL) == 0) return;
  
  if (millis() - lastNotificationTime < NOTIFICATION_COOLDOWN) {
    Serial.println("   (Notification cooldown active)");
    return;
  }
  
  Serial.println("📤 Sending notification...");
  
  WiFiClient plainClient;
  WiFiClientSecure secureClient;
  bool secure = String(WEBHOOK_URL).startsWith("https://");
  if (secure && strlen(WEBHOOK_CA) == 0) {
    Serial.println("   Not sent: an https address needs WEBHOOK_CA");
    return;
  }
  #ifdef ESP32
    if (secure) secureClient.setCACert(WEBHOOK_CA);
    secureClient.setHandshakeTimeout(10);  // Seconds. The default is two minutes
  #else
    BearSSL::X509List authority(WEBHOOK_CA);
    secureClient.setTrustAnchors(&authority);
  #endif
  
  HTTPClient http;
  http.begin(secure ? secureClient : plainClient, WEBHOOK_URL);
  http.addHeader("Content-Type", "application/json");
  
  String payload = "{\"value1\":\"Motion Detected\",\"value2\":\"" + getTimeString() + "\",\"value3\":\"" + WiFi.localIP().toString() + "\"}";
  
  int httpCode = http.POST(payload);
  
  if (httpCode > 0) {
    Serial.printf("   Response: %d\n", httpCode);
  } else {
    Serial.printf("   Error: %s\n", http.errorToString(httpCode).c_str());
  }
  
  http.end();
  lastNotificationTime = millis();  // After a failure too: the message may have arrived, and each try stops the sensor
}

// ============ MOTION HANDLING ============
void handleMotion() {
  unsigned long now = millis();
  
  // Cooldown check
  if (now - lastMotionTime < COOLDOWN_MS) {
    return;
  }
  
  lastMotionTime = now;
  motionCount++;
  todayCount++;
  hourlyCount[getCurrentHour()]++;
  
  Serial.printf("🚨 Motion detected! (#%lu at %s)\n", motionCount, getTimeString().c_str());
  
  // Log event
  motionLog[logIndex].timestamp = time(nullptr);
  motionLog[logIndex].valid = true;
  logIndex = (logIndex + 1) % LOG_SIZE;
  
  // Visual/audio feedback
  #ifdef LED_PIN
    digitalWrite(LED_PIN, HIGH);
  #endif
  
  #ifdef BUZZER_PIN
    tone(BUZZER_PIN, 1000, 100);
  #endif
  
  // Send notification
  sendNotification();
  
  // Turn off LED after delay
  delay(500);
  #ifdef LED_PIN
    digitalWrite(LED_PIN, LOW);
  #endif
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Motion Detector</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; min-height: 100vh; }
    .header { background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 0 auto; padding: 20px; }
    .card { background: #16213e; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .status { font-size: 3em; text-align: center; padding: 30px; }
    .status.motion { background: #e74c3c; animation: pulse 0.5s; }
    .status.clear { background: #27ae60; }
    @keyframes pulse { 0%,100% { transform: scale(1); } 50% { transform: scale(1.05); } }
    .stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 15px; }
    .stat-box { background: #0f0f1a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 2em; font-weight: bold; color: #3498db; }
    .stat-label { color: #666; font-size: 0.9em; }
    .log { max-height: 200px; overflow-y: auto; }
    .log-entry { padding: 8px; border-bottom: 1px solid #333; font-size: 0.9em; }
    .chart { height: 100px; display: flex; align-items: flex-end; gap: 2px; }
    .chart-bar { flex: 1; background: #3498db; min-height: 2px; }
    .chart-labels { display: flex; justify-content: space-between; font-size: 0.7em; color: #666; margin-top: 5px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🚨 Motion Detector</h1>
  </div>
  <div class="container">
    <div class="card status" id="status">
      <span id="statusText">Monitoring...</span>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📊 Statistics</h3>
      <div class="stats">
        <div class="stat-box">
          <div class="stat-value"><span id="total">0</span></div>
          <div class="stat-label">Total</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="today">0</span></div>
          <div class="stat-label">Today</div>
        </div>
        <div class="stat-box">
          <div class="stat-value"><span id="lastTime">--</span></div>
          <div class="stat-label">Last Motion</div>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📈 Hourly Activity</h3>
      <div class="chart" id="chart"></div>
      <div class="chart-labels">
        <span>0h</span><span>6h</span><span>12h</span><span>18h</span><span>24h</span>
      </div>
    </div>
    
    <div class="card">
      <h3 style="margin-bottom:15px">📋 Recent Events</h3>
      <div class="log" id="log"></div>
    </div>
  </div>
  
  <script>
    let lastCount = 0;
    
    function update() {
      fetch('/api/data')
        .then(r => r.json())
        .then(d => {
          document.getElementById('total').textContent = d.total;
          document.getElementById('today').textContent = d.today;
          
          const status = document.getElementById('status');
          const statusText = document.getElementById('statusText');
          
          if (d.total > lastCount) {
            status.className = 'card status motion';
            statusText.textContent = '🚨 MOTION DETECTED!';
            setTimeout(() => {
              status.className = 'card status clear';
              statusText.textContent = '✓ All Clear';
            }, 2000);
          } else if (!status.classList.contains('motion')) {
            status.className = 'card status clear';
            statusText.textContent = '✓ Monitoring...';
          }
          lastCount = d.total;
          
          // Last motion time
          if (d.lastMotion > 0) {
            const ago = Math.round((Date.now()/1000 - d.lastMotion) / 60);
            document.getElementById('lastTime').textContent = ago + 'm ago';
          }
          
          // Hourly chart
          const max = Math.max(...d.hourly, 1);
          const chart = document.getElementById('chart');
          chart.innerHTML = '';
          d.hourly.forEach(v => {
            const bar = document.createElement('div');
            bar.className = 'chart-bar';
            bar.style.height = (v / max * 100) + '%';
            chart.appendChild(bar);
          });
          
          // Event log
          const log = document.getElementById('log');
          log.innerHTML = '';
          d.log.reverse().forEach(e => {
            if (e.valid) {
              const entry = document.createElement('div');
              entry.className = 'log-entry';
              entry.textContent = '🚨 Motion at ' + new Date(e.timestamp * 1000).toLocaleString();
              log.appendChild(entry);
            }
          });
        });
    }
    
    setInterval(update, 1000);
    update();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🚨 PIR Motion Detector");
  Serial.println("======================\n");
  
  // Initialize pins
  pinMode(PIR_PIN, INPUT);
  
  #ifdef LED_PIN
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
  #endif
  
  #ifdef BUZZER_PIN
    pinMode(BUZZER_PIN, OUTPUT);
  #endif
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Sync time
  configTzTime(TIME_ZONE, "pool.ntp.org");
  Serial.print("⏰ Syncing time");
  while (time(nullptr) < 1000000000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" OK");
  
  // Initialize log
  for (int i = 0; i < LOG_SIZE; i++) {
    motionLog[i].valid = false;
  }
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/data", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = "{";
    json += "\"total\":" + String(motionCount) + ",";
    json += "\"today\":" + String(todayCount) + ",";
    json += "\"lastMotion\":" + String(motionLog[(logIndex - 1 + LOG_SIZE) % LOG_SIZE].timestamp) + ",";
    
    json += "\"hourly\":[";
    for (int i = 0; i < 24; i++) {
      if (i > 0) json += ",";
      json += String(hourlyCount[i]);
    }
    json += "],";
    
    json += "\"log\":[";
    for (int i = 0; i < LOG_SIZE; i++) {
      if (i > 0) json += ",";
      json += "{\"timestamp\":" + String(motionLog[i].timestamp) + ",";
      json += "\"valid\":" + String(motionLog[i].valid ? "true" : "false") + "}";
    }
    json += "]}";
    
    request->send(200, "application/json", json);
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  
  // Warm-up time for PIR sensor
  Serial.println("\n⏳ PIR sensor warming up (30 seconds)...");
  delay(30000);
  
  Serial.println("✅ Ready! Monitoring for motion...\n");
}

// ============ LOOP ============
void loop() {
  checkNewDay();
  
  // Check PIR sensor
  if (digitalRead(PIR_PIN) == HIGH) {
    if (!motionDetected) {
      motionDetected = true;
      handleMotion();
    }
  } else {
    motionDetected = false;
  }
  
  delay(100);
}
