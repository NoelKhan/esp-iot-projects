#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

// RGB Matrix HUB75 Example using I2S/DMA

/*
  Wiring (Refer to library docs for default pins on ESP32)
  R1, G1, B1, R2, G2, B2, A, B, C, D, E, CLK, LAT, OE
*/

MatrixPanel_I2S_DMA *dma_display = nullptr;

void setup() {
  HUB75_I2S_CFG mxconfig(
    64,   // Module width
    32,   // Module height
    1     // Chain length
  );

  dma_display = new MatrixPanel_I2S_DMA(mxconfig);
  dma_display->begin();
  dma_display->setBrightness8(32); // 0-255, keep it low for USB power
  dma_display->clearScreen();
  
  dma_display->fillScreenRGB888(255, 0, 0);
  delay(1000);
  dma_display->fillScreenRGB888(0, 255, 0);
  delay(1000);
  dma_display->fillScreenRGB888(0, 0, 255);
  delay(1000);
  
  dma_display->setTextColor(dma_display->color565(255, 255, 255));
  dma_display->setCursor(0, 0);
  dma_display->print("ESP32 HUB75");
}

void loop() {
  // Animation / update loop
}
