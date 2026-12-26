# Modbus Master with ESP32

**Industrial protocol for PLCs, sensors, and automation**

Connect ESP32 to industrial equipment and SCADA systems!

---

## 📋 What is Modbus?

### Industrial Communication Protocol

**Modbus** (1979, Modicon):

- De facto standard in industrial automation
- Simple master-slave architecture
- Used in PLCs, HVAC, energy meters, sensors

**Modbus variants**:

- **Modbus RTU**: Serial (RS-485/RS-232), binary protocol
- **Modbus ASCII**: Serial, ASCII encoding (slower)
- **Modbus TCP**: Ethernet/WiFi, TCP/IP

**Why Modbus + ESP32?**:

- ✅ Connect industrial sensors to cloud (IoT gateway)
- ✅ Read PLC data remotely
- ✅ Monitor energy meters wirelessly
- ✅ Build SCADA dashboards
- ✅ Integrate legacy equipment with modern systems

---

## 🏭 Common Modbus Devices

### Energy Meters

**SDM630 Modbus** (3-phase power meter):

- Voltage, current, power, energy
- Modbus RTU address: 1-247
- Baud rate: 9600-38400
- Price: $80-150

**PZEM-016** (single-phase):

- Voltage, current, power, energy, frequency
- Modbus RTU address: 0x01 (default)
- Baud rate: 9600
- Price: $15-25

---

### Environmental Sensors

**SHT31-Modbus** (temperature + humidity):

- -40 to +125°C, 0-100% RH
- Modbus RTU address: configurable
- Price: $20-35

**PM2.5/PM10 Sensor** (air quality):

- Particulate matter sensor
- Modbus RTU interface
- Price: $40-80

---

### PLCs (Programmable Logic Controllers)

**Siemens LOGO!** (micro PLC):

- 8 digital inputs, 4 outputs
- Modbus TCP/RTU
- Price: $200-400

**Arduino PLC** (Industrial Shields):

- Arduino-compatible industrial PLC
- Modbus RTU master/slave
- Price: $150-300

---

## 🔌 Modbus RTU Hardware Setup

### RS-485 Transceiver

**MAX485** / **MAX3485** chip:

- Converts UART (3.3V) → RS-485 (differential)
- Pinout:
  - **RO**: Receiver Output (connect to ESP32 RX)
  - **DI**: Driver Input (connect to ESP32 TX)
  - **DE**: Driver Enable (connect to ESP32 GPIO)
  - **RE**: Receiver Enable (connect to DE pin)
  - **A, B**: RS-485 differential pair
  - **VCC**: 3.3V or 5V
  - **GND**: Ground

**Module**: TTL to RS-485 module ($2-5)

---

### Wiring ESP32 to RS-485

```
ESP32          MAX485 Module
-----          -------------
GPIO 16 (RX2) → RO (Receiver Out)
GPIO 17 (TX2) → DI (Driver In)
GPIO 4        → DE + RE (Direction control)
3.3V          → VCC
GND           → GND

RS-485 Bus:
MAX485 A → Device A (positive)
MAX485 B → Device B (negative)
GND → Device GND (optional, improves reliability)
```

**Bus termination**:

- 120Ω resistor between A and B at each end of bus
- Reduces signal reflections on long cables

---

### Multi-Drop Network (Multiple Devices)

```
[ESP32 Master] → [MAX485] ━━━━━━━━━━━━━━━━━━━━━━━ RS-485 Bus (A, B)
                                 ┃
                          [Device 1 @ Address 1]
                                 ┃
                          [Device 2 @ Address 2]
                                 ┃
                          [Device 3 @ Address 3]
                                 ┃
                            120Ω termination
```

**Max devices**: 32 (standard), 247 (with repeaters)
**Max distance**: 1200m (4000 ft)

---

## 💡 Project 1: Read Energy Meter (PZEM-016)

### Library: ModbusMaster

**Install**:

- Arduino IDE → Library Manager → Search "ModbusMaster" by Doc Walker
- Or PlatformIO: `lib_deps = 4-20ma/ModbusMaster@^2.0.1`

