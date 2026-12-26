# Air Quality Monitor with ESP32

**Monitor PM2.5, VOCs, CO2, temperature, and humidity**

Ideas and examples for indoor air quality stations.

**What the sketch in `src/main.cpp` does**: shows PM2.5 and PM10 from a PMS5003 and TVOC and estimated CO2 from a CCS811 on a
web page. It has no temperature or humidity, no alerts and no real CO2 sensor. A value without a working sensor is shown as `--`.
It compiles, but it has not been tested with real sensors. Do not use it as a safety device: it does not warn of carbon
monoxide, gas or smoke. Everything else on this page is background and example code that is not part of the sketch.

---

## 📋 Why Monitor Air Quality?

### Health Impact

**Poor air quality causes**:

- Respiratory problems (asthma, allergies)
- Headaches, fatigue
- Reduced cognitive performance
- Long-term: cardiovascular disease, cancer

**Common indoor pollutants**:

- **PM2.5/PM10**: Particulate matter (dust, smoke, pollen)
- **VOCs**: Volatile organic compounds (paint, cleaners, furniture)
- **CO2**: Carbon dioxide (indicates poor ventilation)
- **Formaldehyde**: From furniture, flooring
- **Radon**: Radioactive gas (basements)

---

### What to Measure

| Parameter        | Sensor          | Good Level  | Unhealthy    | Source                      |
| ---------------- | --------------- | ----------- | ------------ | --------------------------- |
| **PM2.5**        | PMS5003, SDS011 | <12 µg/m³   | >35 µg/m³    | Smoke, dust, pollen         |
| **PM10**         | PMS5003, SDS011 | <50 µg/m³   | >150 µg/m³   | Dust, pollen                |
| **VOCs**         | CCS811, SGP30   | <400 ppb    | >1000 ppb    | Paint, cleaners, furniture  |
| **CO2**          | SCD30, MH-Z19   | <800 ppm    | >1500 ppm    | Breathing, poor ventilation |
| **Temperature**  | BME680, DHT22   | 18-24°C     | <15 or >30°C | Comfort                     |
| **Humidity**     | BME680, DHT22   | 40-60%      | <30% or >70% | Mold risk (high), dry (low) |
| **Formaldehyde** | ZE08-CH2O       | <0.08 mg/m³ | >0.3 mg/m³   | Furniture, flooring         |

---

## 🛠️ Hardware Options

### Budget Setup ($50-100)

**Sensors**:

- **PMS5003** (PM2.5/PM10): $15-25
- **CCS811** (VOC/eCO2): $10-15
- **DHT22** (temp/humidity): $5-10
- **ESP32 DevKit**: $5-10
- **0.96" OLED display**: $5-8

**Total**: ~$50-70

---

### Professional Setup ($150-300)

**Sensors**:

- **PMS5003** or **SDS011** (PM2.5/PM10): $20-35
- **BME680** (temp/humidity/VOC/pressure): $20-30
- **SCD30** (CO2/temp/humidity): $50-70 (true CO2, not estimated!)
- **ZE08-CH2O** (formaldehyde): $25-40
- **ESP32 DevKit**: $5-10
- **2.8" TFT display** (ILI9341): $15-20

**Total**: ~$150-200

---

## 📊 Sensor Details

### 1. PMS5003 (Particulate Matter)

**What it measures**: PM1.0, PM2.5, PM10 (particulate matter)

**How it works**: Laser scattering (counts particles by size)

**Interface**: UART (serial)

**Power**: 5V, 100mA (active), 5mA (sleep)

**Response time**: <10 seconds

**Price**: $15-25

**Wiring**:

```
PMS5003    →  ESP32
------------------------
VCC (5V)   →  5V
GND        →  GND
TX         →  GPIO 16 (RX2)
RX         →  GPIO 17 (TX2)
SET        →  GPIO 4 (sleep control, optional)
```

---

### 2. CCS811 (VOC Sensor)

