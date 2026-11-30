#include <Arduino.h>
#include <GxEPD2_BW.h>

GxEPD2_BW<GxEPD2_290, GxEPD2_290::HEIGHT> display(GxEPD2_290(5, 17, 16, 4));

int counter = 0;

void setup() {
  display.init();
  display.setRotation(1);
  display.setTextColor(GxEPD_BLACK);
  
  // Initial Full Clear
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setCursor(0, 20);
    display.print("Counter:");
  } while (display.nextPage());
}

void loop() {
  // Partial Update Window
  // Define a box where the number is
  uint16_t box_x = 80;
  uint16_t box_y = 0;
  uint16_t box_w = 50;
  uint16_t box_h = 30;
  
  display.setPartialWindow(box_x, box_y, box_w, box_h);
  
  display.firstPage();
  do {
    display.fillRect(box_x, box_y, box_w, box_h, GxEPD_WHITE);
    display.setCursor(box_x, box_y + 20);
    display.print(counter);
  } while (display.nextPage());
  
  counter++;
  delay(1000);
}
