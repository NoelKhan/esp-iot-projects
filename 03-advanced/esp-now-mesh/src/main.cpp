/**
 * ESP-NOW Peer-to-Peer Communication
 * Direct device-to-device without WiFi router!
 * Low latency, up to 250 bytes per message
 * 
 * Upload this to TWO ESP32s - they'll communicate directly
 */

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

// ============ CONFIGURATION ============
// Set role: true = SENDER, false = RECEIVER
#define IS_SENDER true

// Receiver's MAC address (get from serial output)
// Replace with your receiver's MAC
uint8_t receiverMAC[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};  // Broadcast

// ============ DATA STRUCTURE ============
// Must be identical on sender and receiver
typedef struct {
  int messageId;
  float temperature;
  float humidity;
  bool buttonPressed;
  char text[32];
} SensorData;

SensorData outgoingData;
SensorData incomingData;

// ============ CALLBACKS ============
// Called when data is sent
void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("📤 Send status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "✅ Success" : "❌ Failed");
}

// Called when data is received
void onDataReceived(const uint8_t *mac, const uint8_t *data, int len) {
  if (len != sizeof(incomingData)) {
    Serial.printf("⚠️ Ignored a %d-byte packet\n", len);
    return;
  }
  memcpy(&incomingData, data, sizeof(incomingData));
  
  Serial.println("\n📥 Data Received!");
  Serial.printf("   From: %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2],
                mac[3], mac[4], mac[5]);
  Serial.printf("   Message ID: %d\n", incomingData.messageId);
  Serial.printf("   Temperature: %.1f°C\n", incomingData.temperature);
  Serial.printf("   Humidity: %.1f%%\n", incomingData.humidity);
  Serial.printf("   Button: %s\n", incomingData.buttonPressed ? "Pressed" : "Released");
  Serial.printf("   Text: %s\n", incomingData.text);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📡 ESP-NOW Communication");
  Serial.println("========================\n");
  Serial.printf("Role: %s\n", IS_SENDER ? "SENDER" : "RECEIVER");
  
  // Set WiFi mode
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  
  // Print MAC address (needed for pairing)
  Serial.print("📍 My MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ ESP-NOW init failed!");
    return;
  }
  Serial.println("✅ ESP-NOW initialized");
  
  // Register callbacks
  esp_now_register_send_cb(onDataSent);
  esp_now_register_recv_cb(onDataReceived);
  
  #if IS_SENDER
  // Add peer (receiver)
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("❌ Failed to add peer");
  } else {
    Serial.println("✅ Peer added");
  }
  #endif
  
  Serial.println("\n🚀 Ready!\n");
}

// ============ LOOP ============
void loop() {
  #if IS_SENDER
  // Send data every 2 seconds
  static unsigned long lastSend = 0;
  static int messageCount = 0;
  
  if (millis() - lastSend > 2000) {
    lastSend = millis();
    messageCount++;
    
    // Prepare data
    outgoingData.messageId = messageCount;
    outgoingData.temperature = 22.5 + (random(-20, 20) / 10.0);
    outgoingData.humidity = 55.0 + (random(-100, 100) / 10.0);
    outgoingData.buttonPressed = (random(0, 10) > 7);
    snprintf(outgoingData.text, sizeof(outgoingData.text), "Hello #%d", messageCount);
    
    // Send
    Serial.printf("📤 Sending message #%d...\n", messageCount);
    esp_err_t result = esp_now_send(receiverMAC, (uint8_t *)&outgoingData, sizeof(outgoingData));
    
    if (result != ESP_OK) {
      Serial.println("❌ Send error");
    }
  }
  #else
  // Receiver just waits for data (handled in callback)
  delay(10);
  #endif
}
