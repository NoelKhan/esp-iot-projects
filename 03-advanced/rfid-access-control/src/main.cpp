/**
 * RFID Access Control System (RC522/MFRC522)
 * Reads RFID cards and manages access
 * Can store authorized cards in EEPROM/Flash
 */

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <EEPROM.h>

#ifdef ESP32
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif

// ============ CONFIGURATION ============
// RC522 Pin Configuration
#ifdef ESP32
  #define RST_PIN 22
  #define SS_PIN 21
#elif defined(ESP8266)
  #define RST_PIN D3  // GPIO0
  #define SS_PIN D4   // GPIO2
#endif

// Output pins
#ifdef ESP32
  // Not GPIO 5: the chip pulls that pin high while it starts, which can release the lock for a moment
  #define RELAY_PIN 25
#else
  #define RELAY_PIN 5
#endif

// Many relay modules switch on when the pin is LOW. Set this to true for such a module.
#define RELAY_ACTIVE_LOW false

#define BUZZER_PIN 4
#define LED_GREEN 2
#define LED_RED 15

// Settings
#define UNLOCK_DURATION 3000  // Door unlock time (ms)
#define MAX_CARDS 10          // Maximum stored cards
#define EEPROM_SIZE 512

// ============ GLOBALS ============
MFRC522 rfid(SS_PIN, RST_PIN);
MFRC522::MIFARE_Key key;

// Card storage structure
struct CardEntry {
  byte uid[7];
  byte uidLength;
  char name[16];
  bool active;
};

CardEntry authorizedCards[MAX_CARDS];
int cardCount = 0;

// Master card UID (first card scanned becomes master)
byte masterCard[7];
byte masterCardLength = 0;
bool masterCardSet = false;

// ============ HELPER FUNCTIONS ============
String uidToString(byte *uid, byte length) {
  String result = "";
  for (byte i = 0; i < length; i++) {
    if (uid[i] < 0x10) result += "0";
    result += String(uid[i], HEX);
    if (i < length - 1) result += ":";
  }
  result.toUpperCase();
  return result;
}

bool compareUID(byte *uid1, byte len1, byte *uid2, byte len2) {
  if (len1 != len2) return false;
  for (byte i = 0; i < len1; i++) {
    if (uid1[i] != uid2[i]) return false;
  }
  return true;
}

// The lock is released only while the relay is on
void setRelay(bool on) {
  digitalWrite(RELAY_PIN, on != RELAY_ACTIVE_LOW ? HIGH : LOW);
}

void beep(int duration, int count = 1) {
  for (int i = 0; i < count; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(duration);
    digitalWrite(BUZZER_PIN, LOW);
    if (i < count - 1) delay(duration);
  }
}

void accessGranted() {
  Serial.println("✅ ACCESS GRANTED");
  
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);
  beep(100, 1);
  
  // Unlock
  setRelay(true);
  delay(UNLOCK_DURATION);
  setRelay(false);
  
  digitalWrite(LED_GREEN, LOW);
}

void accessDenied() {
  Serial.println("❌ ACCESS DENIED");
  
  digitalWrite(LED_RED, HIGH);
  beep(200, 3);
  delay(500);
  digitalWrite(LED_RED, LOW);
}

// ============ CARD MANAGEMENT ============
void saveCardsToEEPROM() {
  EEPROM.put(0, cardCount);
  EEPROM.put(sizeof(int), authorizedCards);
  EEPROM.commit();
  Serial.println("💾 Cards saved to EEPROM");
}

void loadCardsFromEEPROM() {
  EEPROM.get(0, cardCount);
  if (cardCount < 0 || cardCount > MAX_CARDS) {
    cardCount = 0;
  }
  EEPROM.get(sizeof(int), authorizedCards);
  Serial.printf("📂 Loaded %d cards from EEPROM\n", cardCount);
}

int findCard(byte *uid, byte length) {
  for (int i = 0; i < cardCount; i++) {
    if (authorizedCards[i].active && 
        compareUID(authorizedCards[i].uid, authorizedCards[i].uidLength, uid, length)) {
      return i;
    }
  }
  return -1;
}

bool addCard(byte *uid, byte length, const char* name) {
  if (length > sizeof(authorizedCards[0].uid)) {
    Serial.println("❌ This card's number is too long to store");
    return false;
  }
  
  // Check if already exists
  if (findCard(uid, length) >= 0) {
    Serial.println("⚠️ Card already registered");
    return false;
  }
  
  // Use the place of a removed card first
  int slot = 0;
  while (slot < cardCount && authorizedCards[slot].active) slot++;
  if (slot >= MAX_CARDS) {
    Serial.println("❌ Card storage full!");
    return false;
  }
  
  // Add card
  memcpy(authorizedCards[slot].uid, uid, length);
  authorizedCards[slot].uidLength = length;
  strncpy(authorizedCards[slot].name, name, 15);
  authorizedCards[slot].name[15] = '\0';
  authorizedCards[slot].active = true;
  
  if (slot == cardCount) cardCount++;
  saveCardsToEEPROM();
  
  Serial.printf("✅ Card added: %s (%s)\n", name, uidToString(uid, length).c_str());
  return true;
}

