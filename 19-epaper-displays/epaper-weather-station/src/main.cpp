#include <Arduino.h>
// LAYOUT EXAMPLE ONLY: the weather below is fixed text. There is no Wi-Fi and no weather service in this sketch
// GxEPD2 E-Paper Library
#include <GxEPD2_BW.h>
#include <Fonts/FreeMonoBold9pt7b.h>

// Display selection: 2.9 inch Black/White
GxEPD2_BW<GxEPD2_290, GxEPD2_290::HEIGHT> display(GxEPD2_290(/*CS=5*/ 5, /*DC=17*/ 17, /*RST=16*/ 16, /*BUSY=4*/ 4));

void setup() {
  Serial.begin(115200);
  display.init(115200);

  Serial.println("Showing example text, not real weather...");

  display.setRotation(1);
  display.setFont(&FreeMonoBold9pt7b);
  display.setTextColor(GxEPD_BLACK);
  
  // Full Window Update
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setCursor(0, 20);
    display.print("London, UK");
    
    display.setCursor(0, 50);
    display.setTextSize(2);
    display.print("15 degC");
    display.setTextSize(1);
    
    display.setCursor(0, 90);
    display.print("Example, not live");
  } while (display.nextPage());
  
  Serial.println("Done. Deep Sleep advisable now.");
}

void loop() {
}