**What it measures**:

- **TVOC**: Total Volatile Organic Compounds (ppb)
- **eCO2**: Equivalent CO2 (estimated, 400-8192 ppm)

**How it works**: Metal oxide gas sensor (heated element)

**Interface**: I2C (0x5A or 0x5B)

**Power**: 3.3V, 30mA (heated), 6µA (idle)

**Warm-up time**: 20 minutes (accurate readings after 48 hours)

**Price**: $10-15

**Note**: eCO2 is ESTIMATED from VOC, not true CO2! Use SCD30/MH-Z19 for real CO2.

**Wiring**:

```
CCS811     →  ESP32
------------------------
VCC        →  3.3V
GND        →  GND
SDA        →  GPIO 21 (SDA)
SCL        →  GPIO 22 (SCL)
WAK        →  GND (always awake)
```

---

### 3. SCD30 (True CO2 Sensor) ⭐ Recommended

**What it measures**: CO2 (400-10000 ppm), temperature, humidity

**How it works**: NDIR (Non-Dispersive Infrared) - Gold standard!

**Interface**: I2C (0x61)

**Power**: 3.3-5V, 75mA (measurement), 3mA (idle)

**Accuracy**: ±30 ppm ±3% (excellent!)

**Response time**: 20 seconds

**Price**: $50-70

**Why better than CCS811**:

- ✅ Real CO2 (not estimated)
- ✅ Much more accurate
- ✅ Includes temp + humidity

**Wiring**:

```
SCD30      →  ESP32
------------------------
VIN        →  5V (or 3.3V)
GND        →  GND
SDA        →  GPIO 21
SCL        →  GPIO 22
```

---

### 4. BME680 (Environmental Sensor)

**What it measures**: Temperature, humidity, pressure, gas (VOC-like)

**Interface**: I2C (0x76 or 0x77) or SPI

**Power**: 3.3V, 12mA (active), 0.15µA (sleep)

**Price**: $20-30

**Advantages**: 4-in-1 sensor (temp, humidity, pressure, air quality index)

**Wiring**:

```
BME680     →  ESP32
------------------------
VCC        →  3.3V
GND        →  GND
SDA        →  GPIO 21
SCL        →  GPIO 22
```

---

## 💡 Project 1: Basic Air Quality Monitor

### Hardware

- ESP32 DevKit
- PMS5003 (PM sensor)
- CCS811 (VOC sensor)
- 0.96" OLED display
- Breadboard + wires

---

### Libraries (PlatformIO)

```ini
[env:esp32]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps =
    adafruit/Adafruit CCS811 Library@^1.1.1
    adafruit/Adafruit BME680 Library@^2.0.2
    adafruit/Adafruit SSD1306@^2.5.7
    adafruit/Adafruit GFX Library@^1.11.3
monitor_speed = 115200
```

---

### Code: Read PMS5003

