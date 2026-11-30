# Common Sensor Wiring Guide

## Temperature & Humidity Sensors

### DHT22 / AM2302

```
DHT22        ESP32
─────        ─────
VCC   ────── 3.3V
DATA  ────── GPIO4 (+ 10K pullup to VCC)
NC    ────── (not connected)
GND   ────── GND
```

### BME280 (I2C)

```
BME280       ESP32
──────       ─────
VIN   ────── 3.3V
GND   ────── GND
SCL   ────── GPIO22
SDA   ────── GPIO21
```

Default address: 0x76 (or 0x77 if SDO→VCC)

### DS18B20 (OneWire)

```
DS18B20      ESP32
───────      ─────
VCC   ────── 3.3V
DATA  ────── GPIO4 (+ 4.7K pullup to VCC)
GND   ────── GND
```

---

## Display Modules

### SSD1306 OLED 128x64

```
OLED         ESP32
────         ─────
VCC   ────── 3.3V
GND   ────── GND
SCL   ────── GPIO22
SDA   ────── GPIO21
```

Address: 0x3C (or 0x3D)

### ILI9341 TFT 2.4" (SPI)

```
TFT          ESP32
───          ─────
VCC   ────── 3.3V
GND   ────── GND
CS    ────── GPIO15
RESET ────── GPIO4
DC    ────── GPIO2
MOSI  ────── GPIO23
SCK   ────── GPIO18
LED   ────── 3.3V (or PWM pin)
MISO  ────── GPIO19 (optional)
```

### E-Paper 2.9" (SPI)

```
E-Paper      ESP32
───────      ─────
VCC   ────── 3.3V
GND   ────── GND
DIN   ────── GPIO23 (MOSI)
CLK   ────── GPIO18 (SCK)
CS    ────── GPIO5
DC    ────── GPIO17
RST   ────── GPIO16
BUSY  ────── GPIO4
```

---

## Motor Drivers

### A4988 / DRV8825 Stepper

```
Driver       ESP32
──────       ─────
VMOT  ────── 12V motor supply
GND   ────── GND (motor)
2B    ────── Stepper coil 2B
2A    ────── Stepper coil 2A
1A    ────── Stepper coil 1A
1B    ────── Stepper coil 1B
VDD   ────── 3.3V
GND   ────── GND (logic)
STEP  ────── GPIO2
DIR   ────── GPIO4
MS1-3 ────── GND or 3.3V for microstepping
EN    ────── GPIO5 (active LOW)
```

### L298N DC Motor

```
L298N        ESP32
─────        ─────
+12V  ────── 12V supply
GND   ────── GND
+5V   ────── (output - can power ESP)
IN1   ────── GPIO25
IN2   ────── GPIO26
IN3   ────── GPIO27
IN4   ────── GPIO14
ENA   ────── GPIO32 (PWM)
ENB   ────── GPIO33 (PWM)
OUT1/2 ───── Motor A
OUT3/4 ───── Motor B
```

---

## Communication Modules

### NEO-6M GPS

```
GPS          ESP32
───          ─────
VCC   ────── 3.3V
GND   ────── GND
TX    ────── GPIO16 (RX2)
RX    ────── GPIO17 (TX2)
```

### RC522 RFID

```
RC522        ESP32
─────        ─────
3.3V  ────── 3.3V
RST   ────── GPIO22
GND   ────── GND
IRQ   ────── (not connected)
MISO  ────── GPIO19
MOSI  ────── GPIO23
SCK   ────── GPIO18
SDA   ────── GPIO21 (CS)
```

### MAX485 RS485

```
MAX485       ESP32
──────       ─────
VCC   ────── 3.3V
GND   ────── GND
DI    ────── GPIO17 (TX)
RO    ────── GPIO16 (RX)
DE    ──┬─── GPIO4
RE    ──┘
A     ────── RS485 Bus A (+)
B     ────── RS485 Bus B (-)
```

### DFPlayer Mini

```
DFPlayer     ESP32
────────     ─────
VCC   ────── 5V
GND   ────── GND
TX    ────── GPIO16 (RX)
RX    ────── GPIO17 (TX via 1K resistor)
SPK1  ────── Speaker +
SPK2  ────── Speaker -
BUSY  ────── GPIO4 (optional)
```

---

## Power Monitoring

### INA219 Current Sensor

```
INA219       ESP32
──────       ─────
VCC   ────── 3.3V
GND   ────── GND
SCL   ────── GPIO22
SDA   ────── GPIO21
VIN+  ────── Power source +
VIN-  ────── Load +
```

Address: 0x40 (default)

### CT Clamp (SCT-013)

```
                    ┌────────────┐
AC Wire ═══════════╪════════════╪═══
                    │  CT Clamp  │
                    └─────┬┬─────┘
                          ││
                    ┌─────┘└─────┐
                    │            │
                   ─┴─ 33Ω     ─┴─
                   ───         ───
                    │    │      │
                   GND  GPIO34  VCC/2
                        (ADC)  (bias)
```

Use burden resistor + bias circuit for ESP32 ADC

---

## Relay Modules

### Single/Multi Channel Relay

```
Relay        ESP32
─────        ─────
VCC   ────── 5V (or 3.3V for some modules)
GND   ────── GND
IN1   ────── GPIO5 (active LOW typically)
IN2   ────── GPIO18
IN3   ────── GPIO19
IN4   ────── GPIO21
```

⚠️ **Safety Notes:**

- Relays switching AC mains must be properly isolated
- Use optocoupler modules for safety
- Never touch live connections
- Follow local electrical codes

---

## Quick Reference: ESP32 ADC Pins

| GPIO | ADC Channel | Notes |
|------|-------------|-------|
| 36   | ADC1_CH0    | VP, input only |
| 39   | ADC1_CH3    | VN, input only |
| 34   | ADC1_CH6    | Input only |
| 35   | ADC1_CH7    | Input only |
| 32   | ADC1_CH4    | Touch sensor |
| 33   | ADC1_CH5    | Touch sensor |
| 25   | ADC2_CH8    | DAC1 |
| 26   | ADC2_CH9    | DAC2 |
| 27   | ADC2_CH7    | Touch sensor |
| 14   | ADC2_CH6    | Touch sensor |
| 12   | ADC2_CH5    | Touch sensor |
| 13   | ADC2_CH4    | Touch sensor |
| 4    | ADC2_CH0    | Touch sensor |
| 2    | ADC2_CH2    | LED/Touch |
| 15   | ADC2_CH3    | Touch sensor |

⚠️ ADC2 cannot be used while WiFi is active!
