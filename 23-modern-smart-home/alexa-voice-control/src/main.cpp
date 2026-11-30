#include <Arduino.h>
#include <WiFi.h>
#include "fauxmoESP.h"

// Alexa Voice Control (Belkin WeMo Emulation)
// "Alexa, turn on Kitchen Light"

fauxmoESP fauxmo;
#define LED_PIN 2

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  
  // WiFi Setup (Omitted for brevity)
  
  fauxmo.createServer(true);
  fauxmo.setPort(80);
  fauxmo.enable(true);
  
  // Add Device
  fauxmo.addDevice("Kitchen Light");
  
  fauxmo.onSetState([](unsigned char device_id, const char * device_name, bool state, unsigned char value) {
      Serial.printf("Device #%d (%s) state: %s value: %d\n", device_id, device_name, state ? "ON" : "OFF", value);
      if (strcmp(device_name, "Kitchen Light") == 0) {
          digitalWrite(LED_PIN, state ? HIGH : LOW);
      }
  });
}

void loop() {
  fauxmo.handle();
}
