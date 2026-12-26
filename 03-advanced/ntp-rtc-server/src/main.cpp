/**
 * NTP Time Server with RTC
 * Sync time from internet, maintain with RTC
 * Accurate timekeeping for offline operation
 */

#include <Arduino.h>
#include <RTClib.h>
#include <time.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <atomic>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// NTP servers
const char* NTP_SERVER1 = "pool.ntp.org";
const char* NTP_SERVER2 = "time.google.com";
const char* NTP_SERVER3 = "time.cloudflare.com";

// Timezone offset (seconds)
const long GMT_OFFSET_SEC = 0;         // UTC
const int DAYLIGHT_OFFSET_SEC = 0;     // No DST

// Sync intervals
#define NTP_SYNC_INTERVAL 3600000      // 1 hour
#define RTC_UPDATE_INTERVAL 60000      // 1 minute

// I2C pins for RTC
#define I2C_SDA 21
#define I2C_SCL 22

// ============ GLOBALS ============
AsyncWebServer server(80);
Preferences prefs;
RTC_DS3231 rtc;

bool ntpSynced = false;
bool rtcAvailable = false;
unsigned long lastNtpSync = 0;
unsigned long lastRtcUpdate = 0;
int syncFailures = 0;
std::atomic<bool> syncRequested(false);  // The web page asks, loop() syncs. That can take 10 seconds

struct TimeData {
  int year;
  int month;
  int day;
  int hour;
  int minute;
  int second;
  int weekday;
  String timezone;
};

// ============ TIME FUNCTIONS ============
bool initRTC() {
  Wire.begin(I2C_SDA, I2C_SCL);
  
  if (!rtc.begin()) {
    Serial.println("❌ RTC not found!");
    return false;
  }
  
  if (rtc.lostPower()) {
    Serial.println("⚠️  RTC lost power, setting time...");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  
  // Check if RTC is running
  DateTime now = rtc.now();
  if (now.year() < 2020) {
    Serial.println("⚠️  RTC time invalid");
    return false;
  }
  
  Serial.println("✅ RTC initialized");
  Serial.printf("   Time: %04d-%02d-%02d %02d:%02d:%02d\n",
                now.year(), now.month(), now.day(),
                now.hour(), now.minute(), now.second());
  
  return true;
}

bool syncNTP() {
  Serial.println("🌐 Syncing with NTP...");
  
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, 
             NTP_SERVER1, NTP_SERVER2, NTP_SERVER3);
  
  // Wait for sync (up to 10 seconds)
  int attempts = 0;
  while (attempts < 20) {
    time_t now = time(nullptr);
    if (now > 1000000000) {  // Valid timestamp
      struct tm timeinfo;
      localtime_r(&now, &timeinfo);
      
      Serial.println("✅ NTP sync successful");
      Serial.printf("   Time: %04d-%02d-%02d %02d:%02d:%02d\n",
                    timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                    timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
      
      // Update RTC
      if (rtcAvailable) {
        rtc.adjust(DateTime(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, 
                           timeinfo.tm_mday, timeinfo.tm_hour, 
                           timeinfo.tm_min, timeinfo.tm_sec));
        Serial.println("✅ RTC updated from NTP");
      }
      
      ntpSynced = true;
      syncFailures = 0;
      lastNtpSync = millis();
      return true;
    }
    delay(500);
    attempts++;
  }
  
  Serial.println("❌ NTP sync failed");
  syncFailures++;
  return false;
}

TimeData getCurrentTime() {
  TimeData data;
  
  if (rtcAvailable) {
    DateTime now = rtc.now();
    data.year = now.year();
    data.month = now.month();
    data.day = now.day();
    data.hour = now.hour();
    data.minute = now.minute();
    data.second = now.second();
    data.weekday = now.dayOfTheWeek();
  } else {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      data.year = timeinfo.tm_year + 1900;
      data.month = timeinfo.tm_mon + 1;
      data.day = timeinfo.tm_mday;
      data.hour = timeinfo.tm_hour;
      data.minute = timeinfo.tm_min;
      data.second = timeinfo.tm_sec;
      data.weekday = timeinfo.tm_wday;
    }
  }
  
  data.timezone = "UTC";
  return data;
}

