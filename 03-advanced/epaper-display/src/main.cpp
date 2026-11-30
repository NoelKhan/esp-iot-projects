/**
 * E-Paper Display Controller (Waveshare 2.9" / 2.13")
 * Low-power display for dashboards
 * Supports partial refresh
 */

#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoBold18pt7b.h>
#include <Fonts/FreeMonoBold24pt7b.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
// Select your display (uncomment one)
// 2.9" 296x128
GxEPD2_BW<GxEPD2_290_T94_V2, GxEPD2_290_T94_V2::HEIGHT> display(GxEPD2_290_T94_V2(/*CS=*/ 5, /*DC=*/ 17, /*RST=*/ 16, /*BUSY=*/ 4));

// 2.13" 250x122
// GxEPD2_BW<GxEPD2_213_BN, GxEPD2_213_BN::HEIGHT> display(GxEPD2_213_BN(/*CS=*/ 5, /*DC=*/ 17, /*RST=*/ 16, /*BUSY=*/ 4));

// 1.54" 200x200
// GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(GxEPD2_154_D67(/*CS=*/ 5, /*DC=*/ 17, /*RST=*/ 16, /*BUSY=*/ 4));

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ============ DISPLAY FUNCTIONS ============

void showSplash() {
  display.setRotation(1);
  display.setFullWindow();
  display.firstPage();
  
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    
    display.setFont(&FreeMonoBold18pt7b);
    display.setCursor(20, 40);
    display.print("ESP32");
    
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(20, 70);
    display.print("E-Paper Dashboard");
    
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(20, 100);
    display.print("Low-power IoT Display");
  } while (display.nextPage());
}

void showDashboard(float temp, float humidity, int battery, const char* status) {
  display.setRotation(1);
  display.setFullWindow();
  display.firstPage();
  
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    
    // Header
    display.fillRect(0, 0, display.width(), 25, GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(5, 18);
    display.print("SENSOR DASHBOARD");
    
    // Battery indicator
    int batX = display.width() - 35;
    display.drawRect(batX, 5, 25, 12, GxEPD_WHITE);
    display.fillRect(batX + 25, 8, 3, 6, GxEPD_WHITE);
    int batFill = map(battery, 0, 100, 0, 21);
    display.fillRect(batX + 2, 7, batFill, 8, GxEPD_WHITE);
    
    display.setTextColor(GxEPD_BLACK);
    
    // Temperature
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(10, 50);
    display.print("Temperature");
    
    display.setFont(&FreeMonoBold24pt7b);
    display.setCursor(10, 90);
    display.printf("%.1f", temp);
    display.setFont(&FreeMonoBold12pt7b);
    display.print(" C");
    
    // Humidity
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(160, 50);
    display.print("Humidity");
    
    display.setFont(&FreeMonoBold24pt7b);
    display.setCursor(160, 90);
    display.printf("%.0f", humidity);
    display.setFont(&FreeMonoBold12pt7b);
    display.print(" %");
    
    // Status bar
    display.drawLine(0, 105, display.width(), 105, GxEPD_BLACK);
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(10, 122);
    display.print(status);
    
  } while (display.nextPage());
}

void showWeatherCard(const char* city, float temp, const char* condition, 
                     float tempMin, float tempMax, int humidity) {
  display.setRotation(1);
  display.setFullWindow();
  display.firstPage();
  
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    
    // City name
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(10, 25);
    display.print(city);
    
    // Main temperature
    display.setFont(&FreeMonoBold24pt7b);
    display.setCursor(10, 75);
    display.printf("%.0f C", temp);
    
    // Condition
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(10, 100);
    display.print(condition);
    
    // Min/Max
    display.setCursor(160, 50);
    display.printf("H: %.0f C", tempMax);
    display.setCursor(160, 70);
    display.printf("L: %.0f C", tempMin);
    
    // Humidity
    display.setCursor(160, 100);
    display.printf("Hum: %d%%", humidity);
    
    // Border
    display.drawRect(0, 0, display.width(), display.height(), GxEPD_BLACK);
    
  } while (display.nextPage());
}

