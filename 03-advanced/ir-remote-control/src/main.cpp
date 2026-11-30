/**
 * IR Remote Control
 * Infrared transmitter & receiver
 * Record and replay remote codes
 */

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>

#define IR_RECV_PIN 14
#define IR_SEND_PIN 4
#define LED_PIN 2

IRrecv irrecv(IR_RECV_PIN);
IRsend irsend(IR_SEND_PIN);
decode_results results;

// Stored codes
uint32_t savedCodes[10];
int codeCount = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n📡 IR Remote Control\n");
  
  pinMode(LED_PIN, OUTPUT);
  
  irrecv.enableIRIn();
  Serial.println("✅ IR Receiver ready");
  Serial.println("📌 Point remote at sensor and press buttons\n");
}

void loop() {
  if (irrecv.decode(&results)) {
    Serial.println("📥 Received IR Code:");
    Serial.println("  Protocol: " + typeToString(results.decode_type));
    Serial.println("  Code: 0x" + String(results.value, HEX));
    Serial.println("  Bits: " + String(results.bits));
    
    // Save code
    if (results.value != 0xFFFFFFFF && codeCount < 10) {
      savedCodes[codeCount++] = results.value;
      Serial.println("💾 Saved as code #" + String(codeCount));
    }
    
    // LED feedback
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    
    irrecv.resume();
  }
  
  // Check serial for replay commands
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd >= '1' && cmd <= '9') {
      int idx = cmd - '1';
      if (idx < codeCount) {
        Serial.println("📤 Sending code #" + String(idx + 1));
        irsend.sendNEC(savedCodes[idx], 32);
        irrecv.enableIRIn();  // Re-enable receiver
      }
    } else if (cmd == 'l') {
      Serial.println("\n📋 Saved Codes:");
      for (int i = 0; i < codeCount; i++) {
        Serial.println("  #" + String(i + 1) + ": 0x" + String(savedCodes[i], HEX));
      }
    }
  }
  
  delay(100);
}

/*
 * HARDWARE:
 * - IR Receiver: TSOP38238, VS1838B (38kHz)
 * - IR LED: 940nm with 100Ω resistor
 * - Optional: 2N2222 transistor for more range
 * 
 * PROTOCOLS:
 * - NEC (most common)
 * - Sony, Samsung, LG
 * - RC5, RC6
 * - Raw (any remote)
 * 
 * APPLICATIONS:
 * - Clone TV/AC remotes
 * - Universal remote
 * - Home automation
 * - IR relay/extender
 * 
 * COMMANDS:
 * - Press buttons to record
 * - Type '1'-'9' to replay
 * - Type 'l' to list saved codes
 */
