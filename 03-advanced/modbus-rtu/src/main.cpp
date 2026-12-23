/**
 * Modbus RTU Master (RS485)
 * Industrial protocol for PLCs and sensors
 * Uses MAX485/RS485 transceiver
 */

#include <Arduino.h>
#include <ModbusMaster.h>

#ifdef ESP32
  #define MODBUS_SERIAL Serial2
  #define RX_PIN 16
  #define TX_PIN 17
#elif defined(ESP8266)
  #include <SoftwareSerial.h>
  #define RX_PIN 4   // D2
  #define TX_PIN 5   // D1
  SoftwareSerial modbusSerial(RX_PIN, TX_PIN);
  #define MODBUS_SERIAL modbusSerial
#endif

// RS485 Direction Control Pin
#define DE_RE_PIN 4  // Driver Enable / Receiver Enable

// ============ CONFIGURATION ============
#define MODBUS_BAUD 9600
#define SLAVE_ID 1        // Modbus slave address

// ============ GLOBALS ============
ModbusMaster node;

// Prototypes (Arduino generates these for .ino sketches)
void preTransmission();
void postTransmission();
void readHoldingRegisters(uint16_t startAddress, uint16_t count);
void readInputRegisters(uint16_t startAddress, uint16_t count);
void readCoils(uint16_t startAddress, uint16_t count);
void writeSingleRegister(uint16_t address, uint16_t value);
void writeSingleCoil(uint16_t address, bool value);
void printModbusError(uint8_t error);
void readSDM120();
bool parseTwo(const String& cmd, long& first, long& second);

// Pre/Post transmission callbacks for RS485 direction control
void preTransmission() {
  digitalWrite(DE_RE_PIN, HIGH);  // Enable transmitter
}

void postTransmission() {
  digitalWrite(DE_RE_PIN, LOW);   // Enable receiver
}

// ============ READ FUNCTIONS ============
void readHoldingRegisters(uint16_t startAddress, uint16_t count) {
  Serial.printf("\n📖 Reading %d holding registers from address %d...\n", count, startAddress);
  
  uint8_t result = node.readHoldingRegisters(startAddress, count);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("✅ Success!");
    for (uint16_t i = 0; i < count; i++) {
      uint16_t value = node.getResponseBuffer(i);
      Serial.printf("   Register %d: %d (0x%04X)\n", startAddress + i, value, value);
    }
  } else {
    Serial.printf("❌ Error: 0x%02X\n", result);
    printModbusError(result);
  }
}

void readInputRegisters(uint16_t startAddress, uint16_t count) {
  Serial.printf("\n📖 Reading %d input registers from address %d...\n", count, startAddress);
  
  uint8_t result = node.readInputRegisters(startAddress, count);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("✅ Success!");
    for (uint16_t i = 0; i < count; i++) {
      uint16_t value = node.getResponseBuffer(i);
      Serial.printf("   Register %d: %d (0x%04X)\n", startAddress + i, value, value);
    }
  } else {
    Serial.printf("❌ Error: 0x%02X\n", result);
    printModbusError(result);
  }
}

void readCoils(uint16_t startAddress, uint16_t count) {
  Serial.printf("\n📖 Reading %d coils from address %d...\n", count, startAddress);
  
  uint8_t result = node.readCoils(startAddress, count);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("✅ Success!");
    for (uint16_t i = 0; i < count; i++) {
      bool value = (node.getResponseBuffer(i / 16) >> (i % 16)) & 1;
      Serial.printf("   Coil %d: %s\n", startAddress + i, value ? "ON" : "OFF");
    }
  } else {
    Serial.printf("❌ Error: 0x%02X\n", result);
    printModbusError(result);
  }
}

// ============ WRITE FUNCTIONS ============
void writeSingleRegister(uint16_t address, uint16_t value) {
  Serial.printf("\n✏️ Writing %d to register %d...\n", value, address);
  
  uint8_t result = node.writeSingleRegister(address, value);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("✅ Success!");
  } else {
    Serial.printf("❌ Error: 0x%02X\n", result);
    printModbusError(result);
  }
}