void showQRCode(const char* data) {
  // Simple QR placeholder - in production use qrcode library
  display.setRotation(1);
  display.setFullWindow();
  display.firstPage();
  
  do {
    display.fillScreen(GxEPD_WHITE);
    
    // Draw a placeholder box
    int qrSize = 80;
    int x = (display.width() - qrSize) / 2;
    int y = 20;
    
    display.drawRect(x, y, qrSize, qrSize, GxEPD_BLACK);
    display.drawRect(x + 5, y + 5, 20, 20, GxEPD_BLACK);
    display.fillRect(x + 8, y + 8, 14, 14, GxEPD_BLACK);
    display.drawRect(x + qrSize - 25, y + 5, 20, 20, GxEPD_BLACK);
    display.fillRect(x + qrSize - 22, y + 8, 14, 14, GxEPD_BLACK);
    display.drawRect(x + 5, y + qrSize - 25, 20, 20, GxEPD_BLACK);
    display.fillRect(x + 8, y + qrSize - 22, 14, 14, GxEPD_BLACK);
    
    display.setFont(&FreeMonoBold9pt7b);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(10, 120);
    display.print(data);
    
  } while (display.nextPage());
}

void showCountdown(int hours, int minutes, int seconds, const char* label) {
  display.setRotation(1);
  display.setFullWindow();
  display.firstPage();
  
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    
    // Label
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(display.width() / 2 - 60, 30);
    display.print(label);
    
    // Time
    display.setFont(&FreeMonoBold24pt7b);
    char buf[20];
    sprintf(buf, "%02d:%02d:%02d", hours, minutes, seconds);
    display.setCursor(display.width() / 2 - 80, 80);
    display.print(buf);
    
    // Progress bar
    int totalSecs = hours * 3600 + minutes * 60 + seconds;
    int maxSecs = 24 * 3600;  // Assume 24h max
    int progress = map(totalSecs, 0, maxSecs, 0, display.width() - 40);
    
    display.drawRect(20, 100, display.width() - 40, 15, GxEPD_BLACK);
    display.fillRect(22, 102, progress, 11, GxEPD_BLACK);
    
  } while (display.nextPage());
}

// ============ PARTIAL REFRESH ============
void updateTemperatureOnly(float temp) {
  // Partial refresh for specific area (faster, less flicker)
  int16_t x = 10, y = 55;
  int16_t w = 120, h = 45;
  
  display.setPartialWindow(x, y, w, h);
  display.firstPage();
  
  do {
    display.fillRect(x, y, w, h, GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeMonoBold24pt7b);
    display.setCursor(x, y + 35);
    display.printf("%.1f", temp);
  } while (display.nextPage());
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📟 E-Paper Display Controller");
  Serial.println("=============================\n");
  
  // Initialize display
  display.init(115200);
  Serial.println("✅ Display initialized");
  Serial.printf("   Size: %d x %d\n", display.width(), display.height());
  
  // Show splash
  showSplash();
  delay(3000);
  
  // Connect WiFi (optional - for getting data)
  Serial.print("Connecting to WiFi");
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
  
  Serial.println("\n📋 Commands:");
  Serial.println("   dash      - Show dashboard");
  Serial.println("   weather   - Show weather card");
  Serial.println("   countdown - Show countdown");
  Serial.println("   clear     - Clear display");
  Serial.println("   sleep     - Deep sleep display\n");
}

// ============ LOOP ============
void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "dash" || cmd == "dashboard") {
      float temp = 22.5 + random(-20, 20) / 10.0;
      float humidity = 55 + random(-100, 100) / 10.0;
      showDashboard(temp, humidity, 75, "Updated just now");
    }
    else if (cmd == "weather") {
      showWeatherCard("London", 18.5, "Partly Cloudy", 14.0, 22.0, 65);
    }
    else if (cmd == "countdown") {
      showCountdown(2, 30, 45, "Time Remaining");
    }
    else if (cmd == "qr") {
      showQRCode("https://esp32.com");
    }
    else if (cmd == "clear") {
      display.setFullWindow();
      display.firstPage();
      do {
        display.fillScreen(GxEPD_WHITE);
      } while (display.nextPage());
      Serial.println("Display cleared");
    }
    else if (cmd == "sleep") {
      display.hibernate();
      Serial.println("Display in sleep mode");
    }
  }
  
  delay(100);
}
