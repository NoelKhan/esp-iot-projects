#include <Arduino.h>
#include <SPI.h>
#include <ModbusMaster.h>

// RS485 Pins
const int MAX485_DE = 4;
const int MAX485_RE = 4; // Often tied together
const int RX_PIN = 16;
const int TX_PIN = 17;

ModbusMaster node;

void preTransmission() {
  digitalWrite(MAX485_DE, HIGH);
  digitalWrite(MAX485_RE, HIGH);
}

void postTransmission() {
  digitalWrite(MAX485_DE, LOW);
  digitalWrite(MAX485_RE, LOW);
}

void setup() {
  Serial.begin(115200);
  
  pinMode(MAX485_DE, OUTPUT);
  pinMode(MAX485_RE, OUTPUT);
  digitalWrite(MAX485_DE, LOW);
  digitalWrite(MAX485_RE, LOW);

  Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  
  node.begin(1, Serial2); // Slave ID 1
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);
  
  Serial.println("Modbus Master Ready");
}

void loop() {
  uint8_t result;
  
  // Read 2 registers starting at address 0x0000
  result = node.readHoldingRegisters(0x0000, 2);
  
  if (result == node.ku8MBSuccess) {
    Serial.print("Data: ");
    Serial.println(node.getResponseBuffer(0));
  } else {
    Serial.print("Error: ");
    Serial.println(result, HEX);
  }
  
  delay(1000);
}
