# TFT Display Projects with ESP32

**Master color displays for IoT dashboards and interfaces**

ILI9341, ST7789, and advanced graphics programming!

---

## 📋 What is a TFT Display?

### TFT vs. OLED vs. LCD

| Type | Resolution | Colors | Power | Sunlight | Price | Best For |
|------|-----------|--------|-------|----------|-------|----------|
| **TFT LCD** | 240×320 typical | 65K-16M | Medium | ✅ Visible | $10-20 | IoT dashboards, menus |
| **OLED** | 128×64 typical | 1-16 colors | Low | ❌ Hard to see | $5-15 | Status displays, wearables |
| **E-Paper** | 200×200 typical | B&W or 3-color | Very low | ✅✅ Best | $20-40 | Battery devices, signs |

**TFT advantages**:
- Full color (photos, charts)
- Fast refresh (games, animations)
- Touch screen option
- Larger sizes (2.8" to 7")

---

## 🛠️ Popular TFT Displays

### 1. ILI9341 (2.8", 240×320) - Most Common

**Specs**:
- Resolution: 240×320 (76,800 pixels)
- Colors: 262K (18-bit) or 65K (16-bit RGB565)
- Interface: SPI or parallel
- Touch: Resistive touchscreen available
- Price: $12-18

**Best for**: General-purpose dashboards, menus, gauges

---

### 2. ST7789 (1.3"-2.4", 240×240 or 240×320)

**Specs**:
- Resolution: 240×240 (square) or 240×320
- Colors: 262K
- Interface: SPI only
- Faster than ILI9341 (50 FPS possible)
- Price: $8-15

**Best for**: Wearables (square screen), fast animations

---

### 3. ILI9488 (3.5", 320×480)

**Specs**:
- Resolution: 320×480 (153,600 pixels)
- Colors: 262K
- Interface: SPI or parallel
- Larger display
- Price: $18-28

**Best for**: Larger dashboards, home automation panels

---

### 4. ST7735 (1.8", 128×160) - Budget Option

**Specs**:
- Resolution: 128×160 (20,480 pixels)
- Colors: 65K
- Interface: SPI
- Very cheap
- Price: $5-10

**Best for**: Small projects, learning, budget builds

---

## 📐 Wiring ESP32 to TFT Display

### SPI Connection (ILI9341 Example)

**TFT Display pins**:

| TFT Pin | Function | ESP32 Pin | Notes |
|---------|----------|-----------|-------|
| VCC | Power | 3.3V or 5V | Check display voltage! |
| GND | Ground | GND | |
| SCK | SPI Clock | GPIO 18 | Default SPI SCK |
| MOSI | Data Out | GPIO 23 | Default SPI MOSI |
| CS | Chip Select | GPIO 5 | Any GPIO works |
| RESET | Reset | GPIO 4 | Any GPIO works |
| DC | Data/Command | GPIO 2 | Any GPIO works |
| LED | Backlight | 3.3V | Or PWM GPIO for dimming |
| MISO | Data In | GPIO 19 | Optional (for touch) |
| T_CS | Touch CS | GPIO 15 | If touchscreen |

**Wiring diagram**:

```
ESP32          TFT Display
------         -----------
3.3V --------> VCC
GND ---------> GND
GPIO 18 -----> SCK
GPIO 23 -----> MOSI
GPIO 19 -----> MISO (if touchscreen)
GPIO 5 ------> CS
GPIO 4 ------> RESET
GPIO 2 ------> DC
GPIO 15 -----> T_CS (if touchscreen)
```

---

## 🧩 Library: TFT_eSPI

### Why TFT_eSPI?

**Best library** for ESP32 TFT displays:
- ✅ Fast (hardware SPI, DMA support)
- ✅ Supports 20+ display types
- ✅ Smooth graphics (sprites, fonts)
- ✅ Anti-aliased fonts
- ✅ Touch support
- ✅ Active development

**Installation**:

1. Arduino IDE → Library Manager
2. Search "TFT_eSPI"
3. Install by Bodmer

---

### Configuration (User_Setup.h)

**Critical**: Edit `User_Setup.h` for your display!

**Location**: 
- Arduino: `Documents/Arduino/libraries/TFT_eSPI/User_Setup.h`
- PlatformIO: `.pio/libdeps/<env>/TFT_eSPI/User_Setup.h`

**Example for ILI9341**:

```cpp
// Define display driver
#define ILI9341_DRIVER

// Define ESP32 pins
#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   5
#define TFT_DC   2
#define TFT_RST  4

// Fonts to load (1, 2, 4, 6, 7, 8 recommended)
#define LOAD_GLCD   // Font 1 (small)
#define LOAD_FONT2  // Font 2 (small)
#define LOAD_FONT4  // Font 4 (medium)
#define LOAD_FONT6  // Font 6 (large)
#define LOAD_FONT7  // Font 7 (7-segment)
#define LOAD_FONT8  // Font 8 (huge)
#define LOAD_GFXFF  // FreeFonts

// SPI frequency (20-80 MHz)
#define SPI_FREQUENCY  40000000  // 40 MHz (safe)
```

