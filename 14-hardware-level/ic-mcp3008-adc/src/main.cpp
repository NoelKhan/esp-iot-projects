#include <Arduino.h>
#include <Adafruit_MCP3008.h>

// MCP3008 SPI ADC
// 8-channel, 10-bit

Adafruit_MCP3008 adc;

#define CS_PIN 5

void setup() {
  Serial.begin(115200);
  // Software SPI
  adc.begin(CS_PIN); // Hardware SPI or (SCK, MOSI, MISO, CS) for software
}

void loop() {
  for (int i = 0; i < 8; i++) {
    Serial.print("Chan "); Serial.print(i); Serial.print(": ");
    Serial.print(adc.readADC(i)); Serial.print("\t");
  }
  Serial.println();
  delay(500);
}
