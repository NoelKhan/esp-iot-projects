#include <Arduino.h>
#include <HomeSpan.h>

// Apple HomeKit using HomeSpan
// Native Home app control (No bridge needed)

struct DevLED : Service::LightBulb {
  int ledPin;
  SpanCharacteristic *power;
  
  DevLED(int pin) : Service::LightBulb() {
      ledPin = pin;
      pinMode(ledPin, OUTPUT);
      power = new Characteristic::On();
  }
  
  boolean update() {
      digitalWrite(ledPin, power->getNewVal());
      return true;
  }
};

void setup() {
  Serial.begin(115200);
  homeSpan.begin(Category::Lighting, "ESP32 Bridge");
  
  new SpanAccessory();
    new Service::AccessoryInformation();
      new Characteristic::Identify();
    new DevLED(2); // LED on GPIO 2
}

void loop() {
  homeSpan.poll();
}