void writeSingleCoil(uint16_t address, bool value) {
  Serial.printf("\n✏️ Writing %s to coil %d...\n", value ? "ON" : "OFF", address);
  
  uint8_t result = node.writeSingleCoil(address, value ? 1 : 0);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("✅ Success!");
  } else {
    Serial.printf("❌ Error: 0x%02X\n", result);
    printModbusError(result);
  }
}

// ============ ERROR HANDLING ============
void printModbusError(uint8_t error) {
  switch (error) {
    case node.ku8MBIllegalFunction:
      Serial.println("   Illegal Function");
      break;
    case node.ku8MBIllegalDataAddress:
      Serial.println("   Illegal Data Address");
      break;
    case node.ku8MBIllegalDataValue:
      Serial.println("   Illegal Data Value");
      break;
    case node.ku8MBSlaveDeviceFailure:
      Serial.println("   Slave Device Failure");
      break;
    case node.ku8MBInvalidSlaveID:
      Serial.println("   Invalid Slave ID");
      break;
    case node.ku8MBInvalidFunction:
      Serial.println("   Invalid Function");
      break;
    case node.ku8MBResponseTimedOut:
      Serial.println("   Response Timeout");
      break;
    case node.ku8MBInvalidCRC:
      Serial.println("   Invalid CRC");
      break;
    default:
      Serial.println("   Unknown Error");
  }
}

// ============ EXAMPLE: Read SDM120 Energy Meter ============
void readSDM120() {
  Serial.println("\n⚡ Reading SDM120 Energy Meter...");
  
  // SDM120 Register Map (float32, 2 registers each)
  // 0x0000: Voltage (V)
  // 0x0006: Current (A)
  // 0x000C: Active Power (W)
  // 0x0012: Apparent Power (VA)
  // 0x0018: Reactive Power (VAr)
  // 0x001E: Power Factor
  // 0x0046: Frequency (Hz)
  // 0x0156: Total Active Energy (kWh)
  
  uint8_t result;
  
  // Read Voltage (address 0, 2 registers for float32)
  result = node.readInputRegisters(0x0000, 2);
  if (result == node.ku8MBSuccess) {
    uint32_t raw = ((uint32_t)node.getResponseBuffer(0) << 16) | node.getResponseBuffer(1);
    float voltage = *((float*)&raw);
    Serial.printf("   Voltage: %.1f V\n", voltage);
  }
  
  // Read Current
  result = node.readInputRegisters(0x0006, 2);
  if (result == node.ku8MBSuccess) {
    uint32_t raw = ((uint32_t)node.getResponseBuffer(0) << 16) | node.getResponseBuffer(1);
    float current = *((float*)&raw);
    Serial.printf("   Current: %.2f A\n", current);
  }
  
  // Read Power
  result = node.readInputRegisters(0x000C, 2);
  if (result == node.ku8MBSuccess) {
    uint32_t raw = ((uint32_t)node.getResponseBuffer(0) << 16) | node.getResponseBuffer(1);
    float power = *((float*)&raw);
    Serial.printf("   Power: %.1f W\n", power);
  }
  
  // Read Total Energy
  result = node.readInputRegisters(0x0156, 2);
  if (result == node.ku8MBSuccess) {
    uint32_t raw = ((uint32_t)node.getResponseBuffer(0) << 16) | node.getResponseBuffer(1);
    float energy = *((float*)&raw);
    Serial.printf("   Total Energy: %.2f kWh\n", energy);
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🏭 Modbus RTU Master");
  Serial.println("====================\n");
  
  // Initialize RS485 direction control
  pinMode(DE_RE_PIN, OUTPUT);
  digitalWrite(DE_RE_PIN, LOW);  // Start in receive mode
  
  // Initialize Modbus Serial
  #ifdef ESP32
    MODBUS_SERIAL.begin(MODBUS_BAUD, SERIAL_8N1, RX_PIN, TX_PIN);
  #else
    MODBUS_SERIAL.begin(MODBUS_BAUD);
  #endif
  
  // Initialize ModbusMaster
  node.begin(SLAVE_ID, MODBUS_SERIAL);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);
  
  Serial.printf("✅ Modbus initialized\n");
  Serial.printf("   Slave ID: %d\n", SLAVE_ID);
  Serial.printf("   Baud Rate: %d\n", MODBUS_BAUD);
  
  Serial.println("\n📋 Commands:");
  Serial.println("   rh <addr> <count> - Read holding registers");
  Serial.println("   ri <addr> <count> - Read input registers");
  Serial.println("   rc <addr> <count> - Read coils");
  Serial.println("   wh <addr> <value> - Write holding register");
  Serial.println("   wc <addr> <0/1>   - Write coil");
  Serial.println("   sdm               - Read SDM120 meter\n");
}