---

### Code: Read Voltage, Current, Power

```cpp
#include <ModbusMaster.h>

// PZEM-016 Modbus registers
#define PZEM_VOLTAGE    0x0000  // Voltage (V)
#define PZEM_CURRENT_L  0x0001  // Current low word (A)
#define PZEM_CURRENT_H  0x0002  // Current high word
#define PZEM_POWER_L    0x0003  // Power low word (W)
#define PZEM_POWER_H    0x0004  // Power high word
#define PZEM_ENERGY_L   0x0005  // Energy low word (Wh)
#define PZEM_ENERGY_H   0x0006  // Energy high word
#define PZEM_FREQUENCY  0x0007  // Frequency (Hz)
#define PZEM_PF         0x0008  // Power factor

#define PZEM_ADDRESS    0x01    // Modbus slave address

// ESP32 UART2 pins
#define RX_PIN 16
#define TX_PIN 17
#define DE_RE_PIN 4

ModbusMaster modbus;

void preTransmission() {
    digitalWrite(DE_RE_PIN, HIGH);  // Enable transmit
}

void postTransmission() {
    digitalWrite(DE_RE_PIN, LOW);   // Enable receive
}

void setup() {
    Serial.begin(115200);

    // Configure DE/RE pin
    pinMode(DE_RE_PIN, OUTPUT);
    digitalWrite(DE_RE_PIN, LOW);

    // Initialize Modbus communication
    Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
    modbus.begin(PZEM_ADDRESS, Serial2);

    // Callbacks for RS-485 direction control
    modbus.preTransmission(preTransmission);
    modbus.postTransmission(postTransmission);

    Serial.println("PZEM-016 Modbus Master");
}

void loop() {
    uint8_t result;
    float voltage, current, power, energy, frequency, pf;

    // Read voltage (register 0x0000, 1 register)
    result = modbus.readInputRegisters(PZEM_VOLTAGE, 1);
    if (result == modbus.ku8MBSuccess) {
        voltage = modbus.getResponseBuffer(0) / 10.0;  // Scale: 0.1V
    } else {
        Serial.println("Error reading voltage");
    }

    // Read current (2 registers, 32-bit)
    result = modbus.readInputRegisters(PZEM_CURRENT_L, 2);
    if (result == modbus.ku8MBSuccess) {
        uint32_t currentRaw = ((uint32_t)modbus.getResponseBuffer(1) << 16) |
                               modbus.getResponseBuffer(0);
        current = currentRaw / 1000.0;  // Scale: 0.001A
    }

    // Read power (2 registers, 32-bit)
    result = modbus.readInputRegisters(PZEM_POWER_L, 2);
    if (result == modbus.ku8MBSuccess) {
        uint32_t powerRaw = ((uint32_t)modbus.getResponseBuffer(1) << 16) |
                             modbus.getResponseBuffer(0);
        power = powerRaw / 10.0;  // Scale: 0.1W
    }

    // Read energy (2 registers, 32-bit)
    result = modbus.readInputRegisters(PZEM_ENERGY_L, 2);
    if (result == modbus.ku8MBSuccess) {
        uint32_t energyRaw = ((uint32_t)modbus.getResponseBuffer(1) << 16) |
                              modbus.getResponseBuffer(0);
        energy = energyRaw / 1000.0;  // Scale: 1Wh
    }

    // Read frequency
    result = modbus.readInputRegisters(PZEM_FREQUENCY, 1);
    if (result == modbus.ku8MBSuccess) {
        frequency = modbus.getResponseBuffer(0) / 10.0;  // Scale: 0.1Hz
    }

    // Read power factor
    result = modbus.readInputRegisters(PZEM_PF, 1);
    if (result == modbus.ku8MBSuccess) {
        pf = modbus.getResponseBuffer(0) / 100.0;  // Scale: 0.01
    }

    // Display results
    Serial.println("==== PZEM-016 Reading ====");
    Serial.printf("Voltage:   %.1f V\n", voltage);
    Serial.printf("Current:   %.3f A\n", current);
    Serial.printf("Power:     %.1f W\n", power);
    Serial.printf("Energy:    %.3f kWh\n", energy);
    Serial.printf("Frequency: %.1f Hz\n", frequency);
    Serial.printf("PF:        %.2f\n", pf);
    Serial.println();

    delay(2000);  // Read every 2 seconds
}
```

