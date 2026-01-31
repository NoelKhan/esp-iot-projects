/**
 * NeoPixel/WS2812B LED Strip Controller
 * Create amazing lighting effects!
 */

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

// ============ CONFIGURATION ============
#define LED_PIN 5        // Data pin
#define NUM_LEDS 30      // Number of LEDs in strip
#define BRIGHTNESS 50    // 0-255

// ============ NEOPIXEL OBJECT ============
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// ============ EFFECTS ============

// Rainbow cycle
void rainbow(int wait) {
  for (long firstPixelHue = 0; firstPixelHue < 65536; firstPixelHue += 256) {
    for (int i = 0; i < strip.numPixels(); i++) {
      int pixelHue = firstPixelHue + (i * 65536L / strip.numPixels());
      strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(pixelHue)));
    }
    strip.show();
    delay(wait);
  }
}

// Theater chase
void theaterChase(uint32_t color, int wait) {
  for (int a = 0; a < 10; a++) {
    for (int b = 0; b < 3; b++) {
      strip.clear();
      for (int c = b; c < strip.numPixels(); c += 3) {
        strip.setPixelColor(c, color);
      }
      strip.show();
      delay(wait);
    }
  }
}

// Color wipe
void colorWipe(uint32_t color, int wait) {
  for (int i = 0; i < strip.numPixels(); i++) {
    strip.setPixelColor(i, color);
    strip.show();
    delay(wait);
  }
}

// Breathing effect
void breathe(uint32_t color, int wait) {
  // Fade in
  for (int brightness = 0; brightness < 255; brightness += 5) {
    for (int i = 0; i < strip.numPixels(); i++) {
      uint8_t r = ((color >> 16) & 0xFF) * brightness / 255;
      uint8_t g = ((color >> 8) & 0xFF) * brightness / 255;
      uint8_t b = (color & 0xFF) * brightness / 255;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    strip.show();
    delay(wait);
  }
  
  // Fade out
  for (int brightness = 255; brightness > 0; brightness -= 5) {
    for (int i = 0; i < strip.numPixels(); i++) {
      uint8_t r = ((color >> 16) & 0xFF) * brightness / 255;
      uint8_t g = ((color >> 8) & 0xFF) * brightness / 255;
      uint8_t b = (color & 0xFF) * brightness / 255;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    strip.show();
    delay(wait);
  }
}

// Fire effect
void fire() {
  for (int i = 0; i < strip.numPixels(); i++) {
    int flicker = random(0, 150);
    int r = 226 - flicker;
    int g = 121 - flicker;
    int b = 35 - flicker;
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
  delay(random(50, 150));
}

// Meteor rain
void meteorRain(uint8_t red, uint8_t green, uint8_t blue, uint8_t meteorSize, 
                uint8_t meteorTrailDecay, bool randomDecay, int wait) {
  strip.clear();
  
  for (int i = 0; i < strip.numPixels() + strip.numPixels(); i++) {
    // Fade all LEDs
    for (int j = 0; j < strip.numPixels(); j++) {
      if ((!randomDecay) || (random(10) > 5)) {
        uint32_t color = strip.getPixelColor(j);
        uint8_t r = (color >> 16) & 0xFF;
        uint8_t g = (color >> 8) & 0xFF;
        uint8_t b = color & 0xFF;
        r = (r <= meteorTrailDecay) ? 0 : r - meteorTrailDecay;
        g = (g <= meteorTrailDecay) ? 0 : g - meteorTrailDecay;
        b = (b <= meteorTrailDecay) ? 0 : b - meteorTrailDecay;
        strip.setPixelColor(j, strip.Color(r, g, b));
      }
    }
    
    // Draw meteor
    for (int j = 0; j < meteorSize; j++) {
      if ((i - j < strip.numPixels()) && (i - j >= 0)) {
        strip.setPixelColor(i - j, strip.Color(red, green, blue));
      }
    }
    
    strip.show();
    delay(wait);
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n✨ NeoPixel LED Controller");
  Serial.println("=========================\n");
  Serial.printf("LEDs: %d, Pin: %d\n\n", NUM_LEDS, LED_PIN);
  
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show();  // Initialize all pixels to off
  
  Serial.println("🎨 Running effects...\n");
}

// ============ LOOP ============
void loop() {
  Serial.println("Effect: Color Wipe (Red)");
  colorWipe(strip.Color(255, 0, 0), 50);
  
  Serial.println("Effect: Color Wipe (Green)");
  colorWipe(strip.Color(0, 255, 0), 50);
  
  Serial.println("Effect: Color Wipe (Blue)");
  colorWipe(strip.Color(0, 0, 255), 50);
  
  Serial.println("Effect: Theater Chase");
  theaterChase(strip.Color(127, 127, 127), 50);
  
  Serial.println("Effect: Rainbow");
  rainbow(10);
  
  Serial.println("Effect: Breathing (Cyan)");
  breathe(strip.Color(0, 255, 255), 10);
  
  Serial.println("Effect: Fire");
  for (int i = 0; i < 100; i++) {
    fire();
  }
  
  Serial.println("Effect: Meteor Rain");
  meteorRain(255, 255, 255, 10, 64, true, 30);
  
  strip.clear();
  strip.show();
  delay(1000);
}
