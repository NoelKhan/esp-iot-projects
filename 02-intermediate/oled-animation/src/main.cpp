/**
 * OLED Animation Display
 * 128x64 SSD1306, sprite animation
 * Scrolling text, graphics effects
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Sprite position
int spriteX = 0;
int spriteY = 32;
int velocityX = 2;
int velocityY = 1;

// Animation frame
int frame = 0;

void drawBall() {
  display.fillCircle(spriteX, spriteY, 5, SSD1306_WHITE);
}

void drawBouncingBall() {
  spriteX += velocityX;
  spriteY += velocityY;
  
  if (spriteX <= 5 || spriteX >= SCREEN_WIDTH - 5) velocityX = -velocityX;
  if (spriteY <= 5 || spriteY >= SCREEN_HEIGHT - 5) velocityY = -velocityY;
  
  drawBall();
}

void drawScrollingText() {
  static int x = SCREEN_WIDTH;
  
  display.setTextSize(2);
  display.setCursor(x, 24);
  display.print("ESP32 IoT");
  
  x -= 2;
  if (x < -120) x = SCREEN_WIDTH;
}

void drawProgressBar(int percent) {
  int width = (SCREEN_WIDTH - 20) * percent / 100;
  display.drawRect(10, 30, SCREEN_WIDTH - 20, 10, SSD1306_WHITE);
  display.fillRect(10, 30, width, 10, SSD1306_WHITE);
  
  display.setTextSize(1);
  display.setCursor(50, 15);
  display.print(percent);
  display.print("%");
}

void drawSineWave() {
  static float phase = 0;
  
  for (int x = 0; x < SCREEN_WIDTH; x++) {
    int y = 32 + 20 * sin((x + phase) * 0.1);
    display.drawPixel(x, y, SSD1306_WHITE);
  }
  
  phase += 0.5;
  if (phase > 360) phase = 0;
}

void drawStarfield() {
  static int stars[20][3];  // x, y, speed
  static bool init = false;
  
  if (!init) {
    for (int i = 0; i < 20; i++) {
      stars[i][0] = random(SCREEN_WIDTH);
      stars[i][1] = random(SCREEN_HEIGHT);
      stars[i][2] = random(1, 4);
    }
    init = true;
  }
  
  for (int i = 0; i < 20; i++) {
    display.drawPixel(stars[i][0], stars[i][1], SSD1306_WHITE);
    
    stars[i][0] -= stars[i][2];
    if (stars[i][0] < 0) {
      stars[i][0] = SCREEN_WIDTH;
      stars[i][1] = random(SCREEN_HEIGHT);
    }
  }
}

void drawSpinner() {
  static int angle = 0;
  int cx = 64, cy = 32, radius = 20;
  
  for (int i = 0; i < 8; i++) {
    int a = angle + i * 45;
    int x = cx + cos(a * PI / 180) * radius;
    int y = cy + sin(a * PI / 180) * radius;
    int size = 8 - i;
    display.fillCircle(x, y, size, SSD1306_WHITE);
  }
  
  angle += 10;
  if (angle >= 360) angle = 0;
}

void drawMenu() {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Animations:");
  display.println("1. Bouncing Ball");
  display.println("2. Scrolling Text");
  display.println("3. Progress Bar");
  display.println("4. Sine Wave");
  display.println("5. Starfield");
  display.println("6. Spinner");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n📺 OLED Animation\n");
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("❌ OLED not found!");
    while (1);
  }
  
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20);
  display.println("ESP32");
  display.setCursor(10, 40);
  display.println("OLED");
  display.display();
  delay(2000);
  
  Serial.println("✅ OLED ready");
  Serial.println("Animations cycling...\n");
}

void loop() {
  display.clearDisplay();
  
  int animation = (millis() / 5000) % 6;  // Change every 5 seconds
  
  switch (animation) {
    case 0:
      drawBouncingBall();
      break;
    case 1:
      drawScrollingText();
      break;
    case 2:
      drawProgressBar((millis() % 5000) / 50);
      break;
    case 3:
      drawSineWave();
      break;
    case 4:
      drawStarfield();
      break;
    case 5:
      drawSpinner();
      break;
  }
  
  display.display();
  delay(30);  // ~30 FPS
}

/*
 * SSD1306 OLED:
 * - 128x64 resolution
 * - Monochrome (white/blue/yellow)
 * - I2C interface
 * - Low power
 * 
 * WIRING:
 * VCC → 3.3V
 * GND → GND
 * SDA → GPIO21
 * SCL → GPIO22
 * 
 * I2C ADDRESS:
 * - 0x3C (most common)
 * - 0x3D (alternative)
 * 
 * GRAPHICS:
 * - Pixels, lines, shapes
 * - Text (multiple sizes)
 * - Bitmaps
 * - Sprites
 * - Animations
 * 
 * PERFORMANCE:
 * - Update rate: ~30 FPS
 * - Clear before draw
 * - Partial updates possible
 * - Double buffering
 * 
 * ANIMATIONS:
 * 1. Bouncing ball with physics
 * 2. Scrolling text ticker
 * 3. Progress bar loading
 * 4. Sine wave oscillation
 * 5. Starfield parallax
 * 6. Rotating spinner
 * 
 * APPLICATIONS:
 * - Status displays
 * - Sensor dashboards
 * - Menu systems
 * - Games
 * - Weather stations
 * - Clock displays
 * - Music visualizers
 */