**Output**:

```
==== PZEM-016 Reading ====
Voltage:   230.5 V
Current:   2.34 A
Power:     489.2 W
Energy:    12.456 kWh
Frequency: 50.0 Hz
PF:        0.91
```

---

## 🌐 Project 2: Modbus to MQTT Gateway

### Goal

Read energy meter data via Modbus RTU, publish to MQTT broker (Home Assistant compatible)

---

### Libraries

```ini
; platformio.ini
[env:esp32]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps =
    4-20ma/ModbusMaster@^2.0.1
    knolleary/PubSubClient@^2.8
monitor_speed = 115200
```

---

### Code: Modbus to MQTT Gateway

```cpp
#include <WiFi.h>
#include <PubSubClient.h>
#include <ModbusMaster.h>

// WiFi credentials
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// MQTT broker
const char* mqtt_server = "192.168.1.100";  // Broker IP
const char* mqtt_topic = "home/power/";      // Topic prefix

WiFiClient espClient;
PubSubClient mqtt(espClient);
ModbusMaster modbus;

#define RX_PIN 16
#define TX_PIN 17
#define DE_RE_PIN 4
#define PZEM_ADDRESS 0x01

void preTransmission() {
    digitalWrite(DE_RE_PIN, HIGH);
}

void postTransmission() {
    digitalWrite(DE_RE_PIN, LOW);
}

void connectWiFi() {
    Serial.print("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println(" Connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
}

void connectMQTT() {
    while (!mqtt.connected()) {
        Serial.print("Connecting to MQTT...");
        if (mqtt.connect("ESP32_Modbus_Gateway")) {
            Serial.println(" Connected!");
        } else {
            Serial.print(" Failed, rc=");
            Serial.println(mqtt.state());
            delay(5000);
        }
    }
}

void publishFloat(const char* topic, float value) {
    char buffer[10];
    snprintf(buffer, sizeof(buffer), "%.2f", value);
    mqtt.publish(topic, buffer);
}

void setup() {
    Serial.begin(115200);

    // RS-485 setup
    pinMode(DE_RE_PIN, OUTPUT);
    digitalWrite(DE_RE_PIN, LOW);
    Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
    modbus.begin(PZEM_ADDRESS, Serial2);
    modbus.preTransmission(preTransmission);
    modbus.postTransmission(postTransmission);

    // WiFi + MQTT setup
    connectWiFi();
    mqtt.setServer(mqtt_server, 1883);
}

void loop() {
    if (!mqtt.connected()) {
        connectMQTT();
    }
    mqtt.loop();

    // Read Modbus data
    float voltage, current, power, energy;

    if (modbus.readInputRegisters(0x0000, 1) == modbus.ku8MBSuccess) {
        voltage = modbus.getResponseBuffer(0) / 10.0;
        publishFloat("home/power/voltage", voltage);
    }

    if (modbus.readInputRegisters(0x0001, 2) == modbus.ku8MBSuccess) {
        uint32_t currentRaw = ((uint32_t)modbus.getResponseBuffer(1) << 16) |
                               modbus.getResponseBuffer(0);
        current = currentRaw / 1000.0;
        publishFloat("home/power/current", current);
    }

    if (modbus.readInputRegisters(0x0003, 2) == modbus.ku8MBSuccess) {
        uint32_t powerRaw = ((uint32_t)modbus.getResponseBuffer(1) << 16) |
                             modbus.getResponseBuffer(0);
        power = powerRaw / 10.0;
        publishFloat("home/power/power", power);
    }

    if (modbus.readInputRegisters(0x0005, 2) == modbus.ku8MBSuccess) {
        uint32_t energyRaw = ((uint32_t)modbus.getResponseBuffer(1) << 16) |
                              modbus.getResponseBuffer(0);
        energy = energyRaw / 1000.0;
        publishFloat("home/power/energy", energy);
    }

    Serial.printf("Published: %.1fV, %.2fA, %.1fW, %.3fkWh\n",
                  voltage, current, power, energy);

    delay(5000);  // Publish every 5 seconds
}
```