---

## 💡 Project 1: Hello World TFT

### Basic Text Display

```cpp
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();  // Create display object

void setup() {
    tft.init();                     // Initialize display
    tft.setRotation(1);             // Landscape (0-3)
    tft.fillScreen(TFT_BLACK);      // Clear screen to black
    
    // Draw text
    tft.setTextColor(TFT_WHITE, TFT_BLACK);  // White text, black background
    tft.setTextSize(2);             // 2x size
    tft.setCursor(20, 100);         // Position (x, y)
    tft.println("Hello, ESP32!");
    
    // Draw colored text
    tft.setTextColor(TFT_CYAN);
    tft.setTextSize(3);
    tft.setCursor(40, 140);
    tft.println("TFT Display");
}

void loop() {
    // Nothing
}
```

**Output**: "Hello, ESP32!" in white, "TFT Display" in cyan

---

### Screen Rotation

```cpp
tft.setRotation(0);  // Portrait (240×320)
tft.setRotation(1);  // Landscape (320×240)
tft.setRotation(2);  // Portrait inverted
tft.setRotation(3);  // Landscape inverted
```

---

### Colors (RGB565 Format)

**Predefined colors**:

```cpp
TFT_BLACK       TFT_NAVY        TFT_DARKGREEN
TFT_DARKCYAN    TFT_MAROON      TFT_PURPLE
TFT_OLIVE       TFT_LIGHTGREY   TFT_DARKGREY
TFT_BLUE        TFT_GREEN       TFT_CYAN
TFT_RED         TFT_MAGENTA     TFT_YELLOW
TFT_WHITE       TFT_ORANGE      TFT_GREENYELLOW
TFT_PINK        TFT_SKYBLUE     TFT_VIOLET
```

**Custom colors** (RGB565):

```cpp
// RGB888 (8-bit each) → RGB565 (5-6-5 bits)
uint16_t color = tft.color565(255, 128, 64);  // Orange
```

---

## 📊 Project 2: Weather Dashboard

### Display Temperature, Humidity, Time

```cpp
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

TFT_eSPI tft = TFT_eSPI();

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
const char* apiKey = "YOUR_OPENWEATHER_API_KEY";
const char* city = "London";

// Variables
float temperature = 0;
int humidity = 0;
String weatherDesc = "";
String currentTime = "";

void setup() {
    Serial.begin(115200);
    
    // Initialize display
    tft.init();
    tft.setRotation(1);  // Landscape
    tft.fillScreen(TFT_BLACK);
    
    // Connect WiFi
    WiFi.begin(ssid, password);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextSize(2);
    tft.setCursor(40, 100);
    tft.println("Connecting WiFi...");
    
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
    }
    
    tft.fillScreen(TFT_BLACK);
    tft.setCursor(60, 100);
    tft.println("WiFi Connected!");
    delay(1000);
    
    // Configure time (NTP)
    configTime(0, 0, "pool.ntp.org");
    setenv("TZ", "GMT0BST,M3.5.0/1,M10.5.0", 1);
    tzset();
    
    // Draw initial UI
    drawUI();
}

void loop() {
    // Update weather every 10 minutes
    static unsigned long lastWeatherUpdate = 0;
    if (millis() - lastWeatherUpdate > 600000 || lastWeatherUpdate == 0) {
        getWeather();
        lastWeatherUpdate = millis();
    }
    
    // Update time every second
    static unsigned long lastTimeUpdate = 0;
    if (millis() - lastTimeUpdate > 1000 || lastTimeUpdate == 0) {
        updateTime();
        lastTimeUpdate = millis();
    }
    
    // Update display
    updateDisplay();
    
    delay(1000);
}

void drawUI() {
    tft.fillScreen(TFT_BLACK);
    
    // Header
    tft.fillRect(0, 0, 320, 40, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(3);
    tft.setCursor(80, 10);
    tft.println("Weather");
    
    // Dividers
    tft.drawLine(0, 40, 320, 40, TFT_WHITE);
    tft.drawLine(160, 40, 160, 240, TFT_DARKGREY);
}

void getWeather() {
    if (WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        String url = "http://api.openweathermap.org/data/2.5/weather?q=" + 
                     String(city) + "&appid=" + String(apiKey) + "&units=metric";
        
        http.begin(url);
        int httpCode = http.GET();
        
        if (httpCode > 0) {
            String payload = http.getString();
            
            // Parse JSON
            StaticJsonDocument<1024> doc;
            deserializeJson(doc, payload);
            
            temperature = doc["main"]["temp"];
            humidity = doc["main"]["humidity"];
            weatherDesc = doc["weather"][0]["description"].as<String>();
            
            Serial.printf("Temp: %.1f°C, Humidity: %d%%, Weather: %s\n", 
                          temperature, humidity, weatherDesc.c_str());
        }
        
        http.end();
    }
}

void updateTime() {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        char buffer[20];
        strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
        currentTime = String(buffer);
    }
}

void updateDisplay() {
    // Temperature (left side)
    tft.fillRect(10, 60, 140, 80, TFT_BLACK);
    tft.setTextColor(TFT_CYAN);
    tft.setTextSize(2);
    tft.setCursor(30, 70);
    tft.println("Temperature");
    
    tft.setTextColor(TFT_YELLOW);
    tft.setTextSize(4);
    tft.setCursor(30, 100);
    tft.printf("%.1f", temperature);
    tft.setTextSize(2);
    tft.println("C");
    
    // Humidity (right side)
    tft.fillRect(170, 60, 140, 80, TFT_BLACK);
    tft.setTextColor(TFT_GREEN);
    tft.setTextSize(2);
    tft.setCursor(190, 70);
    tft.println("Humidity");
    
    tft.setTextColor(TFT_YELLOW);
    tft.setTextSize(4);
    tft.setCursor(200, 100);
    tft.printf("%d", humidity);
    tft.setTextSize(2);
    tft.println("%");
    
    // Weather description (bottom left)
    tft.fillRect(10, 160, 140, 60, TFT_BLACK);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(20, 170);
    tft.println(weatherDesc);
    
    // Time (bottom right)
    tft.fillRect(170, 160, 140, 60, TFT_BLACK);
    tft.setTextColor(TFT_ORANGE);
    tft.setTextSize(3);
    tft.setCursor(180, 175);
    tft.println(currentTime);
}
```

