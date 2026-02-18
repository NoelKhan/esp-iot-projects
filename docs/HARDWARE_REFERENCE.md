# ESP32/ESP8266 IoT Hardware Reference

## 📌 GPIO Pinouts

### ESP32-WROOM-32 (30-pin DevKit)

```
         ┌─────────────────┐
    EN  ─┤1              30├─ GND
   VP36 ─┤2              29├─ GPIO23 (MOSI)
   VN39 ─┤3              28├─ GPIO22 (SCL)
  GPIO34─┤4              27├─ TX0
  GPIO35─┤5              26├─ RX0
  GPIO32─┤6  (Touch9)    25├─ GPIO21 (SDA)
  GPIO33─┤7  (Touch8)    24├─ GND
  GPIO25─┤8  (DAC1)      23├─ GPIO19 (MISO)
  GPIO26─┤9  (DAC2)      22├─ GPIO18 (SCK)
  GPIO27─┤10 (Touch7)    21├─ GPIO5  (SS)
  GPIO14─┤11 (Touch6)    20├─ GPIO17 (TX2)
  GPIO12─┤12 (Touch5)    19├─ GPIO16 (RX2)
   GND  ─┤13             18├─ GPIO4  (Touch0)
  GPIO13─┤14 (Touch4)    17├─ GPIO2  (LED)
  GPIO15─┤15 (Touch3)    16├─ GPIO15 (Touch3)
         └─────────────────┘
```

### ESP32-S3 DevKit

```
         ┌─────────────────┐
   3.3V ─┤1              44├─ GND
   RST  ─┤2              43├─ GPIO43 (TX)
  GPIO4 ─┤3              42├─ GPIO44 (RX)
  GPIO5 ─┤4              41├─ GPIO1
  GPIO6 ─┤5              40├─ GPIO2
  GPIO7 ─┤6              39├─ GPIO42
 GPIO15 ─┤7              38├─ GPIO41
 GPIO16 ─┤8              37├─ GPIO40
 GPIO17 ─┤9              36├─ GPIO39
 GPIO18 ─┤10             35├─ GPIO38
  GPIO8 ─┤11 (SDA)       34├─ GPIO37
  GPIO3 ─┤12             33├─ GPIO36
 GPIO46 ─┤13             32├─ GPIO35
  GPIO9 ─┤14 (SCL)       31├─ GPIO0  (BOOT)
 GPIO10 ─┤15 (CS)        30├─ GPIO45
 GPIO11 ─┤16 (MOSI)      29├─ GPIO48 (RGB LED)
 GPIO12 ─┤17 (SCK)       28├─ GPIO47
 GPIO13 ─┤18 (MISO)      27├─ GPIO21
 GPIO14 ─┤19             26├─ GPIO20
    5V  ─┤20             25├─ GPIO19
   GND  ─┤21             24├─ GND
         └─────────────────┘
```

### ESP8266 NodeMCU v3

```
         ┌─────────────────┐
     A0 ─┤1              30├─ D0 (GPIO16)
    RSV ─┤2              29├─ D1 (GPIO5/SCL)
    RSV ─┤3              28├─ D2 (GPIO4/SDA)
    SD3 ─┤4              27├─ D3 (GPIO0)
    SD2 ─┤5              26├─ D4 (GPIO2/LED)
    SD1 ─┤6              25├─ 3.3V
    CMD ─┤7              24├─ GND
    SD0 ─┤8              23├─ D5 (GPIO14/SCK)
    CLK ─┤9              22├─ D6 (GPIO12/MISO)
    GND ─┤10             21├─ D7 (GPIO13/MOSI)
    3V3 ─┤11             20├─ D8 (GPIO15/SS)
     EN ─┤12             19├─ RX (GPIO3)
    RST ─┤13             18├─ TX (GPIO1)
    GND ─┤14             17├─ GND
    VIN ─┤15             16├─ 3V3
         └─────────────────┘
```

## 🔌 Common Wiring Diagrams

### I2C Devices (OLED, BME280, etc.)

```
ESP32/ESP8266         I2C Device
─────────────         ──────────
VCC (3.3V)  ─────────── VCC
GND         ─────────── GND
SDA (21/D2) ─────────── SDA
SCL (22/D1) ─────────── SCL
```

### SPI Devices (SD Card, TFT Display)

```
ESP32                  SPI Device
─────                  ──────────
VCC (3.3V)  ─────────── VCC
GND         ─────────── GND
GPIO23      ─────────── MOSI
GPIO19      ─────────── MISO
GPIO18      ─────────── SCK/CLK
GPIO5       ─────────── CS/SS
```

### RFID RC522

```
ESP32          RC522
─────          ─────
3.3V  ──────── 3.3V
GND   ──────── GND
GPIO21 ─────── SDA (SS)
GPIO22 ─────── RST
GPIO23 ─────── MOSI
GPIO19 ─────── MISO
GPIO18 ─────── SCK
```

