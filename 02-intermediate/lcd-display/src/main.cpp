/**
 * LCD Character Display (16x2 / 20x4)
 * I2C interface (PCF8574 backpack)
 * System monitor and info display
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// I2C pins. SDA and SCL are the usual pins of the board you compile for: 21 and 22 on the ESP32 DevKit,
// 8 and 9 on the ESP32-S3, 4 (D2) and 5 (D1) on the ESP8266
#ifdef CAMERA_MODEL_AI_THINKER
  #define I2C_SDA 14  // The ESP32-CAM uses 21 and 22 for its camera. 14 and 15 are free without an SD card
  #define I2C_SCL 15
#else
  #define I2C_SDA SDA
  #define I2C_SCL SCL
#endif

// LCD configuration
#define LCD_ADDRESS 0x27  // Try 0x3F if 0x27 doesn't work
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// Update intervals
#define DISPLAY_UPDATE_MS 1000
#define PAGE_SWITCH_MS 5000

// Button for manual page switch (optional)
#define BUTTON_PIN 0

// ============ GLOBALS ============
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);

int currentPage = 0;
const int totalPages = 5;
unsigned long lastPageSwitch = 0;
unsigned long lastUpdate = 0;
unsigned long startTime = 0;

bool autoScroll = true;

// Custom characters
byte charHeart[8] = {
  0b00000, 0b01010, 0b11111, 0b11111,
  0b11111, 0b01110, 0b00100, 0b00000
};

byte charThermometer[8] = {
  0b00100, 0b01010, 0b01010, 0b01010,
  0b01110, 0b11111, 0b11111, 0b01110
};

byte charWifi[8] = {
  0b00000, 0b01110, 0b10001, 0b00100,
  0b01010, 0b00000, 0b00100, 0b00000
};

// ============ LCD UTILITIES ============
void centerText(String text, int row) {
  int padding = (LCD_COLUMNS - text.length()) / 2;
  lcd.setCursor(padding, row);
  lcd.print(text);
}

void clearLine(int row) {
  lcd.setCursor(0, row);
  for (int i = 0; i < LCD_COLUMNS; i++) {
    lcd.print(" ");
  }
}

void scrollText(String text, int row, int offset) {
  lcd.setCursor(0, row);
  if (text.length() <= LCD_COLUMNS) {
    lcd.print(text);
  } else {
    int pos = offset % (text.length() + LCD_COLUMNS);
    String display = text + "     " + text;
    lcd.print(display.substring(pos, pos + LCD_COLUMNS));
  }
}

String formatUptime(unsigned long ms) {
  unsigned long seconds = ms / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  unsigned long days = hours / 24;
  
  seconds %= 60;
  minutes %= 60;
  hours %= 24;
  
  char buffer[20];
  if (days > 0) {
    sprintf(buffer, "%lud %luh %lum", days, hours, minutes);
  } else if (hours > 0) {
    sprintf(buffer, "%luh %lum %lus", hours, minutes, seconds);
  } else {
    sprintf(buffer, "%lum %lus", minutes, seconds);
  }
  return String(buffer);
}

// ============ DISPLAY PAGES ============
void displayBootScreen() {
  lcd.clear();
  centerText("ESP32 System", 0);
  centerText("Monitor", 1);
  delay(2000);
  
  lcd.clear();
  centerText("Connecting...", 0);
}

void displayPage0() {
  // WiFi Info
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.write(2);  // WiFi icon
  lcd.print(" WiFi: ");
  lcd.print(WiFi.SSID().substring(0, LCD_COLUMNS - 8));
  
  lcd.setCursor(0, 1);
  lcd.print("IP:");
  lcd.print(WiFi.localIP().toString().substring(0, LCD_COLUMNS - 3));
}

void displayPage1() {
  // Network Stats
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("RSSI: ");
  lcd.print(WiFi.RSSI());
  lcd.print(" dBm");
  
  lcd.setCursor(0, 1);
  lcd.print("CH:");
  lcd.print(WiFi.channel());
  lcd.print(" MAC:");
  String mac = WiFi.macAddress();
  lcd.print(mac.substring(12));  // Last 5 chars
}

void displayPage2() {
  // Uptime
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Uptime:");
  
  lcd.setCursor(0, 1);
  lcd.print(formatUptime(millis() - startTime));
}

void displayPage3() {
  // Memory Info
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Free Heap:");
  
  lcd.setCursor(0, 1);
  #ifdef ESP32
    lcd.print(ESP.getFreeHeap() / 1024);
    lcd.print(" KB / ");
    lcd.print(ESP.getHeapSize() / 1024);
    lcd.print("KB");
  #else
    lcd.print(ESP.getFreeHeap());
    lcd.print(" B");
  #endif
}

void displayPage4() {
  // System Info
  lcd.clear();
  lcd.setCursor(0, 0);
  #ifdef ESP32
    lcd.print("ESP32 @ ");
    lcd.print(ESP.getCpuFreqMHz());
    lcd.print("MHz");
  #else
    lcd.print("ESP8266 @ 80MHz");
  #endif
  
  lcd.setCursor(0, 1);
  lcd.print("Temp: ");
  #ifdef ESP32
    lcd.print(temperatureRead(), 1);
    lcd.print((char)223);  // Degree symbol
    lcd.print("C");
  #else
    lcd.print("N/A");
  #endif
}

void updateDisplay() {
  switch (currentPage) {
    case 0: displayPage0(); break;
    case 1: displayPage1(); break;
    case 2: displayPage2(); break;
    case 3: displayPage3(); break;
    case 4: displayPage4(); break;
  }
}

void nextPage() {
  currentPage = (currentPage + 1) % totalPages;
  updateDisplay();
  Serial.printf("📄 Page: %d/%d\n", currentPage + 1, totalPages);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📺 LCD Character Display");
  Serial.println("========================\n");
  
  // Initialize I2C
  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.printf("I2C: SDA on GPIO %d, SCL on GPIO %d\n", I2C_SDA, I2C_SCL);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  
  // Create custom characters
  lcd.createChar(0, charHeart);
  lcd.createChar(1, charThermometer);
  lcd.createChar(2, charWifi);
  
  Serial.printf("✅ LCD initialized (%dx%d at 0x%02X)\n", 
                LCD_COLUMNS, LCD_ROWS, LCD_ADDRESS);
  
  // Boot screen
  displayBootScreen();
  
  // Button pin
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  // Connect WiFi
  lcd.setCursor(0, 1);
  lcd.print("WiFi...");
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    lcd.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("✅ Connected: " + WiFi.localIP().toString());
    
    lcd.clear();
    centerText("Connected!", 0);
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
    delay(2000);
  } else {
    Serial.println("❌ WiFi failed");
    lcd.clear();
    centerText("WiFi Failed!", 0);
    delay(2000);
  }
  
  startTime = millis();
  
  Serial.println("\n📋 Controls:");
  Serial.println("   Press BOOT button to switch pages");
  Serial.println("   Serial: 'n' = next, 'a' = auto-scroll on/off\n");
  
  updateDisplay();
}

// ============ LOOP ============
void loop() {
  static bool lastButtonState = HIGH;
  static unsigned long scrollOffset = 0;
  
  // Auto page switching
  if (autoScroll && millis() - lastPageSwitch >= PAGE_SWITCH_MS) {
    lastPageSwitch = millis();
    nextPage();
  }
  
  // Manual page switch via button
  bool buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    delay(50);  // Debounce
    if (digitalRead(BUTTON_PIN) == LOW) {
      nextPage();
      lastPageSwitch = millis();
    }
  }
  lastButtonState = buttonState;
  
  // Update display content
  if (millis() - lastUpdate >= DISPLAY_UPDATE_MS) {
    lastUpdate = millis();
    updateDisplay();
    scrollOffset++;
  }
  
  // Serial commands
  if (Serial.available()) {
    char cmd = Serial.read();
    
    if (cmd == 'n' || cmd == 'N') {
      nextPage();
    }
    else if (cmd == 'a' || cmd == 'A') {
      autoScroll = !autoScroll;
      Serial.printf("Auto-scroll: %s\n", autoScroll ? "ON" : "OFF");
    }
    else if (cmd >= '1' && cmd <= '5') {
      currentPage = cmd - '1';
      updateDisplay();
      Serial.printf("Jump to page %d\n", currentPage + 1);
    }
  }
}

/*
 * WIRING:
 *   LCD I2C   ESP32
 *   -------   -----
 *   VCC    ── 5V
 *   GND    ── GND
 *   SDA    ── GPIO21
 *   SCL    ── GPIO22
 * 
 * FINDING I2C ADDRESS:
 * - Most common: 0x27 or 0x3F
 * - Use I2C scanner to find address
 * - Check PCF8574 chip markings
 * 
 * LCD SIZES:
 * - 16x2: 16 columns, 2 rows (most common)
 * - 20x4: 20 columns, 4 rows
 * - 16x4: 16 columns, 4 rows
 * 
 * TROUBLESHOOTING:
 * - No display: Check I2C address
 * - Backlight only: Adjust contrast pot on I2C board
 * - Garbled text: Check connections, baudrate
 * - Partial display: Power supply issue, use 5V
 * 
 * FEATURES:
 * - Custom characters (8 slots)
 * - Backlight control
 * - Cursor modes
 * - Scrolling text
 * - Auto-scroll or manual
 * 
 * APPLICATIONS:
 * - Status displays
 * - Sensor readouts
 * - Menu systems
 * - Data loggers
 * - Standalone devices
 */
