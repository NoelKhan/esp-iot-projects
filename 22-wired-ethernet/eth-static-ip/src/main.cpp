#include <Arduino.h>
#include <ETH.h>

// Static IP Configuration for Ethernet

IPAddress local_IP(192, 168, 1, 150);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns1(8, 8, 8, 8);

void setup() {
  Serial.begin(115200);
  
  ETH.begin();
  ETH.config(local_IP, gateway, subnet, dns1);
}

void loop() {}