```cpp
#include <Arduino.h>

#define PMS_RX 16
#define PMS_TX 17

// PMS5003 data structure
struct PMSData {
    uint16_t pm1_0_standard;
    uint16_t pm2_5_standard;
    uint16_t pm10_standard;
    uint16_t pm1_0_env;
    uint16_t pm2_5_env;
    uint16_t pm10_env;
};

PMSData pmsData;

void setup() {
    Serial.begin(115200);
    Serial2.begin(9600, SERIAL_8N1, PMS_RX, PMS_TX);

    Serial.println("PMS5003 Air Quality Monitor");
}

bool readPMSData(PMSData* data) {
    // Skip to the start of a message (0x42 0x4D)
    while (Serial2.available() && Serial2.peek() != 0x42) Serial2.read();
    if (Serial2.available() < 32) return false;

    uint8_t buffer[32];
    uint16_t sum = 0;

    // Read 32 bytes
    for (int i = 0; i < 32; i++) {
        buffer[i] = Serial2.read();
        if (i < 30) sum += buffer[i];  // Checksum excludes last 2 bytes
    }

    // Verify start bytes
    if (buffer[0] != 0x42 || buffer[1] != 0x4D) return false;

    // Verify checksum
    uint16_t checksum = (buffer[30] << 8) | buffer[31];
    if (sum != checksum) return false;

    // Parse data (big-endian)
    data->pm1_0_standard = (buffer[4] << 8) | buffer[5];
    data->pm2_5_standard = (buffer[6] << 8) | buffer[7];
    data->pm10_standard = (buffer[8] << 8) | buffer[9];
    data->pm1_0_env = (buffer[10] << 8) | buffer[11];
    data->pm2_5_env = (buffer[12] << 8) | buffer[13];
    data->pm10_env = (buffer[14] << 8) | buffer[15];

    return true;
}

void loop() {
    if (readPMSData(&pmsData)) {
        Serial.println("==== Air Quality ====");
        Serial.printf("PM1.0:  %d µg/m³\n", pmsData.pm1_0_env);
        Serial.printf("PM2.5:  %d µg/m³\n", pmsData.pm2_5_env);
        Serial.printf("PM10:   %d µg/m³\n", pmsData.pm10_env);
        Serial.println();

        // Air quality rating
        if (pmsData.pm2_5_env < 12) {
            Serial.println("Air Quality: GOOD");
        } else if (pmsData.pm2_5_env < 35) {
            Serial.println("Air Quality: MODERATE");
        } else if (pmsData.pm2_5_env < 55) {
            Serial.println("Air Quality: UNHEALTHY (Sensitive)");
        } else {
            Serial.println("Air Quality: UNHEALTHY");
        }
    }

    delay(2000);
}
```

**Output**:

```
==== Air Quality ====
PM1.0:  8 µg/m³
PM2.5:  12 µg/m³
PM10:   15 µg/m³
Air Quality: GOOD
```

---

## 🌐 Project 2: Web Dashboard

### Full System

**Sensors**: PMS5003, CCS811, BME680
**Display**: OLED + web interface
**Features**: WiFi, MQTT, local storage

---

### Code: Multi-Sensor + Web Server

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_CCS811.h>
#include <Adafruit_BME680.h>
#include <Adafruit_SSD1306.h>

// WiFi credentials
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

WebServer server(80);
Adafruit_CCS811 ccs;
Adafruit_BME680 bme;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

// Global sensor data
struct SensorData {
    bool pmValid;  // false until the first particle reading
    uint16_t pm2_5;
    uint16_t pm10;
    uint16_t tvoc;
    uint16_t eco2;
    float temp;
    float humidity;
    float pressure;
} sensorData;

void setup() {
    Serial.begin(115200);
    Wire.begin();

    // Initialize sensors
    if (!ccs.begin()) {
        Serial.println("CCS811 not found!");
    }
    if (!bme.begin()) {
        Serial.println("BME680 not found!");
    }
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("OLED not found!");
    }

    // BME680 oversampling
    bme.setTemperatureOversampling(BME680_OS_8X);
    bme.setHumidityOversampling(BME680_OS_2X);
    bme.setPressureOversampling(BME680_OS_4X);
    bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
    bme.setGasHeater(320, 150);  // 320°C for 150ms

    // Connect WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
    }
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    // Web server routes
    server.on("/", handleRoot);
    server.on("/data", handleData);
    server.begin();

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.display();
}

void loop() {
    server.handleClient();

    // Read sensors every 2 seconds
    static unsigned long lastRead = 0;
    if (millis() - lastRead > 2000) {
        readSensors();
        updateDisplay();
        lastRead = millis();
    }
}