**Output**:
- Top: "Weather" header in blue
- Left: Temperature in large yellow text
- Right: Humidity in large yellow text
- Bottom left: Weather description
- Bottom right: Current time (updates every second)

---

## 🎨 Graphics Functions

### Drawing Shapes

```cpp
// Pixel
tft.drawPixel(x, y, color);

// Lines
tft.drawLine(x0, y0, x1, y1, color);
tft.drawFastVLine(x, y, h, color);  // Vertical line (faster)
tft.drawFastHLine(x, y, w, color);  // Horizontal line (faster)

// Rectangles
tft.drawRect(x, y, w, h, color);          // Outline
tft.fillRect(x, y, w, h, color);          // Filled
tft.drawRoundRect(x, y, w, h, r, color);  // Rounded corners
tft.fillRoundRect(x, y, w, h, r, color);

// Circles
tft.drawCircle(x, y, r, color);           // Outline
tft.fillCircle(x, y, r, color);           // Filled

// Triangles
tft.drawTriangle(x0, y0, x1, y1, x2, y2, color);
tft.fillTriangle(x0, y0, x1, y1, x2, y2, color);
```

---

### Example: Colorful Circles

```cpp
void drawColorfulCircles() {
    tft.fillScreen(TFT_BLACK);
    
    for (int i = 0; i < 50; i++) {
        int x = random(0, 320);
        int y = random(0, 240);
        int r = random(10, 40);
        uint16_t color = random(0xFFFF);  // Random color
        
        tft.fillCircle(x, y, r, color);
        delay(100);
    }
}
```

---

## 📈 Project 3: Real-Time Sensor Graph

### Plot Temperature Over Time

