/**
 * TFT Display Dashboard
 * 2.8" ILI9341 color display
 * Graphs, icons, touch interface
 */

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <WiFi.h>

#define TFT_CS   15
#define TFT_DC   2
#define TFT_RST  4

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

void drawDashboard() {
  tft.fillScreen(ILI9341_BLACK);
  
  // Header
  tft.fillRect(0, 0, 320, 40, ILI9341_BLUE);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 12);
  tft.print("IoT Dashboard");
  
  // Temperature card
  tft.fillRoundRect(10, 50, 140, 80, 8, ILI9341_DARKGREY);
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(30, 70);
  tft.print("24.5");
  tft.setTextSize(1);
  tft.print("C");
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(30, 105);
  tft.print("Temperature");
  
  // Humidity card
  tft.fillRoundRect(170, 50, 140, 80, 8, ILI9341_DARKGREY);
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_GREEN);
  tft.setCursor(195, 70);
  tft.print("65");
  tft.setTextSize(1);
  tft.print("%");
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(200, 105);
  tft.print("Humidity");
  
  // Graph
  tft.drawRect(10, 140, 300, 80, ILI9341_WHITE);
  tft.setTextSize(1);
  tft.setCursor(15, 145);
  tft.print("24h Temp History");
  
  // Draw sample graph
  for (int i = 0; i < 50; i++) {
    int h = random(20, 40);
    tft.drawLine(10 + i*6, 215, 10 + i*6, 215 - h, ILI9341_CYAN);
  }
}

void drawProgressBar(int x, int y, int w, int h, int percent) {
  tft.drawRect(x, y, w, h, ILI9341_WHITE);
  int filled = (w - 4) * percent / 100;
  tft.fillRect(x + 2, y + 2, filled, h - 4, ILI9341_GREEN);
}

// Adafruit_GFX has no arc call. Angles in degrees, 0 = right, 90 = up.
void drawArc(int x, int y, int outerR, int innerR, int startDeg, int endDeg, uint16_t color) {
  for (int r = innerR; r <= outerR; r++) {
    for (int a = startDeg; a <= endDeg; a += 2) {
      tft.drawPixel(x + lround(r * cos(a * DEG_TO_RAD)), y - lround(r * sin(a * DEG_TO_RAD)), color);
    }
  }
}

void drawIcon(int x, int y, const char* type) {
  if (strcmp(type, "wifi") == 0) {
    // WiFi icon
    tft.drawCircle(x + 10, y + 20, 3, ILI9341_WHITE);
    drawArc(x + 10, y + 20, 7, 5, 0, 180, ILI9341_WHITE);
    drawArc(x + 10, y + 20, 13, 11, 0, 180, ILI9341_WHITE);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n📺 TFT Display Dashboard\n");
  
  tft.begin();
  tft.setRotation(1);  // Landscape
  tft.fillScreen(ILI9341_BLACK);
  
  tft.setCursor(50, 100);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.print("Connecting WiFi...");
  
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
    tft.print(".");
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    tft.fillScreen(ILI9341_BLACK);
    tft.setCursor(80, 100);
    tft.setTextColor(ILI9341_GREEN);
    tft.print("Connected!");
    tft.setCursor(50, 130);
    tft.setTextSize(1);
    tft.setTextColor(ILI9341_WHITE);
    tft.print(WiFi.localIP());
    delay(2000);
  }
  
  drawDashboard();
  if (WiFi.status() == WL_CONNECTED) drawIcon(290, 5, "wifi");
  Serial.println("✅ Display ready");
}

void loop() {
  static unsigned long lastUpdate = 0;
  
  if (millis() - lastUpdate >= 5000) {
    lastUpdate = millis();
    
    // Update temperature (simulated)
    tft.fillRect(30, 70, 100, 25, ILI9341_DARKGREY);
    tft.setTextSize(3);
    tft.setTextColor(ILI9341_CYAN);
    tft.setCursor(30, 70);
    float temp = random(200, 280) / 10.0;
    tft.print(temp, 1);
    tft.setTextSize(1);
    tft.print("C");
    
    Serial.println("Display updated: " + String(temp) + "°C");
  }
  
  delay(100);
}

/*
 * TFT DISPLAYS:
 * - ILI9341: 2.8" 320x240, SPI
 * - ST7735: 1.8" 160x128, cheap
 * - ST7789: 2.4" 240x320, sharp
 * - ILI9488: 3.5" 480x320, large
 * 
 * WIRING (SPI):
 * VCC → 3.3V
 * GND → GND
 * CS  → GPIO15
 * RST → GPIO4
 * DC  → GPIO2
 * MOSI→ GPIO23
 * SCK → GPIO18
 * LED → 3.3V (backlight)
 * 
 * FEATURES:
 * - Color graphics
 * - Text rendering
 * - Icons & images
 * - Touch interface (with XPT2046)
 * - Charts & graphs
 * - Animations
 * 
 * LIBRARIES:
 * - Adafruit_GFX: Graphics core
 * - Adafruit_ILI9341: Driver
 * - TFT_eSPI: Faster alternative
 * - LovyanGFX: Best performance
 * 
 * APPLICATIONS:
 * - Sensor dashboards
 * - Control panels
 * - Weather stations
 * - Smart home interface
 * - Data visualization
 * - Games
 */
