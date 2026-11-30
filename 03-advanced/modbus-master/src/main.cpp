/**
 * Modbus RTU Master
 * Industrial protocol for sensors/PLCs
 * RS485 communication
 */

#include <Arduino.h>
#include <ModbusMaster.h>
#include <SoftwareSerial.h>

#define RX_PIN 16
#define TX_PIN 17
#define DE_RE_PIN 4  // Driver Enable / Receiver Enable

SoftwareSerial modbusSerial(RX_PIN, TX_PIN);
ModbusMaster node;

void preTransmission() {
  digitalWrite(DE_RE_PIN, HIGH);  // Enable transmit
}

void postTransmission() {
  digitalWrite(DE_RE_PIN, LOW);  // Enable receive
}

void readHoldingRegisters(uint8_t slaveID, uint16_t address, uint16_t quantity) {
  node.begin(slaveID, modbusSerial);
  
  uint8_t result = node.readHoldingRegisters(address, quantity);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("✅ Read successful:");
    for (int i = 0; i < quantity; i++) {
      Serial.printf("  Register %d: %d (0x%04X)\n", 
        address + i, node.getResponseBuffer(i), node.getResponseBuffer(i));
    }
  } else {
    Serial.printf("❌ Error: 0x%02X\n", result);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n🏭 Modbus RTU Master\n");
  
  pinMode(DE_RE_PIN, OUTPUT);
  digitalWrite(DE_RE_PIN, LOW);
  
  modbusSerial.begin(9600);
  
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);
  
  Serial.println("✅ Modbus initialized");
  Serial.println("Reading from Slave ID 1...\n");
}

void loop() {
  readHoldingRegisters(1, 0, 10);  // Slave 1, address 0, 10 registers
  delay(5000);
}

/*
 * RS485 WIRING:
 * MAX485/MAX3485:
 * - RO → ESP32 RX (GPIO16)
 * - DI → ESP32 TX (GPIO17)
 * - DE/RE → GPIO4 (tied together)
 * - A → Modbus A (yellow)
 * - B → Modbus B (green)
 * - 120Ω termination resistor at ends
 * 
 * MODBUS FUNCTIONS:
 * 0x03: Read Holding Registers
 * 0x04: Read Input Registers
 * 0x06: Write Single Register
 * 0x10: Write Multiple Registers
 * 
 * INDUSTRIAL SENSORS:
 * - Temperature transmitters
 * - Pressure sensors
 * - Flow meters
 * - Energy meters
 * - PLCs
 * - VFDs (Variable Frequency Drives)
 * 
 * SETTINGS:
 * - Baud: 9600, 19200 (common)
 * - Parity: None, Even, Odd
 * - Stop bits: 1 or 2
 * - Slave ID: 1-247
 */
