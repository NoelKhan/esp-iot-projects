/**
 * Battery Monitor for Portable IoT Devices
 * LiPo/Li-ion battery management and monitoring
 * Voltage, percentage, charging status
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
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Battery pins
#define BATTERY_PIN 34        // ADC pin for voltage divider
#define CHARGING_PIN 32       // From the TP4056 CHRG pin (LOW = charging)
#define LOW_BATTERY_LED 2     // Warning LED

// Battery configuration (adjust for your battery)
#define BATTERY_MAX_VOLTAGE 4.2  // LiPo full charge
#define BATTERY_MIN_VOLTAGE 3.0  // LiPo cutoff (don't go below!)
#define VOLTAGE_DIVIDER_RATIO 2.0  // R1=R2 (50% divider)

// ADC configuration
#define ADC_MAX_VALUE 4095
#define ADC_REFERENCE_VOLTAGE 3.3

// Low battery warning
#define LOW_BATTERY_THRESHOLD 20  // Percent

// An almost empty battery: sleep, and look again after this time
#define CRITICAL_PERCENT 5
#define SLEEP_MINUTES 15

// ============ GLOBALS ============
AsyncWebServer server(80);

float batteryVoltage = 0;
int batteryPercent = 0;
bool isCharging = false;
bool lowBattery = false;

// ============ BATTERY MONITORING ============

float readBatteryVoltage() {
  // Read ADC multiple times for accuracy
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(BATTERY_PIN);
    delay(10);
  }
  
  float adcValue = sum / 10.0;
  
  // Convert ADC to voltage
  float voltage = (adcValue / ADC_MAX_VALUE) * ADC_REFERENCE_VOLTAGE;
  
  // Compensate for voltage divider
  voltage *= VOLTAGE_DIVIDER_RATIO;
  
  return voltage;
}

int voltageToPercent(float voltage) {
  // LiPo discharge curve (simplified)
  if (voltage >= BATTERY_MAX_VOLTAGE) return 100;
  if (voltage <= BATTERY_MIN_VOLTAGE) return 0;
  
  // Linear approximation (better: use lookup table)
  float range = BATTERY_MAX_VOLTAGE - BATTERY_MIN_VOLTAGE;
  float percent = ((voltage - BATTERY_MIN_VOLTAGE) / range) * 100;
  
  return constrain(percent, 0, 100);
}

String getTimeRemaining() {
  // Estimate based on discharge rate (simplified)
  // In real application, measure current draw
  
  if (isCharging) {
    return "Charging";
  }
  
  if (batteryPercent > 80) {
    return "> 8 hours";
  } else if (batteryPercent > 50) {
    return "4-8 hours";
  } else if (batteryPercent > 20) {
    return "2-4 hours";
  } else {
    return "< 2 hours";
  }
}

String getBatteryHealth() {
  // Check voltage stability and capacity
  if (batteryVoltage > BATTERY_MAX_VOLTAGE + 0.1) {
    return "Overcharged!";
  } else if (batteryVoltage < BATTERY_MIN_VOLTAGE) {
    return "Critical!";
  } else if (batteryPercent < 5) {
    return "Very Low";
  } else if (batteryPercent < 20) {
    return "Low";
  } else if (batteryPercent < 50) {
    return "Fair";
  } else {
    return "Good";
  }
}

void updateBatteryStatus() {
  batteryVoltage = readBatteryVoltage();
  batteryPercent = voltageToPercent(batteryVoltage);
  isCharging = digitalRead(CHARGING_PIN) == LOW;
  lowBattery = (batteryPercent < LOW_BATTERY_THRESHOLD) && !isCharging;
  
}

// Blinks the LED if the battery is low. Call it often
void updateLed() {
  if (lowBattery) {
    digitalWrite(LOW_BATTERY_LED, millis() % 1000 < 500);
  } else if (isCharging) {
    digitalWrite(LOW_BATTERY_LED, millis() % 2000 < 100);  // Quick flash
  } else {
    digitalWrite(LOW_BATTERY_LED, LOW);
  }
}

void printBatteryStatus() {
  Serial.println("\n🔋 Battery Status:");
  Serial.println("  Voltage: " + String(batteryVoltage, 2) + "V");
  Serial.println("  Percent: " + String(batteryPercent) + "%");
  Serial.println("  Charging: " + String(isCharging ? "Yes" : "No"));
  Serial.println("  Health: " + getBatteryHealth());
  Serial.println("  Time Est: " + getTimeRemaining());
  
  if (lowBattery) {
    Serial.println("  ⚠️ LOW BATTERY WARNING!");
  }
  
  Serial.println();
}

// Sleeps if the battery is almost empty and not charging. The board starts again from setup() when it wakes up.
void sleepIfCritical() {
  if (batteryPercent >= CRITICAL_PERCENT || isCharging) return;
  if (batteryVoltage <= 1.0) return;  // Below 1 V there is no battery connected, only USB
  
  Serial.printf("💤 Critical battery - sleeping for %d minutes\n", SLEEP_MINUTES);
  digitalWrite(LOW_BATTERY_LED, LOW);
  #ifdef ESP32
    esp_sleep_enable_timer_wakeup(SLEEP_MINUTES * 60 * 1000000ULL);
    esp_deep_sleep_start();
  #elif defined(ESP8266)
    ESP.deepSleep(SLEEP_MINUTES * 60 * 1000000ULL);  // Wakes up only if GPIO16 (D0) is connected to RST
  #endif
}

// ============ WEB DASHBOARD ============
const char dashboard_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Battery Monitor</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0a0a0a; color: white; }
    .header { background: linear-gradient(135deg, #10b981 0%, #059669 100%); padding: 20px; text-align: center; }
    .container { max-width: 600px; margin: 20px auto; padding: 20px; }
    .card { background: #1a1a1a; border-radius: 15px; padding: 20px; margin-bottom: 20px; }
    .battery { position: relative; width: 200px; height: 100px; border: 4px solid #10b981; border-radius: 10px; margin: 20px auto; }
    .battery::after { content: ''; position: absolute; right: -15px; top: 30%; width: 10px; height: 40%; background: #10b981; border-radius: 0 5px 5px 0; }
    .battery-fill { height: 100%; background: linear-gradient(90deg, #10b981, #34d399); border-radius: 6px; transition: width 0.3s; }
    .battery-percent { position: absolute; top: 50%; left: 50%; transform: translate(-50%, -50%); font-size: 32px; font-weight: bold; z-index: 1; }
    .stat-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; }
    .stat { background: #2a2a2a; padding: 15px; border-radius: 10px; text-align: center; }
    .stat-value { font-size: 24px; font-weight: bold; color: #10b981; }
    .stat-label { color: #999; margin-top: 5px; font-size: 14px; }
    .charging { color: #fbbf24; }
    .warning { background: #ef4444; padding: 15px; border-radius: 10px; text-align: center; margin-bottom: 20px; }
  </style>
</head>
<body>
  <div class="header">
    <h1>🔋 Battery Monitor</h1>
  </div>
  <div class="container">
    <div id="lowBatteryWarning" class="warning" style="display: none;">
      ⚠️ LOW BATTERY! Please charge soon.
    </div>
    
    <div class="card">
      <div class="battery">
        <div class="battery-fill" id="batteryFill"></div>
        <div class="battery-percent" id="batteryPercent">0%</div>
      </div>
      <h3 style="text-align: center; margin-top: 20px;" id="statusText">Checking...</h3>
    </div>
    
    <div class="card">
      <div class="stat-grid">
        <div class="stat">
          <div class="stat-value" id="voltage">0.00V</div>
          <div class="stat-label">Voltage</div>
        </div>
        <div class="stat">
          <div class="stat-value" id="health">-</div>
          <div class="stat-label">Health</div>
        </div>
        <div class="stat">
          <div class="stat-value" id="timeRemaining">-</div>
          <div class="stat-label">Time Remaining</div>
        </div>
        <div class="stat">
          <div class="stat-value" id="charging">-</div>
          <div class="stat-label">Status</div>
        </div>
      </div>
    </div>
  </div>
  
  <script>
    function updateBattery() {
      fetch('/api/battery').then(r => r.json()).then(data => {
        document.getElementById('batteryPercent').textContent = data.percent + '%';
        document.getElementById('batteryFill').style.width = data.percent + '%';
        document.getElementById('voltage').textContent = data.voltage.toFixed(2) + 'V';
        document.getElementById('health').textContent = data.health;
        document.getElementById('timeRemaining').textContent = data.timeRemaining;
        
        if (data.charging) {
          document.getElementById('charging').textContent = '⚡ Charging';
          document.getElementById('charging').className = 'stat-value charging';
          document.getElementById('statusText').textContent = '⚡ Charging...';
        } else {
          document.getElementById('charging').textContent = '🔌 On Battery';
          document.getElementById('charging').className = 'stat-value';
          document.getElementById('statusText').textContent = 'On Battery Power';
        }
        
        if (data.lowBattery) {
          document.getElementById('lowBatteryWarning').style.display = 'block';
        } else {
          document.getElementById('lowBatteryWarning').style.display = 'none';
        }
        
        // Color code battery
        const fill = document.getElementById('batteryFill');
        if (data.percent > 50) {
          fill.style.background = 'linear-gradient(90deg, #10b981, #34d399)';
        } else if (data.percent > 20) {
          fill.style.background = 'linear-gradient(90deg, #f59e0b, #fbbf24)';
        } else {
          fill.style.background = 'linear-gradient(90deg, #ef4444, #f87171)';
        }
      });
    }
    
    updateBattery();
    setInterval(updateBattery, 2000);
  </script>
</body>
</html>
)rawliteral";

// ============ WEB SERVER ============
void setupWebServer() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", dashboard_html);
  });
  
  server.on("/api/battery", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["voltage"] = batteryVoltage;
    doc["percent"] = batteryPercent;
    doc["charging"] = isCharging;
    doc["lowBattery"] = lowBattery;
    doc["health"] = getBatteryHealth();
    doc["timeRemaining"] = getTimeRemaining();
    
    String json;
    serializeJson(doc, json);
    request->send(200, "application/json", json);
  });
  
  server.begin();
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔋 Battery Monitor");
  Serial.println("===================\n");
  
  pinMode(BATTERY_PIN, INPUT);
  pinMode(CHARGING_PIN, INPUT_PULLUP);  // CHRG only pulls the pin LOW
  pinMode(LOW_BATTERY_LED, OUTPUT);
  
  // Initial battery check
  updateBatteryStatus();
  printBatteryStatus();
  sleepIfCritical();  // Before Wi-Fi, which needs the most power
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int timeout = 0;
  while (WiFi.status() != WL_CONNECTED && timeout < 20) {
    delay(500);
    Serial.print(".");
    timeout++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
    setupWebServer();
    Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  } else {
    Serial.println("\n⚠️ WiFi failed, continuing with monitoring only");
  }
  
  Serial.println("✅ Ready!\n");
}

// ============ LOOP ============
void loop() {
  updateLed();
  
  static unsigned long lastUpdate = 0;
  
  if (millis() - lastUpdate >= 5000) {  // Every 5 seconds
    lastUpdate = millis();
    
    updateBatteryStatus();
    printBatteryStatus();
    
    sleepIfCritical();
  }
}

/*
 * HARDWARE SETUP:
 * 
 * Voltage Divider (CRITICAL!):
 *   Battery+ ─── R1 (10kΩ) ─┬─ ADC Pin
 *                            │
 *                         R2 (10kΩ)
 *                            │
 *                           GND
 * 
 * NEVER connect battery directly to ADC!
 * ESP32 max input: 3.3V
 * LiPo max: 4.2V
 * 
 * Charging Detection:
 *   TP4056 "CHRG" pin → ESP32 GPIO (active LOW)
 *   TP4056 "STDBY" pin → ESP32 GPIO (active LOW)
 * 
 * LIPO BATTERY SAFETY:
 * - Never discharge below 3.0V!
 * - Never charge above 4.2V
 * - Use protection circuit (PCB)
 * - Monitor temperature
 * - Use TP4056 or similar charger
 * 
 * TYPICAL VOLTAGES:
 * 4.2V = 100% (fully charged)
 * 3.9V = 75%
 * 3.7V = 50% (nominal)
 * 3.5V = 25%
 * 3.0V = 0% (cutoff!)
 * 
 * APPLICATIONS:
 * - Portable IoT devices
 * - Wearables
 * - Remote sensors
 * - Solar powered systems
 * - Mobile robots
 * 
 * POWER SAVING:
 * - Use deep sleep
 * - Reduce WiFi usage
 * - Lower CPU frequency
 * - Disable unused peripherals
 * - Wake on external trigger
 */