String formatTime(TimeData &t, bool include_date = true) {
  char buffer[32];
  if (include_date) {
    sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d",
            t.year, t.month, t.day, t.hour, t.minute, t.second);
  } else {
    sprintf(buffer, "%02d:%02d:%02d", t.hour, t.minute, t.second);
  }
  return String(buffer);
}

String getDayOfWeek(int dow) {
  const char* days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  return String(days[dow % 7]);
}

// ============ TEMPERATURE ============
float getRTCTemperature() {
  if (rtcAvailable) {
    return rtc.getTemperature();
  }
  return 0;
}

// ============ WEB INTERFACE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Time Server</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: 'Courier New', monospace; background: #0a0a0a; color: #0f0; min-height: 100vh; display: flex; justify-content: center; align-items: center; }
    .container { max-width: 600px; width: 100%; padding: 20px; }
    .terminal { background: #1a1a1a; border: 2px solid #0f0; border-radius: 10px; padding: 30px; box-shadow: 0 0 30px rgba(0,255,0,0.3); }
    .header { text-align: center; margin-bottom: 30px; border-bottom: 2px solid #0f0; padding-bottom: 20px; }
    .time-display { text-align: center; font-size: 3em; font-weight: bold; margin: 30px 0; text-shadow: 0 0 10px #0f0; }
    .date-display { text-align: center; font-size: 1.5em; margin-bottom: 30px; }
    .info-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; margin: 20px 0; }
    .info-box { background: #0d0d0d; border: 1px solid #0f0; padding: 15px; border-radius: 5px; }
    .info-label { color: #0a0; font-size: 0.8em; }
    .info-value { font-size: 1.2em; margin-top: 5px; }
    .status { padding: 15px; background: #0d0d0d; border-radius: 5px; margin: 20px 0; text-align: center; }
    .status.synced { border: 2px solid #0f0; }
    .status.error { border: 2px solid #f00; color: #f00; }
    button { width: 100%; padding: 15px; background: #0d0d0d; color: #0f0; border: 2px solid #0f0; border-radius: 5px; font-family: inherit; font-size: 1em; cursor: pointer; margin-top: 10px; }
    button:hover { background: #0f0; color: #000; }
    .blink { animation: blink 1s infinite; }
    @keyframes blink { 0%, 50% { opacity: 1; } 51%, 100% { opacity: 0; } }
  </style>
</head>
<body>
  <div class="container">
    <div class="terminal">
      <div class="header">
        <h1>⏰ NTP TIME SERVER</h1>
        <p style="color:#0a0">Accurate Network Time Protocol</p>
      </div>
      
      <div class="time-display" id="time">--:--:--</div>
      <div class="date-display" id="date">---- -- --</div>
      
      <div id="status" class="status synced">
        <span id="statusText">Synchronized</span>
      </div>
      
      <div class="info-grid">
        <div class="info-box">
          <div class="info-label">SOURCE</div>
          <div class="info-value" id="source">RTC</div>
        </div>
        <div class="info-box">
          <div class="info-label">TIMEZONE</div>
          <div class="info-value" id="timezone">UTC</div>
        </div>
        <div class="info-box">
          <div class="info-label">LAST SYNC</div>
          <div class="info-value" id="lastSync">Never</div>
        </div>
        <div class="info-box">
          <div class="info-label">TEMPERATURE</div>
          <div class="info-value" id="temp">--°C</div>
        </div>
      </div>
      
      <button onclick="syncNow()">🔄 SYNC NOW</button>
    </div>
  </div>
  
  <script>
    function syncNow() {
      fetch('/api/sync').then(() => {
        document.getElementById('statusText').textContent = 'Syncing...';
      });
    }
    
    function update() {
      fetch('/api/time')
        .then(r => r.json())
        .then(d => {
          const time = new Date(d.year, d.month - 1, d.day, d.hour, d.minute, d.second);
          document.getElementById('time').textContent = 
            String(d.hour).padStart(2, '0') + ':' +
            String(d.minute).padStart(2, '0') + ':' +
            String(d.second).padStart(2, '0');
          
          const days = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
          document.getElementById('date').textContent = 
            days[d.weekday] + ', ' + d.year + '-' + 
            String(d.month).padStart(2, '0') + '-' + 
            String(d.day).padStart(2, '0');
          
          document.getElementById('source').textContent = d.rtcAvailable ? 'RTC DS3231' : 'System Time';
          document.getElementById('timezone').textContent = d.timezone;
          document.getElementById('lastSync').textContent = d.lastSync;
          document.getElementById('temp').textContent = d.temperature.toFixed(1) + '°C';
          
          const status = document.getElementById('status');
          if (d.synced) {
            status.className = 'status synced';
            document.getElementById('statusText').textContent = 'Synchronized ✓';
          } else {
            status.className = 'status error';
            document.getElementById('statusText').textContent = 'Not Synchronized';
          }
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
  
  Serial.println("\n⏰ NTP Time Server with RTC");
  Serial.println("============================\n");
  
  // Initialize RTC
  rtcAvailable = initRTC();
  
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
    
    // Sync with NTP
    syncNTP();
  } else {
    Serial.println("\n❌ WiFi failed - using RTC only");
  }
  
  // Web routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });
  
  server.on("/api/time", HTTP_GET, [](AsyncWebServerRequest *request){
    TimeData t = getCurrentTime();
    
    String json = "{";
    json += "\"year\":" + String(t.year) + ",";
    json += "\"month\":" + String(t.month) + ",";
    json += "\"day\":" + String(t.day) + ",";
    json += "\"hour\":" + String(t.hour) + ",";
    json += "\"minute\":" + String(t.minute) + ",";
    json += "\"second\":" + String(t.second) + ",";
    json += "\"weekday\":" + String(t.weekday) + ",";
    json += "\"timezone\":\"" + t.timezone + "\",";
    json += "\"synced\":" + String(ntpSynced ? "true" : "false") + ",";
    json += "\"rtcAvailable\":" + String(rtcAvailable ? "true" : "false") + ",";
    json += "\"temperature\":" + String(getRTCTemperature(), 2) + ",";
    
    if (lastNtpSync > 0) {
      unsigned long elapsed = (millis() - lastNtpSync) / 1000;
      json += "\"lastSync\":\"" + String(elapsed) + "s ago\"";
    } else {
      json += "\"lastSync\":\"Never\"";
    }
    
    json += "}";
    request->send(200, "application/json", json);
  });
  
  server.on("/api/sync", HTTP_GET, [](AsyncWebServerRequest *request){
    syncRequested = true;
    request->send(202, "text/plain", "Syncing");
  });
  
  server.begin();
  
  Serial.println("\n📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n⏰ Time server running\n");
}

// ============ LOOP ============
void loop() {
  static unsigned long lastPrint = 0;
  
  if (syncRequested) {
    syncRequested = false;
    syncNTP();
  }
  
  // Auto-sync with NTP
  if (WiFi.status() == WL_CONNECTED && 
      millis() - lastNtpSync >= NTP_SYNC_INTERVAL) {
    syncNTP();
  }
  
  // Print time every second
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    
    TimeData t = getCurrentTime();
    Serial.printf("⏰ %s %s | %s | Temp: %.1f°C\n",
                  getDayOfWeek(t.weekday).c_str(),
                  formatTime(t).c_str(),
                  rtcAvailable ? "RTC" : "SYS",
                  getRTCTemperature());
  }
}

/*
 * WIRING:
 *   DS3231 RTC   ESP32
 *   ----------   -----
 *   VCC       ── 3.3V
 *   GND       ── GND
 *   SDA       ── GPIO21
 *   SCL       ── GPIO22
 * 
 * DS3231 FEATURES:
 * - High accuracy (±2ppm = ~1 min/year)
 * - Battery backup (CR2032)
 * - Built-in temperature sensor
 * - Automatic leap year compensation
 * - I2C interface
 * 
 * NTP SERVERS:
 * - pool.ntp.org (global pool)
 * - time.google.com (Google)
 * - time.cloudflare.com (Cloudflare)
 * - time.nist.gov (US government)
 * 
 * NOTES:
 * - NTP provides accurate time when online
 * - RTC maintains time during offline periods
 * - Temperature compensation improves accuracy
 * - Backup battery lasts 5-10 years
 * 
 * APPLICATIONS:
 * - Data logging timestamps
 * - Scheduled tasks
 * - Time-based automation
 * - Offline time tracking
 * - Scientific experiments
 */
