#include <Arduino.h>
#include <GxEPD2_BW.h>

// E-Paper Name Badge
// Static image display from byte array

GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT> display(GxEPD2_213_B74(5, 17, 16, 4));

// Bitmap data omitted
const unsigned char myLogo [] PROGMEM = { 0x00, 0xFF }; 

void setup() {
  display.init();
  display.setRotation(1);
  
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setCursor(10, 30);
    display.print("HELLO, MY NAME IS:");
    
    display.setCursor(10, 60);
    display.setTextSize(3);
    display.print("ESP32");
    
    // display.drawBitmap(...)
  } while (display.nextPage());
  
  display.powerOff();
}

void loop() {}
