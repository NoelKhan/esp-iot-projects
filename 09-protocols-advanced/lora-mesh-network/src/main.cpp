#include <Arduino.h>
#include <RHMesh.h>
#include <RH_RF95.h>
#include <SPI.h>

// RFM95 / SX127x Pinout
#define RFM95_CS 5
#define RFM95_RST 14
#define RFM95_INT 2

// SENDER ONLY: it sends from address 1 to address 2. The node with address 2, which has to receive and confirm the
// messages with manager.recvfromAck(), is not part of this project. Without it every message ends in "Routing failed"
#define CLIENT_ADDRESS 1
#define SERVER_ADDRESS 2

RH_RF95 rf95(RFM95_CS, RFM95_INT);
RHMesh manager(rf95, CLIENT_ADDRESS);

void setup() {
  Serial.begin(115200);
  pinMode(RFM95_RST, OUTPUT);
  digitalWrite(RFM95_RST, HIGH);

  // Sending without a radio could wait forever
  while (!manager.init()) {
    Serial.println("LoRa Mesh Init Failed, check the wiring. Trying again in 5 seconds");
    delay(5000);
  }
    
  rf95.setFrequency(915.0);
  rf95.setTxPower(23, false);
}

void loop() {
  // Send message to server via Mesh
  uint8_t data[] = "Hello Mesh";
  if (manager.sendtoWait(data, sizeof(data), SERVER_ADDRESS) == RH_ROUTER_ERROR_NONE) {
    Serial.println("Sent!");
  } else {
    Serial.println("Routing failed (is a receiver with address 2 running?)");
  }
  delay(5000);
}
