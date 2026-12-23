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

// Saved codes. A code keeps its number until it is deleted, so a number never starts to mean another device.
#define MAX_CODES 10
struct SavedCode {
  bool used;
  unsigned long value;
  unsigned int bits;
  unsigned int protocol;
  unsigned int pulseLength;
};
SavedCode savedCodes[MAX_CODES];

// Only the next code after "record" is saved, so a neighbour's remote cannot fill the list.
bool recording = false;

// The line typed so far. Nothing runs before Enter.
#define MAX_LINE 24
String line;
bool lineTooLong = false;

void printHelp() {
  Serial.println("📌 Commands (press Enter after each):");
  Serial.println("  record    save the next button you press on a remote");
  Serial.println("  list      show the saved codes");
  Serial.println("  1 to 10   send that saved code");
  Serial.println("  delete 3  forget code 3");
  Serial.println("  test      send a test code five times\n");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n📡 RF 433MHz Remote\n");
  
  // Receiver
  mySwitch.enableReceive(digitalPinToInterrupt(RF_RECV_PIN));
  
  // Transmitter
  mySwitch.enableTransmit(RF_SEND_PIN);
  
  Serial.println("✅ RF Receiver ready");
  printHelp();
}

// Returns 1 to MAX_CODES, or 0 if the text is not exactly such a number.
int parseSlot(const String& text) {
  if (text.length() < 1 || text.length() > 2) return 0;
  for (unsigned int i = 0; i < text.length(); i++) {
    if (text.charAt(i) < '0' || text.charAt(i) > '9') return 0;
  }
  int number = text.toInt();
  return number <= MAX_CODES ? number : 0;
}

void saveCode(unsigned long value, unsigned int bits, unsigned int protocol, unsigned int pulseLength) {
  int slot = -1;
  for (int i = MAX_CODES - 1; i >= 0; i--) {
    if (!savedCodes[i].used) {
      slot = i;
    } else if (savedCodes[i].value == value && savedCodes[i].bits == bits && savedCodes[i].protocol == protocol) {
      Serial.println("Already saved as code #" + String(i + 1) + "\n");
      return;
    }
  }
  if (slot < 0) {
    Serial.println("❌ Not saved: all " + String(MAX_CODES) + " numbers are used. Delete one first.\n");
    return;
  }
  savedCodes[slot] = {true, value, bits, protocol, pulseLength};
  Serial.println("💾 Saved as code #" + String(slot + 1) + "\n");
}

void sendCode(int slot) {
  const SavedCode& code = savedCodes[slot - 1];
  if (!code.used) {
    Serial.println("❌ No code #" + String(slot));
    return;
  }
  Serial.println("📤 Sending code #" + String(slot));
  mySwitch.setProtocol(code.protocol);
  mySwitch.setPulseLength(code.pulseLength);
  mySwitch.send(code.value, code.bits);
}

void runLine(const String& text) {
  int slot = parseSlot(text);
  if (slot > 0) {
    sendCode(slot);
  } else if (text == "l" || text == "list") {
    Serial.println("\n📋 Saved Codes:");
    for (int i = 0; i < MAX_CODES; i++) {
      if (!savedCodes[i].used) continue;
      Serial.println("  #" + String(i + 1) + ": " + String(savedCodes[i].value) + " (" + String(savedCodes[i].bits) +
                     " bits, protocol " + String(savedCodes[i].protocol) + ")");
    }
    Serial.println();
  } else if (text == "r" || text == "record") {
    recording = true;
    Serial.println("⏺️ Press the button once on your remote");
  } else if (text.startsWith("delete ") && (slot = parseSlot(text.substring(7))) > 0) {
    savedCodes[slot - 1].used = false;
    Serial.println("Deleted code #" + String(slot));
  } else if (text == "t" || text == "test") {
    Serial.println("📤 Test transmission...");
    mySwitch.setProtocol(1);
    mySwitch.setPulseLength(350);
    for (int i = 0; i < 5; i++) {
      mySwitch.send(1234567, 24);
      delay(500);
    }
  } else {
    Serial.println("❌ Not understood, nothing sent: " + text);
    printHelp();
  }
}

void loop() {
  // Receive codes
  if (mySwitch.available()) {
    unsigned long code = mySwitch.getReceivedValue();
    
    if (code != 0) {
      unsigned int bits = mySwitch.getReceivedBitlength();
      unsigned int protocol = mySwitch.getReceivedProtocol();
      
      Serial.println("📥 Received RF Code:");
      Serial.println("  Code: " + String(code));
      Serial.println("  Bits: " + String(bits));
      Serial.println("  Protocol: " + String(protocol));
      Serial.println("  Binary: " + String(code, BIN));
      
      if (recording) {
        recording = false;
        saveCode(code, bits, protocol, mySwitch.getReceivedDelay());
      }
    }
    
    mySwitch.resetAvailable();
  }
  
  // Serial commands: collect a whole line, however long the typing takes
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.length() < MAX_LINE) line += c;
      else lineTooLong = true;
      continue;
    }
    String text = line;
    bool tooLong = lineTooLong;
    line = "";
    lineTooLong = false;
    text.trim();
    if (tooLong) Serial.println("❌ Line too long, nothing sent");
    else if (text.length() > 0) runLine(text);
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
 * - The protocol and pulse length are recorded with each code and used again when it is sent
 * - Most use 24-bit codes
 * 
 * COMMANDS:
 * - Press Enter after each: record, list, 1 to 10, delete <number>, test
 * 
 * SECURITY:
 * - Fixed codes (easy to clone)
 * - Rolling codes (harder, not supported)
 * - Use for non-critical systems only
 */
