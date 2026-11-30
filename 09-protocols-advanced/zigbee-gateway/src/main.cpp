#include <Arduino.h>
// ESP32-H2 or ESP32-C6 is required for Zigbee (IEEE 802.15.4)
// This code assumes the Zigbee SDK for Arduino is available

void setup() {
  Serial.begin(115200);
#if defined(SOC_IEEE802154_SUPPORTED)
  Serial.println("Zigbee Radio Init...");
#else
  Serial.println("This chip does not support Zigbee (Use ESP32-C6/H2)");
#endif
}

void loop() {
}
