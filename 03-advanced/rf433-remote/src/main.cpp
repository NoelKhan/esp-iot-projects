/**
 * RF 433MHz Remote Control
 * Wireless switches, outlets, garage doors
 * Record and replay RF codes
 */

#include <Arduino.h>
#include <RCSwitch.h>

#define RF_RECV_PIN 4
#define RF_SEND_PIN 2

RCSwitch mySwitch = RCSwitch();

// Saved codes
unsigned long savedCodes[10];
int savedBits[10];
int codeCount = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n📡 RF 433MHz Remote\n");
  
  // Receiver
  mySwitch.enableReceive(digitalPinToInterrupt(RF_RECV_PIN));
  
  // Transmitter
  mySwitch.enableTransmit(RF_SEND_PIN);
  mySwitch.setProtocol(1);  // Try 1-7 if not working
  mySwitch.setPulseLength(350);
  
  Serial.println("✅ RF Receiver ready");
  Serial.println("📌 Press your 433MHz remote buttons\n");
}

void loop() {
  // Receive codes
  if (mySwitch.available()) {
    unsigned long code = mySwitch.getReceivedValue();
    
    if (code != 0) {
      int bits = mySwitch.getReceivedBitlength();
      int protocol = mySwitch.getReceivedProtocol();
      
      Serial.println("📥 Received RF Code:");
      Serial.println("  Code: " + String(code));
      Serial.println("  Bits: " + String(bits));
      Serial.println("  Protocol: " + String(protocol));
      Serial.println("  Binary: " + String(code, BIN));
      
      // Save code
      if (codeCount < 10) {
        savedCodes[codeCount] = code;
        savedBits[codeCount] = bits;
        codeCount++;
        Serial.println("💾 Saved as code #" + String(codeCount) + "\n");
      }
    }
    
    mySwitch.resetAvailable();
  }
  
  // Serial commands
  if (Serial.available()) {
    char cmd = Serial.read();
    
    if (cmd >= '1' && cmd <= '9') {
      int idx = cmd - '1';
      if (idx < codeCount) {
        Serial.println("📤 Sending code #" + String(idx + 1));
        mySwitch.send(savedCodes[idx], savedBits[idx]);
        delay(100);
      }
    } else if (cmd == 'l') {
      Serial.println("\n📋 Saved Codes:");
      for (int i = 0; i < codeCount; i++) {
        Serial.println("  #" + String(i + 1) + ": " + String(savedCodes[i]) + " (" + String(savedBits[i]) + " bits)");
      }
      Serial.println();
    } else if (cmd == 't') {
      // Test transmission
      Serial.println("📤 Test transmission...");
      for (int i = 0; i < 5; i++) {
        mySwitch.send(1234567, 24);
        delay(500);
      }
    }
  }
  
  delay(10);
}

/*
 * HARDWARE:
 * - Receiver: MX-RM-5V, RXB6, XY-MK-5V
 * - Transmitter: FS1000A, MX-FS-03V
 * - Antenna: 17.3cm wire (1/4 wavelength)
 * 
 * POWER:
 * - Receiver: 5V
 * - Transmitter: 5V or 12V (more power = more range)
 * 
 * RANGE:
 * - Indoor: 20-50m
 * - Outdoor: 100-300m
 * - Better antenna = more range
 * 
 * DEVICES:
 * - Wireless outlets (Etekcity, Ener-Pak)
 * - Garage door openers
 * - Weather stations
 * - Car key fobs
 * - Doorbells
 * 
 * PROTOCOLS:
 * - Try protocols 1-7 if device not working
 * - Pulse length: 300-400 (common)
 * - Most use 24-bit codes
 * 
 * COMMANDS:
 * - Press remote to record
 * - '1'-'9': Replay saved codes
 * - 'l': List saved codes
 * - 't': Test transmission
 * 
 * SECURITY:
 * - Fixed codes (easy to clone)
 * - Rolling codes (harder, not supported)
 * - Use for non-critical systems only
 */
