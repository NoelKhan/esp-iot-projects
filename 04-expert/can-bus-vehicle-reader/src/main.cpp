#include <Arduino.h>
#include <SPI.h>
#include <mcp_can.h>

// Pins for MCP2515
const int SPI_CS_PIN = 5;
const int CAN_INT_PIN = 4;

MCP_CAN CAN0(SPI_CS_PIN);     // Set CS pin

void setup() {
  Serial.begin(115200);
  while (!Serial);

  // Initialize CAN bus at 500kbps, 8MHz
  if (CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) == CAN_OK) {
    Serial.println("MCP2515 Initialized Successfully!");
  } else {
    Serial.println("Error Initializing MCP2515...");
    while (1);
  }

  // Set to normal mode to send and receive
  CAN0.setMode(MCP_NORMAL);
}

void loop() {
  // Check for incoming data
  if (!digitalRead(CAN_INT_PIN)) {
    long unsigned int rxId;
    unsigned char len = 0;
    unsigned char rxBuf[8];

    // Read data: len = data length, buf = data byte(s)
    CAN0.readMsgBuf(&rxId, &len, rxBuf);

    Serial.print("ID: 0x");
    Serial.print(rxId, HEX);
    Serial.print(" Data: ");
    for(int i = 0; i<len; i++) {
      if(rxBuf[i] < 0x10) Serial.print("0");
      Serial.print(rxBuf[i], HEX);
      Serial.print(" ");
    }
    Serial.println();
    
    // Example: Filter for Engine RPM (Standard OBDII PID 0x0C)
    // Real implementation requires sending a request first.
  }
}