bool removeCard(byte *uid, byte length) {
  int index = findCard(uid, length);
  if (index < 0) {
    Serial.println("⚠️ Card not found");
    return false;
  }
  
  authorizedCards[index].active = false;
  saveCardsToEEPROM();
  
  Serial.printf("🗑️ Card removed: %s\n", authorizedCards[index].name);
  return true;
}

void listCards() {
  Serial.println("\n📋 Authorized Cards:");
  Serial.println("─────────────────────────────────");
  
  int active = 0;
  for (int i = 0; i < cardCount; i++) {
    if (authorizedCards[i].active) {
      Serial.printf("  %d. %-15s %s\n", 
                    ++active,
                    authorizedCards[i].name,
                    uidToString(authorizedCards[i].uid, authorizedCards[i].uidLength).c_str());
    }
  }
  
  if (active == 0) {
    Serial.println("  (No cards registered)");
  }
  Serial.println("─────────────────────────────────\n");
}

// ============ PROGRAMMING MODE ============
bool programmingMode = false;
unsigned long programmingTimeout = 0;

void enterProgrammingMode() {
  programmingMode = true;
  programmingTimeout = millis() + 30000;  // 30 second timeout
  
  Serial.println("\n🔧 PROGRAMMING MODE");
  Serial.println("   Scan a card to add/remove");
  Serial.println("   Timeout in 30 seconds\n");
  
  // Visual feedback
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, HIGH);
    delay(200);
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_RED, LOW);
    delay(200);
  }
}

void exitProgrammingMode() {
  programmingMode = false;
  Serial.println("🔧 Exited programming mode\n");
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
}

// ============ SETUP ============
void setup() {
  // Lock first. The level is set before the pin becomes an output, so the relay does not click on.
  setRelay(false);
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔐 RFID Access Control System");
  Serial.println("==============================\n");
  
  // Initialize pins
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  
  // Initialize EEPROM
  EEPROM.begin(EEPROM_SIZE);
  loadCardsFromEEPROM();
  
  // Initialize SPI and RFID
  SPI.begin();
  rfid.PCD_Init();
  
  // Check if RFID module is connected
  byte version = rfid.PCD_ReadRegister(rfid.VersionReg);
  if (version == 0x00 || version == 0xFF) {
    Serial.println("❌ MFRC522 not found! Check wiring.");
    while (1) {
      digitalWrite(LED_RED, HIGH);
      delay(500);
      digitalWrite(LED_RED, LOW);
      delay(500);
    }
  }
  
  Serial.printf("✅ MFRC522 firmware: 0x%02X\n", version);
  
  // Prepare key (default factory key)
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }
  
  Serial.println("\n📡 Ready! Scan a card...");
  Serial.println("   Type 'list' to show cards");
  Serial.println("   Type 'prog' to enter programming mode\n");
  
  // Ready beep
  beep(100, 2);
}

// ============ SERIAL COMMANDS ============
void runCommand(const String& cmd) {
  if (cmd == "list") {
    listCards();
  } else if (cmd == "prog") {
    enterProgrammingMode();
  } else if (cmd == "exit") {
    exitProgrammingMode();
  } else if (cmd == "clear") {
    cardCount = 0;
    saveCardsToEEPROM();
    Serial.println("🗑️ All cards cleared");
  }
}

// ============ LOOP ============
void loop() {
  // Check programming mode timeout
  if (programmingMode && millis() > programmingTimeout) {
    exitProgrammingMode();
  }
  
  // Programming mode LED indication
  if (programmingMode) {
    digitalWrite(LED_GREEN, (millis() / 500) % 2);
    digitalWrite(LED_RED, (millis() / 500) % 2);
  }
  
  // Serial commands: collect a whole line, however long the typing takes
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.length() < 16) line += c;
      continue;
    }
    String cmd = line;
    line = "";
    cmd.trim();
    cmd.toLowerCase();
    runCommand(cmd);
  }
  
  // Check for new card
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }
  
  // Get UID
  byte *uid = rfid.uid.uidByte;
  byte uidLength = rfid.uid.size;
  
  Serial.printf("🏷️ Card detected: %s\n", uidToString(uid, uidLength).c_str());
  
  if (programmingMode) {
    // Programming mode: toggle card
    int index = findCard(uid, uidLength);
    
    if (index >= 0) {
      // Card exists - remove it
      removeCard(uid, uidLength);
      beep(500, 1);
    } else {
      // New card - add it
      char name[16];
      snprintf(name, sizeof(name), "Card%d", cardCount + 1);
      if (addCard(uid, uidLength, name)) {
        beep(100, 2);
      } else {
        // Not stored: one very long beep and the red light
        digitalWrite(LED_GREEN, LOW);
        digitalWrite(LED_RED, HIGH);
        beep(1500, 1);
      }
    }
    
    exitProgrammingMode();
  } else {
    // Normal mode: check access
    int index = findCard(uid, uidLength);
    
    if (index >= 0) {
      Serial.printf("👤 Welcome, %s!\n", authorizedCards[index].name);
      accessGranted();
    } else {
      accessDenied();
    }
  }
  
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  
  delay(500);  // Debounce
}
