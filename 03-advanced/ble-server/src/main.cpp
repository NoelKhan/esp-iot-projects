/**
 * BLE (Bluetooth Low Energy) Server
 * Creates a BLE device that can be controlled from phone apps
 * ESP32 and ESP32-S3 only (ESP8266 has no BLE)
 */

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// ============ BLE UUIDS ============
// Generate your own at: https://www.uuidgenerator.net/
#define SERVICE_UUID        "12345678-1234-5678-1234-56789abcdef0"
#define CHARACTERISTIC_LED  "12345678-1234-5678-1234-56789abcdef1"
#define CHARACTERISTIC_SENSOR "12345678-1234-5678-1234-56789abcdef2"

// ============ PINS ============
#define LED_PIN 2

// ============ GLOBALS ============
BLEServer* pServer = nullptr;
BLECharacteristic* pLedCharacteristic = nullptr;
BLECharacteristic* pSensorCharacteristic = nullptr;

bool deviceConnected = false;
bool oldDeviceConnected = false;

// ============ CALLBACKS ============
class ServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println("📱 Client connected!");
  }
  
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    Serial.println("📱 Client disconnected");
  }
};

class LedCallbacks: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pCharacteristic) {
    String value = pCharacteristic->getValue().c_str();
    
    if (value.length() > 0) {
      Serial.print("Received: ");
      Serial.println(value.c_str());
      
      if (value == "1" || value == "on" || value == "ON") {
        digitalWrite(LED_PIN, HIGH);
        Serial.println("💡 LED ON");
      } else if (value == "0" || value == "off" || value == "OFF") {
        digitalWrite(LED_PIN, LOW);
        Serial.println("💡 LED OFF");
      }
    }
  }
};

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔵 ESP32 BLE Server");
  Serial.println("====================\n");
  
  pinMode(LED_PIN, OUTPUT);
  
  // Initialize BLE
  BLEDevice::init("ESP32-IoT-Device");
  
  // Create BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());
  
  // Create BLE Service
  BLEService* pService = pServer->createService(SERVICE_UUID);
  
  // Create LED Characteristic (Read/Write)
  pLedCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_LED,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE
  );
  pLedCharacteristic->setCallbacks(new LedCallbacks());
  pLedCharacteristic->setValue("0");
  
  // Create Sensor Characteristic (Read/Notify)
  pSensorCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_SENSOR,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pSensorCharacteristic->addDescriptor(new BLE2902());
  
  // Start service
  pService->start();
  
  // Start advertising
  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  BLEDevice::startAdvertising();
  
  Serial.println("✅ BLE Server started!");
  Serial.println("📱 Connect with 'nRF Connect' or 'LightBlue' app");
  Serial.printf("   Device name: ESP32-IoT-Device\n");
  Serial.printf("   Service UUID: %s\n", SERVICE_UUID);
}

// ============ LOOP ============
void loop() {
  // Send sensor data to connected client
  if (deviceConnected) {
    // Simulate sensor reading (replace with real sensor)
    float temperature = 25.0 + (random(0, 100) / 10.0);
    char tempStr[8];
    dtostrf(temperature, 4, 1, tempStr);
    
    pSensorCharacteristic->setValue(tempStr);
    pSensorCharacteristic->notify();
    
    Serial.printf("📤 Sent: %s°C\n", tempStr);
    delay(2000);
  }
  
  // Handle reconnection
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);
    pServer->startAdvertising();
    Serial.println("🔄 Restarted advertising");
    oldDeviceConnected = deviceConnected;
  }
  
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }
}