```cpp
#include <TFT_eSPI.h>
#include <DHT.h>

TFT_eSPI tft = TFT_eSPI();
DHT dht(4, DHT22);  // DHT22 on GPIO 4

#define GRAPH_X 20
#define GRAPH_Y 60
#define GRAPH_W 280
#define GRAPH_H 150

float tempHistory[280];  // 280 data points (width of graph)
int dataIndex = 0;

void setup() {
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    
    dht.begin();
    
    // Draw axes
    drawAxes();
}

void loop() {
    // Read sensor
    float temp = dht.readTemperature();
    
    if (!isnan(temp)) {
        // Add to history
        tempHistory[dataIndex] = temp;
        dataIndex = (dataIndex + 1) % GRAPH_W;
        
        // Redraw graph
        drawGraph();
        
        // Display current temp
        displayCurrentTemp(temp);
    }
    
    delay(1000);  // Update every second
}

void drawAxes() {
    // X-axis
    tft.drawFastHLine(GRAPH_X, GRAPH_Y + GRAPH_H, GRAPH_W, TFT_WHITE);
    
    // Y-axis
    tft.drawFastVLine(GRAPH_X, GRAPH_Y, GRAPH_H, TFT_WHITE);
    
    // Labels
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.setCursor(5, GRAPH_Y - 10);
    tft.println("35C");
    tft.setCursor(5, GRAPH_Y + GRAPH_H - 5);
    tft.println("15C");
}

void drawGraph() {
    // Clear graph area
    tft.fillRect(GRAPH_X + 1, GRAPH_Y + 1, GRAPH_W - 1, GRAPH_H - 1, TFT_BLACK);
    
    // Draw grid lines
    for (int i = 0; i < 5; i++) {
        int y = GRAPH_Y + (GRAPH_H / 5) * i;
        tft.drawFastHLine(GRAPH_X, y, GRAPH_W, TFT_DARKGREY);
    }
    
    // Plot data
    for (int i = 0; i < GRAPH_W - 1; i++) {
        int idx1 = (dataIndex + i) % GRAPH_W;
        int idx2 = (dataIndex + i + 1) % GRAPH_W;
        
        float temp1 = tempHistory[idx1];
        float temp2 = tempHistory[idx2];
        
        if (temp1 > 0 && temp2 > 0) {
            // Map temperature (15-35°C) to Y coordinate
            int y1 = map(temp1 * 10, 150, 350, GRAPH_Y + GRAPH_H, GRAPH_Y);
            int y2 = map(temp2 * 10, 150, 350, GRAPH_Y + GRAPH_H, GRAPH_Y);
            
            tft.drawLine(GRAPH_X + i, y1, GRAPH_X + i + 1, y2, TFT_CYAN);
        }
    }
}

void displayCurrentTemp(float temp) {
    // Clear previous value
    tft.fillRect(100, 10, 120, 30, TFT_BLACK);
    
    // Display new value
    tft.setTextColor(TFT_YELLOW);
    tft.setTextSize(3);
    tft.setCursor(100, 15);
    tft.printf("%.1f C", temp);
}
```

**Output**:
- Real-time line graph of temperature
- Scrolls left as new data arrives
- Current temperature displayed at top

---

## 🖼️ Advanced: Display Images

### Convert Image to C Array

**Tool**: LCD Image Converter (online or software)

**Steps**:

1. Prepare image (resize to fit display, e.g., 100×100)
2. Convert to RGB565 format
3. Export as C array

**Example** (100×100 image):

```cpp
const uint16_t logoImage[10000] PROGMEM = {
    0x0000, 0x0000, 0xFFFF, 0xFFFF, ...  // 10,000 pixels
};

void drawLogo() {
    tft.pushImage(110, 70, 100, 100, logoImage);
}
```

---

### Load Image from SD Card

```cpp
#include <TFT_eSPI.h>
#include <SD.h>
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();

void setup() {
    tft.init();
    tft.setRotation(1);
    
    // Initialize SD card
    if (!SD.begin()) {
        tft.println("SD card failed!");
        return;
    }
    
    // Display image
    drawJpeg("/photo.jpg", 0, 0);
}

void drawJpeg(const char *filename, int x, int y) {
    // Use TJpg_Decoder library
    TJpgDec.drawFsJpg(x, y, filename);
}
```

**Library**: TJpg_Decoder (Arduino Library Manager)

---

## ⚡ Performance Optimization

### Sprites (Off-Screen Rendering)

**Why sprites?**:
- Render to memory, then push to screen (faster)
- Prevents flicker
- Smooth animations

**Example**:

```cpp
TFT_eSprite sprite = TFT_eSprite(&tft);

void setup() {
    tft.init();
    
    // Create sprite (width, height)
    sprite.createSprite(100, 100);
}

void loop() {
    // Draw to sprite (off-screen)
    sprite.fillSprite(TFT_BLACK);
    sprite.setTextColor(TFT_WHITE);
    sprite.drawString("Frame " + String(millis()), 10, 40);
    
    // Push sprite to screen (fast!)
    sprite.pushSprite(110, 70);
    
    delay(50);
}
```

**Result**: Flicker-free updates

---

### DMA (Direct Memory Access)

**Enable DMA** for ultra-fast transfers:

```cpp
// In User_Setup.h
#define DMA_ENABLE

// In code
tft.initDMA();
```

**Result**: 2-3x faster screen updates (40+ FPS possible)

---

## 📚 Resources

**Libraries**:
- **TFT_eSPI** (by Bodmer) - Best for ESP32
- **Adafruit_ILI9341** - Alternative
- **LovyanGFX** - Fastest (Japanese docs)

**YouTube**:
- Volos Projects (TFT tutorials)
- Random Nerd Tutorials (ESP32 + TFT)
- Andreas Spiess (IoT displays)

**Documentation**:
- TFT_eSPI GitHub: https://github.com/Bodmer/TFT_eSPI
- Bodmer's examples: Included in library

---

**🖥️ Build beautiful color interfaces for your IoT projects!** 🎨