---

### Home Assistant Configuration

**Add to `configuration.yaml`**:

```yaml
sensor:
  - platform: mqtt
    name: 'House Voltage'
    state_topic: 'home/power/voltage'
    unit_of_measurement: 'V'
    device_class: voltage

  - platform: mqtt
    name: 'House Current'
    state_topic: 'home/power/current'
    unit_of_measurement: 'A'
    device_class: current

  - platform: mqtt
    name: 'House Power'
    state_topic: 'home/power/power'
    unit_of_measurement: 'W'
    device_class: power

  - platform: mqtt
    name: 'House Energy'
    state_topic: 'home/power/energy'
    unit_of_measurement: 'kWh'
    device_class: energy
    state_class: total_increasing
```

**Result**: Real-time power monitoring in Home Assistant dashboard!

---

## 📊 Modbus Function Codes

### Read Functions (Master → Slave)

| Code     | Function               | Description                          | Example Use            |
| -------- | ---------------------- | ------------------------------------ | ---------------------- |
| **0x01** | Read Coils             | Read ON/OFF status (digital outputs) | Read relay states      |
| **0x02** | Read Discrete Inputs   | Read ON/OFF inputs (sensors)         | Read limit switches    |
| **0x03** | Read Holding Registers | Read/write registers (16-bit)        | Read setpoints, config |
| **0x04** | Read Input Registers   | Read-only registers (sensor data)    | Read voltage, temp     |

### Write Functions (Master → Slave)

| Code     | Function                 | Description           | Example Use       |
| -------- | ------------------------ | --------------------- | ----------------- |
| **0x05** | Write Single Coil        | Set relay ON/OFF      | Turn on pump      |
| **0x06** | Write Single Register    | Write 16-bit value    | Set temperature   |
| **0x0F** | Write Multiple Coils     | Set multiple relays   | Control 8 outputs |
| **0x10** | Write Multiple Registers | Write array of values | Configure device  |

---

## 🔧 Advanced: Control PLC Outputs

### Write Coil (Turn ON Relay)

```cpp
// Turn ON coil at address 0x0000 (relay 1)
result = modbus.writeSingleCoil(0x0000, 1);  // 1 = ON, 0 = OFF. The library turns them into 0xFF00 and 0x0000
if (result == modbus.ku8MBSuccess) {
    Serial.println("Relay 1 turned ON");
}
```

---

### Write Register (Set Temperature Setpoint)

```cpp
// Set temperature setpoint to 25.5°C (stored as 255 = 25.5 * 10)
result = modbus.writeSingleRegister(0x0010, 255);
if (result == modbus.ku8MBSuccess) {
    Serial.println("Temperature setpoint set to 25.5°C");
}
```

---

## 🌐 Modbus TCP (Ethernet/WiFi)

### Modbus TCP vs. RTU

**Differences**:

- **RTU**: Serial (RS-485), CRC checksum
- **TCP**: Ethernet/WiFi, TCP/IP, no CRC (TCP handles reliability)
- **TCP port**: 502 (default)
- **Addressing**: IP address + Unit ID

**Advantages of Modbus TCP**:

- Longer distances (WiFi/Ethernet range)
- Faster (10-100 Mbps vs. 9600-115200 baud)
- No special hardware (uses WiFi)

---

### Library: eModbus

**Install**:

- PlatformIO: `lib_deps = eModbus/eModbus@^1.6.2`

---

### Code: Modbus TCP Client

