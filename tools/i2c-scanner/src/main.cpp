/**
 * I2C Scanner Utility
 * Finds all connected I2C devices
 * Essential debugging tool!
 */

#include <Arduino.h>
#include <Wire.h>

// ============ I2C PINS ============
#ifdef ESP32
  #define SDA_PIN 21
  #define SCL_PIN 22
#elif defined(ESP8266)
  #define SDA_PIN 4   // D2
  #define SCL_PIN 5   // D1
#endif

// ============ KNOWN DEVICES ============
const char* getDeviceName(uint8_t address) {
  switch (address) {
    // Displays
    case 0x3C: return "SSD1306 OLED (or 0x3D)";
    case 0x3D: return "SSD1306 OLED (alt addr)";
    case 0x27: return "LCD I2C (PCF8574)";
    case 0x3F: return "LCD I2C (PCF8574A)";
    
    // Sensors
    case 0x76: return "BME280/BMP280 (or 0x77)";
    case 0x77: return "BME280/BMP280 (alt)/BMP180";
    case 0x68: return "MPU6050/DS3231 RTC";
    case 0x69: return "MPU6050 (alt addr)";
    case 0x40: return "HDC1080/INA219/HTU21D";
    case 0x44: return "SHT30/SHT31";
    case 0x45: return "SHT30/SHT31 (alt)";
    case 0x29: return "VL53L0X ToF";
    case 0x39: return "APDS9960 Gesture";
    case 0x48: return "ADS1115/PCF8591/TMP102";
    case 0x49: return "ADS1115 (alt)";
    case 0x4A: return "ADS1115 (alt)";
    case 0x4B: return "ADS1115 (alt)";
    case 0x1E: return "HMC5883L Compass";
    case 0x53: return "ADXL345 Accelerometer";
    case 0x5A: return "MLX90614 IR Temp/CCS811";
    case 0x5B: return "CCS811 Air Quality";
    case 0x60: return "SI1145 UV Index";
    case 0x62: return "SCD40 CO2";
    
    // EEPROMs
    case 0x50: return "AT24C32 EEPROM";
    case 0x51: return "AT24C32 EEPROM";
    case 0x52: return "AT24C32 EEPROM";
    case 0x57: return "AT24C32 EEPROM (DS3231)";
    
    // GPIO Expanders
    case 0x20: return "PCF8574/MCP23017";
    case 0x21: return "PCF8574/MCP23017";
    case 0x22: return "PCF8574/MCP23017";
    case 0x23: return "PCF8574/MCP23017";
    case 0x24: return "PCF8574/MCP23017";
    case 0x25: return "PCF8574/MCP23017";
    case 0x26: return "PCF8574/MCP23017";
    
    // Motor Drivers
    case 0x70: return "PCA9685 PWM Driver";
    
    default: return "Unknown Device";
  }
}

// ============ SCAN FUNCTION ============
void scanI2C() {
  Serial.println("\n🔍 Scanning I2C bus...\n");
  Serial.println("     0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F");
  Serial.print("00:         ");
  
  int deviceCount = 0;
  
  for (uint8_t address = 3; address < 0x78; address++) {
    if (address % 16 == 0) {
      Serial.printf("\n%02X: ", address);
    }
    
    Wire.beginTransmission(address);
    uint8_t error = Wire.endTransmission();
    
    if (error == 0) {
      Serial.printf("%02X ", address);
      deviceCount++;
    } else {
      Serial.print("-- ");
    }
  }
  
  Serial.println("\n");
  
  if (deviceCount == 0) {
    Serial.println("❌ No I2C devices found!");
    Serial.println("\n💡 Tips:");
    Serial.println("   - Check wiring (SDA, SCL, VCC, GND)");
    Serial.println("   - Verify pull-up resistors (4.7kΩ)");
    Serial.println("   - Check device power supply");
    Serial.printf("   - Using pins: SDA=%d, SCL=%d\n", SDA_PIN, SCL_PIN);
  } else {
    Serial.printf("✅ Found %d device(s):\n\n", deviceCount);
    
    // Detailed scan
    for (uint8_t address = 1; address < 0x78; address++) {
      Wire.beginTransmission(address);
      if (Wire.endTransmission() == 0) {
        Serial.printf("   0x%02X (%3d): %s\n", address, address, getDeviceName(address));
      }
    }
  }
  
  Serial.println("\n" + String('─', 50));
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🔌 I2C Scanner Utility");
  Serial.println("======================\n");
  
  #ifdef ESP32
    Serial.printf("Board: ESP32 (%s)\n", ESP.getChipModel());
  #elif defined(ESP8266)
    Serial.println("Board: ESP8266");
  #endif
  
  Serial.printf("I2C Pins: SDA=%d, SCL=%d\n", SDA_PIN, SCL_PIN);
  
  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);  // 100kHz standard mode
  
  scanI2C();
  
  Serial.println("\n⏰ Rescanning every 5 seconds...");
  Serial.println("   (Connect/disconnect devices to test)\n");
}

// ============ LOOP ============
void loop() {
  delay(5000);
  scanI2C();
}