### GPS Module (NEO-6M)

```
ESP32          GPS
─────          ───
3.3V  ──────── VCC
GND   ──────── GND
GPIO16 ─────── TX
GPIO17 ─────── RX
```

### RS485 Module (MAX485)

```
ESP32          MAX485
─────          ──────
3.3V  ──────── VCC
GND   ──────── GND
GPIO17 ─────── DI (TX)
GPIO16 ─────── RO (RX)
GPIO4  ──┬──── DE
         └──── RE
```

### NeoPixel (WS2812B)

```
ESP32          NeoPixel
─────          ────────
5V    ──────── 5V (VCC)
GND   ──────── GND
GPIO4 ──330Ω── DIN
```

## ⚡ Power Specifications

| Board       | Operating Voltage | Max Current | Deep Sleep |
|-------------|-------------------|-------------|------------|
| ESP32       | 3.3V              | 500mA peak  | 10µA       |
| ESP32-S3    | 3.3V              | 500mA peak  | 8µA        |
| ESP8266     | 3.3V              | 400mA peak  | 20µA       |
| ESP32-CAM   | 5V (3.3V logic)   | 310mA       | 6mA        |

## 📡 Communication Protocols

### UART

```cpp
// ESP32 - 3 UARTs
Serial   (RX=3, TX=1)    // USB/Debug
Serial1  (RX=9, TX=10)   // Custom
Serial2  (RX=16, TX=17)  // Custom

// ESP8266 - 1.5 UARTs
Serial   (RX=3, TX=1)    // USB/Debug
Serial1  (TX=2 only)     // Debug output
```

### I2C Addresses (Common Devices)

| Device       | Address(es)   |
|--------------|---------------|
| SSD1306 OLED | 0x3C, 0x3D    |
| BME280       | 0x76, 0x77    |
| BMP280       | 0x76, 0x77    |
| MPU6050      | 0x68, 0x69    |
| PCA9685      | 0x40-0x7F     |
| ADS1115      | 0x48-0x4B     |
| INA219       | 0x40-0x4F     |
| DS3231 RTC   | 0x68          |

### SPI Modes

```cpp
SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
// MODE0: CPOL=0, CPHA=0 (most common)
// MODE1: CPOL=0, CPHA=1
// MODE2: CPOL=1, CPHA=0
// MODE3: CPOL=1, CPHA=1
```

## 🔋 Battery Calculations

### LiPo Battery Runtime

```
Runtime (hours) = Battery Capacity (mAh) / Average Current (mA)

Example:
- 2000mAh battery
- ESP32 active WiFi: ~150mA
- Runtime = 2000 / 150 = 13.3 hours

With Deep Sleep (wake every 5 min):
- Active: 5 sec @ 150mA
- Sleep: 295 sec @ 0.01mA
- Average = (5*150 + 295*0.01) / 300 = 2.5mA
- Runtime = 2000 / 2.5 = 800 hours = 33 days
```

### Solar Panel Sizing

```
Panel Output = Panel Wattage × Sun Hours × Efficiency (0.7)
Required = Daily Consumption × Safety Factor (1.5)

Example:
- ESP32 daily: 150mA × 24h × 3.3V = 11.88Wh
- Panel needed: 11.88 × 1.5 / (5h × 0.7) = 5.1W
- Use 6W panel minimum
```

## 🛠️ Troubleshooting Common Issues

### WiFi Connection Problems

1. Check SSID/password (case-sensitive)
2. Ensure 2.4GHz network (ESP doesn't support 5GHz)
3. Check signal strength: `WiFi.RSSI()`
4. Try static IP if DHCP fails
5. Reset WiFi settings: `WiFi.disconnect(true, true)`

### I2C Device Not Found

1. Run I2C scanner to find address
2. Check wiring (SDA/SCL swapped?)
3. Add pull-up resistors (4.7K to VCC)
4. Check voltage levels (3.3V!)
5. Try slower speed: `Wire.setClock(100000)`

### SPI Communication Fails

1. Verify CS pin is correctly toggled
2. Check MOSI/MISO aren't swapped
3. Confirm SPI mode matches device
4. Lower SPI speed for long wires
5. Check voltage levels

### Upload Fails

1. Hold BOOT button during upload
2. Try different USB cable
3. Install correct drivers (CP210x or CH340)
4. Lower upload speed in platformio.ini
5. Check COM port permissions

### Brownout/Restart Issues

1. Use adequate power supply (5V 2A)
2. Add 470µF capacitor near ESP
3. Disable brownout in code (not recommended)
4. Use external antenna if WiFi weak
5. Reduce WiFi TX power: `WiFi.setTxPower(WIFI_POWER_8_5dBm)`