void readSensors() {
    // Read PMS5003 (PM data). Copy PMSData, readPMSData() and the Serial2.begin() line from Project 1.
    PMSData pms;
    if (readPMSData(&pms)) {
        sensorData.pm2_5 = pms.pm2_5_env;
        sensorData.pm10 = pms.pm10_env;
        sensorData.pmValid = true;
    }

    // Read CCS811 (VOC + eCO2)
    if (ccs.available()) {
        if (!ccs.readData()) {
            sensorData.tvoc = ccs.getTVOC();
            sensorData.eco2 = ccs.geteCO2();
        }
    }

    // Read BME680 (temp, humidity, pressure)
    if (bme.performReading()) {
        sensorData.temp = bme.temperature;
        sensorData.humidity = bme.humidity;
        sensorData.pressure = bme.pressure / 100.0;  // hPa
    }
}

void updateDisplay() {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(1);

    display.printf("PM2.5: %d ug/m3\n", sensorData.pm2_5);
    display.printf("PM10:  %d ug/m3\n", sensorData.pm10);
    display.printf("VOC:   %d ppb\n", sensorData.tvoc);
    display.printf("CO2:   %d ppm\n", sensorData.eco2);
    display.printf("Temp:  %.1fC\n", sensorData.temp);
    display.printf("Hum:   %.0f%%\n", sensorData.humidity);

    // Air quality status
    display.setTextSize(2);
    display.setCursor(0, 56);
    if (!sensorData.pmValid) {
        display.print("NO DATA");
    } else if (sensorData.pm2_5 < 12) {
        display.print("GOOD");
    } else if (sensorData.pm2_5 < 35) {
        display.print("OK");
    } else {
        display.print("BAD");
    }

    display.display();
}

