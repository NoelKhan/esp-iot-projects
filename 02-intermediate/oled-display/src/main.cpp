/**
 * OLED Display Controller (SSD1306)
 * 128x64 pixel I2C display
 * Shows sensor data, graphics, and animations
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C  // or 0x3D

// I2C Pins
#ifdef ESP32
  #define SDA_PIN 21
  #define SCL_PIN 22
#elif defined(ESP8266)
  #define SDA_PIN 4
  #define SCL_PIN 5
#endif

// ============ DISPLAY OBJECT ============
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ============ ICONS (8x8 bitmaps) ============
const unsigned char PROGMEM icon_wifi[] = {
  0b00000000,
  0b01111110,
  0b10000001,
  0b00111100,
  0b01000010,
  0b00011000,
  0b00100100,
  0b00011000
};

const unsigned char PROGMEM icon_temp[] = {
  0b00011000,
  0b00100100,
  0b00100100,
  0b00100100,
  0b00100100,
  0b01111110,
  0b01111110,
  0b00111100
};

const unsigned char PROGMEM icon_drop[] = {
  0b00010000,
  0b00010000,
  0b00111000,
  0b00111000,
  0b01111100,
  0b01111100,
  0b00111000,
  0b00000000
};

// ============ DISPLAY FUNCTIONS ============

void showSplashScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 10);
  display.println("ESP32");
  display.setCursor(10, 35);
  display.println("IoT Hub");
  display.display();
  delay(2000);
}

void showDashboard(float temp, float humidity, int rssi) {
  display.clearDisplay();
  
  // Title bar
  display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(4, 2);
  display.print("SENSOR DASHBOARD");
  
  // WiFi indicator
  display.drawBitmap(116, 2, icon_wifi, 8, 8, SSD1306_BLACK);
  
  display.setTextColor(SSD1306_WHITE);
  
  // Temperature
  display.drawBitmap(4, 18, icon_temp, 8, 8, SSD1306_WHITE);
  display.setCursor(16, 18);
  display.print("Temp:");
  display.setTextSize(2);
  display.setCursor(50, 15);
  display.print(temp, 1);
  display.setTextSize(1);
  display.print(" C");
  
  // Humidity
  display.drawBitmap(4, 35, icon_drop, 8, 8, SSD1306_WHITE);
  display.setCursor(16, 35);
  display.print("Hum:");
  display.setTextSize(2);
  display.setCursor(50, 32);
  display.print(humidity, 0);
  display.setTextSize(1);
  display.print(" %");
  
  // Footer with WiFi signal
  display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
  display.setCursor(4, 55);
  display.print("WiFi: ");
  display.print(rssi);
  display.print("dBm");
  
  // Signal bars
  int bars = map(rssi, -100, -40, 0, 4);
  bars = constrain(bars, 0, 4);
  for (int i = 0; i < 4; i++) {
    int height = (i + 1) * 2;
    int y = 62 - height;
    if (i < bars) {
      display.fillRect(100 + i * 6, y, 4, height, SSD1306_WHITE);
    } else {
      display.drawRect(100 + i * 6, y, 4, height, SSD1306_WHITE);
    }
  }
  
  display.display();
}

void showGraph(float values[], int count, const char* title) {
  display.clearDisplay();
  
  // Title
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(title);
  
  // Find min/max for scaling
  float minVal = values[0], maxVal = values[0];
  for (int i = 1; i < count; i++) {
    if (values[i] < minVal) minVal = values[i];
    if (values[i] > maxVal) maxVal = values[i];
  }
  
  // Draw axes
  display.drawLine(10, 12, 10, 60, SSD1306_WHITE);   // Y axis
  display.drawLine(10, 60, 127, 60, SSD1306_WHITE); // X axis
  
  // Draw graph
  int graphWidth = 115;
  int graphHeight = 45;
  
  for (int i = 1; i < count && i < graphWidth; i++) {
    int x1 = 10 + i - 1;
    int x2 = 10 + i;
    int y1 = 58 - map(values[i-1] * 10, minVal * 10, maxVal * 10, 0, graphHeight);
    int y2 = 58 - map(values[i] * 10, minVal * 10, maxVal * 10, 0, graphHeight);
    display.drawLine(x1, y1, x2, y2, SSD1306_WHITE);
  }
  
  // Labels
  display.setCursor(0, 12);
  display.print((int)maxVal);
  display.setCursor(0, 52);
  display.print((int)minVal);
  
  display.display();
}

void showProgressBar(int percent, const char* label) {
  display.clearDisplay();
  
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println(label);
  
  // Progress bar outline
  display.drawRect(0, 30, 128, 16, SSD1306_WHITE);
  
  // Fill
  int fillWidth = map(percent, 0, 100, 0, 124);
  display.fillRect(2, 32, fillWidth, 12, SSD1306_WHITE);
  
  // Percentage text
  display.setTextSize(2);
  display.setCursor(45, 50);
  display.print(percent);
  display.print("%");
  
  display.display();
}

void showScrollingText(const char* text) {
  int textWidth = strlen(text) * 12;  // 12 pixels per character at size 2
  display.setTextWrap(false);  // One long line, or it would break at the edge
  
  for (int x = SCREEN_WIDTH; x > -textWidth; x -= 2) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x, 25);
    display.print(text);
    display.display();
    delay(30);
  }
  display.setTextWrap(true);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📺 OLED Display Controller");
  Serial.println("==========================\n");
  
  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  
  // Initialize display
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("❌ SSD1306 allocation failed!");
    for (;;);
  }
  
  Serial.println("✅ Display initialized");
  
  display.clearDisplay();
  display.display();
  
  showSplashScreen();
}

// ============ LOOP ============
void loop() {
  // Demo: Dashboard view
  float temp = 22.5 + random(-20, 20) / 10.0;
  float humidity = 55.0 + random(-100, 100) / 10.0;
  int rssi = -50 + random(-20, 20);
  
  Serial.println("Showing dashboard...");
  showDashboard(temp, humidity, rssi);
  delay(3000);
  
  // Demo: Graph view
  Serial.println("Showing graph...");
  static float history[50];
  for (int i = 0; i < 50; i++) {
    history[i] = 22.0 + sin(i * 0.2) * 5 + random(-10, 10) / 10.0;
  }
  showGraph(history, 50, "Temperature (24h)");
  delay(3000);
  
  // Demo: Progress bar
  Serial.println("Showing progress bar...");
  for (int i = 0; i <= 100; i += 5) {
    showProgressBar(i, "Uploading Data...");
    delay(100);
  }
  delay(1000);
  
  // Demo: Scrolling text
  Serial.println("Showing scrolling text...");
  showScrollingText("ESP32 IoT Dashboard Ready!");
}