// ============ COMMAND PARSING ============
#define MAX_LINE 64
#define MAX_READ_REGISTERS 64   // ModbusMaster keeps only this many
#define MAX_READ_COILS 1024     // the same 64 registers, 16 coils each

// Collects typed characters and returns true once a whole line is in `line`. It never gives up
// waiting for Enter, so a pause while typing cannot send half a number.
bool readLine(String& line) {
  static String buffer;
  static bool bad = false;  // too long, or holds a zero byte that would cut a number short
  
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (c != '\0' && buffer.length() < MAX_LINE) buffer += c;
      else bad = true;
      continue;
    }
    line = buffer;
    bool usable = !bad;
    buffer = "";
    bad = false;
    if (!usable) Serial.println("❌ Not sent. Line too long or garbled");
    else if (line.length() > 0) return true;
  }
  return false;
}

// Reads "<command> <register> <number>". False unless there are exactly two decimal numbers
// and the register is a valid Modbus address, so a mistyped command never reaches the bus.
bool parseTwo(const String& cmd, long& first, long& second) {
  char extra;
  return sscanf(cmd.c_str(), "%*s %ld%*[ \t]%ld %c", &first, &second, &extra) == 2
      && first >= 0 && first <= 65535;
}

// ============ LOOP ============
void loop() {
  // Handle Serial commands
  String cmd;
  if (readLine(cmd)) {
    cmd.trim();
    long addr, number;
    
    if (cmd.startsWith("rh ")) {
      if (parseTwo(cmd, addr, number) && number >= 1 && number <= MAX_READ_REGISTERS) readHoldingRegisters(addr, number);
      else Serial.println("❌ Not sent. Use: rh <addr> <count>, in decimal, count 1 to 64");
    }
    else if (cmd.startsWith("ri ")) {
      if (parseTwo(cmd, addr, number) && number >= 1 && number <= MAX_READ_REGISTERS) readInputRegisters(addr, number);
      else Serial.println("❌ Not sent. Use: ri <addr> <count>, in decimal, count 1 to 64");
    }
    else if (cmd.startsWith("rc ")) {
      if (parseTwo(cmd, addr, number) && number >= 1 && number <= MAX_READ_COILS) readCoils(addr, number);
      else Serial.println("❌ Not sent. Use: rc <addr> <count>, in decimal, count 1 to 1024");
    }
    else if (cmd.startsWith("wh ")) {
      // Negative values are allowed for signed registers
      if (parseTwo(cmd, addr, number) && number >= -32768 && number <= 65535) writeSingleRegister(addr, number);
      else Serial.println("❌ Not sent. Use: wh <addr> <value>, in decimal");
    }
    else if (cmd.startsWith("wc ")) {
      if (parseTwo(cmd, addr, number) && (number == 0 || number == 1)) writeSingleCoil(addr, number == 1);
      else Serial.println("❌ Not sent. Use: wc <addr> <0/1>, in decimal");
    }
    else if (cmd == "sdm") {
      readSDM120();
    }
  }
  
  delay(100);
}