```cpp
#include <WiFi.h>
#include <ModbusClientTCP.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
const char* modbus_server = "192.168.1.50";  // PLC IP address

ModbusClientTCP modbus;

void setup() {
    Serial.begin(115200);

    // Connect WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
    }
    Serial.println("WiFi connected");

    // Configure Modbus TCP
    modbus.setTimeout(2000);
    modbus.begin(modbus_server, 502);  // IP, port
}

void loop() {
    uint16_t value;

    // Read input register 0x0001 from Unit ID 1
    Error err = modbus.addRequest(1, READ_INPUT_REGISTER, 0x0001, 1);
    if (err == SUCCESS) {
        // Get response
        while (modbus.available()) {
            ModbusMessage response = modbus.read();
            if (response.getError() == SUCCESS) {
                response.get(2, value);  // Skip 2 bytes (function code, byte count)
                Serial.printf("Register value: %d\n", value);
            }
        }
    }

    delay(1000);
}
```

---

## 🛠️ Troubleshooting Modbus

### Problem 1: No Response

**Symptoms**: `readInputRegisters()` returns error

**Possible causes**:

- Wrong baud rate (check device manual)
- Wrong device address (default often 0x01)
- Wrong register address
- RS-485 wiring swapped (A ↔ B)
- Missing termination resistors

**Debug**:

1. Check wiring (multimeter continuity test)
2. Try different baud rates (9600, 19200, 38400)
3. Enable Modbus library debug:

   ```cpp
   modbus.setDebug(true);  // Print requests/responses
   ```

---

### Problem 2: Intermittent Errors

**Symptoms**: Works sometimes, fails randomly

**Possible causes**:

- Long cable (>100m) without termination
- Electrical noise (near motors, VFDs)
- Insufficient delay between requests

**Fix**:

- Add 120Ω termination resistors
- Use shielded twisted-pair cable
- Increase delay between requests:

  ```cpp
  delay(100);  // Wait 100ms between Modbus calls
  ```

---

### Problem 3: Wrong Data

**Symptoms**: Values are incorrect or garbage

**Possible causes**:

- Wrong scaling factor
- Big-endian vs. little-endian byte order
- 32-bit register read as 16-bit

**Fix**:

- Check device manual for scaling (e.g., voltage = raw / 10)
- Swap byte order:

  ```cpp
  uint32_t value = ((uint32_t)modbus.getResponseBuffer(0) << 16) |
                    modbus.getResponseBuffer(1);  // Swapped!
  ```

---

## 💰 Commercial Applications

### 1. Industrial IoT Gateway

**Service**: Connect legacy Modbus equipment to cloud

- Read PLC data remotely
- Monitor factory sensors
- Predictive maintenance (detect failures early)

**Pricing**: $500-2,000 per gateway + $50-200/month subscription

**Clients**: Manufacturing, HVAC, water treatment plants

---

### 2. Energy Monitoring Systems

**Service**: Install Modbus energy meters + ESP32 gateways

- Real-time power monitoring
- Cost tracking (calculate electricity bill)
- Load balancing (shift high-power loads to off-peak)

**Pricing**: $1,000-5,000 per building (hardware + installation)

**Clients**: Commercial buildings, apartments, factories

---

### 3. SCADA System Integration

**Service**: Integrate Modbus devices into SCADA software

- Custom dashboards (web/mobile)
- Alarms and notifications
- Data logging and reporting

**Pricing**: $5,000-50,000 per project

**Clients**: Utilities, oil & gas, water treatment

---

## 📚 Resources

**Libraries**:

- **ModbusMaster** (RTU): https://github.com/4-20ma/ModbusMaster
- **eModbus** (RTU + TCP): https://github.com/eModbus/eModbus

**Hardware**:

- **MAX485 module**: $2-5 (Amazon, AliExpress)
- **PZEM-016**: $15-25 (energy meter)
- **SDM630**: $80-150 (3-phase meter)

**Documentation**:

- Modbus specification: https://modbus.org/specs.php
- Modbus register map (varies by device, check manual)

**YouTube**:

- "Modbus RTU with ESP32" (CircuitDigest)
- "RS-485 Modbus Tutorial" (DroneBot Workshop)

---

**🏭 Connect ESP32 to industrial equipment!** ⚙️