void handleRoot() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>Air Quality Monitor</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body {
            font-family: Arial, sans-serif;
            max-width: 800px;
            margin: 50px auto;
            padding: 20px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
        }
        .container {
            background: rgba(255,255,255,0.1);
            backdrop-filter: blur(10px);
            border-radius: 20px;
            padding: 30px;
            box-shadow: 0 8px 32px rgba(0,0,0,0.3);
        }
        h1 { text-align: center; margin-top: 0; }
        .metric {
            background: rgba(255,255,255,0.15);
            padding: 20px;
            margin: 15px 0;
            border-radius: 15px;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }
        .metric-name {
            font-size: 20px;
            font-weight: bold;
        }
        .metric-value {
            font-size: 32px;
            font-weight: bold;
        }
        .metric-unit {
            font-size: 14px;
            opacity: 0.8;
        }
        .status {
            text-align: center;
            font-size: 48px;
            font-weight: bold;
            margin: 30px 0;
            padding: 30px;
            border-radius: 20px;
            background: rgba(255,255,255,0.2);
        }
        .good { color: #4CAF50; }
        .moderate { color: #FFC107; }
        .bad { color: #F44336; }
    </style>
</head>
<body>
    <div class="container">
        <h1>🌱 Air Quality Monitor</h1>

        <div id="status" class="status">Loading...</div>

        <div class="metric">
            <div class="metric-name">PM2.5</div>
            <div>
                <span class="metric-value" id="pm25">--</span>
                <span class="metric-unit">µg/m³</span>
            </div>
        </div>

        <div class="metric">
            <div class="metric-name">PM10</div>
            <div>
                <span class="metric-value" id="pm10">--</span>
                <span class="metric-unit">µg/m³</span>
            </div>
        </div>

        <div class="metric">
            <div class="metric-name">VOC</div>
            <div>
                <span class="metric-value" id="tvoc">--</span>
                <span class="metric-unit">ppb</span>
            </div>
        </div>

        <div class="metric">
            <div class="metric-name">CO2 (est)</div>
            <div>
                <span class="metric-value" id="eco2">--</span>
                <span class="metric-unit">ppm</span>
            </div>
        </div>

        <div class="metric">
            <div class="metric-name">Temperature</div>
            <div>
                <span class="metric-value" id="temp">--</span>
                <span class="metric-unit">°C</span>
            </div>
        </div>

        <div class="metric">
            <div class="metric-name">Humidity</div>
            <div>
                <span class="metric-value" id="humidity">--</span>
                <span class="metric-unit">%</span>
            </div>
        </div>
    </div>

    <script>
        function updateData() {
            fetch('/data')
                .then(r => r.json())
                .then(data => {
                    document.getElementById('pm25').textContent = data.pm2_5 ?? '--';
                    document.getElementById('pm10').textContent = data.pm10 ?? '--';
                    document.getElementById('tvoc').textContent = data.tvoc;
                    document.getElementById('eco2').textContent = data.eco2;
                    document.getElementById('temp').textContent = data.temp.toFixed(1);
                    document.getElementById('humidity').textContent = data.humidity.toFixed(0);

                    // Air quality status
                    const statusEl = document.getElementById('status');
                    if (data.pm2_5 === null) {
                        statusEl.textContent = 'NO DATA';
                        statusEl.className = 'status';
                    } else if (data.pm2_5 < 12) {
                        statusEl.textContent = 'GOOD';
                        statusEl.className = 'status good';
                    } else if (data.pm2_5 < 35) {
                        statusEl.textContent = 'MODERATE';
                        statusEl.className = 'status moderate';
                    } else {
                        statusEl.textContent = 'UNHEALTHY';
                        statusEl.className = 'status bad';
                    }
                });
        }

        updateData();
        setInterval(updateData, 2000);  // Update every 2 seconds
    </script>
</body>
</html>
)rawliteral";

    server.send(200, "text/html", html);
}

void handleData() {
    String json = "{";
    json += "\"pm2_5\":" + (sensorData.pmValid ? String(sensorData.pm2_5) : String("null")) + ",";
    json += "\"pm10\":" + (sensorData.pmValid ? String(sensorData.pm10) : String("null")) + ",";
    json += "\"tvoc\":" + String(sensorData.tvoc) + ",";
    json += "\"eco2\":" + String(sensorData.eco2) + ",";
    json += "\"temp\":" + String(sensorData.temp, 1) + ",";
    json += "\"humidity\":" + String(sensorData.humidity, 1);
    json += "}";

    server.send(200, "application/json", json);
}
```

**Access**: Open browser to `http://192.168.x.x` (ESP32's IP)

---

## 💰 Commercial Applications

### 1. Smart Home Air Quality

**Product**: Complete air quality monitor

- Hardware cost: $80-120
- **Sell for**: $200-400
- Target: Health-conscious homeowners

**Features**:

- Real-time monitoring
- Alerts (SMS/email when poor air)
- Integration with Home Assistant
- Mobile app (Blynk or custom)

---

### 2. Office Air Quality System

**Service**: Install multi-room monitoring

- 5-20 monitors per building
- Central dashboard (shows all rooms)
- Historical data + reports

**Pricing**: $3,000-15,000 per building

**Clients**: Corporate offices, schools, hospitals

---

### 3. Data Logging Service

**Subscription model**:

- Sell hardware: $150-250
- Cloud storage + analysis: $5-15/month
- Generate PDF reports (monthly)

**Target**: Businesses requiring compliance (OSHA, LEED)

---

## 📚 Resources

**Sensors**:

- **PMS5003**: $15-25 (Adafruit, Amazon)
- **SCD30**: $50-70 (CO2 sensor, best accuracy)
- **CCS811**: $10-15 (VOC sensor)
- **BME680**: $20-30 (4-in-1 environmental)

**Documentation**:

- PMS5003 datasheet: http://www.aqmd.gov/docs/default-source/aq-spec/resources-page/plantower-pms5003-manual_v2-3.pdf
- SCD30 library: https://github.com/adafruit/Adafruit_SCD30

**YouTube**:

- "ESP32 Air Quality Monitor" (Andreas Spiess)
- "Build Air Quality Sensor" (DroneBot Workshop)

---

**🌱 Monitor your air, breathe easier!** 🏠
