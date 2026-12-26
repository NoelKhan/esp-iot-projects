/**
 * Real-time Charts Dashboard
 * Live data visualization with Chart.js
 * WebSocket streaming for instant updates
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
  #include <AsyncTCP.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESPAsyncTCP.h>
#endif

#include <ESPAsyncWebServer.h>
#include <AsyncWebSocket.h>
#include <ArduinoJson.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define SENSOR1_PIN 34
#define SENSOR2_PIN 35
#define LED_PIN 2

// ============ GLOBALS ============
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

unsigned long lastUpdate = 0;
const unsigned long UPDATE_INTERVAL = 1000;

// ============ CHART DASHBOARD HTML ============
const char dashboard_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Real-time Dashboard</title>
  <script src="https://cdn.jsdelivr.net/npm/chart.js@4.4.0/dist/chart.umd.min.js"></script>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #0a0a0a; color: white; }
    .header { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); padding: 20px; text-align: center; }
    .container { max-width: 1400px; margin: 20px auto; padding: 20px; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 20px; margin-bottom: 20px; }
    .card { background: #1a1a1a; border-radius: 15px; padding: 20px; }
    .stat { text-align: center; }
    .stat-value { font-size: 48px; font-weight: bold; color: #667eea; }
    .stat-label { color: #999; margin-top: 8px; }
    .chart-container { position: relative; height: 300px; }
    .status { padding: 10px; border-radius: 8px; text-align: center; margin-bottom: 20px; }
    .connected { background: #10b981; }
    .disconnected { background: #ef4444; }
  </style>
</head>
<body>
  <div class="header">
    <h1>📊 Real-time Dashboard</h1>
    <p id="connection" class="status disconnected">⚠️ Connecting...</p>
  </div>
  <div class="container">
    <div class="grid">
      <div class="card stat">
        <div class="stat-value" id="sensor1">0</div>
        <div class="stat-label">Sensor 1</div>
      </div>
      <div class="card stat">
        <div class="stat-value" id="sensor2">0</div>
        <div class="stat-label">Sensor 2</div>
      </div>
      <div class="card stat">
        <div class="stat-value" id="temp">0°C</div>
        <div class="stat-label">Temperature</div>
      </div>
      <div class="card stat">
        <div class="stat-value" id="uptime">0s</div>
        <div class="stat-label">Uptime</div>
      </div>
    </div>
    
    <div class="card">
      <h3>Sensor Trends (Last 60 seconds)</h3>
      <div class="chart-container">
        <canvas id="lineChart"></canvas>
      </div>
    </div>
    
    <div class="grid" style="margin-top: 20px;">
      <div class="card">
        <h3>Sensor 1 Distribution</h3>
        <div class="chart-container">
          <canvas id="barChart"></canvas>
        </div>
      </div>
      <div class="card">
        <h3>Sensor Values</h3>
        <div class="chart-container">
          <canvas id="doughnutChart"></canvas>
        </div>
      </div>
    </div>
  </div>
  
  <script>
    const maxDataPoints = 60;
    
    // Line Chart
    const lineCtx = document.getElementById('lineChart').getContext('2d');
    const lineChart = new Chart(lineCtx, {
      type: 'line',
      data: {
        labels: [],
        datasets: [
          {
            label: 'Sensor 1',
            data: [],
            borderColor: '#667eea',
            backgroundColor: 'rgba(102, 126, 234, 0.1)',
            tension: 0.4
          },
          {
            label: 'Sensor 2',
            data: [],
            borderColor: '#f59e0b',
            backgroundColor: 'rgba(245, 158, 11, 0.1)',
            tension: 0.4
          }
        ]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: {
          legend: { labels: { color: 'white' } }
        },
        scales: {
          x: { ticks: { color: 'white' }, grid: { color: '#333' } },
          y: { ticks: { color: 'white' }, grid: { color: '#333' } }
        }
      }
    });
    
    // Bar Chart
    const barCtx = document.getElementById('barChart').getContext('2d');
    const barChart = new Chart(barCtx, {
      type: 'bar',
      data: {
        labels: ['0-1000', '1000-2000', '2000-3000', '3000-4095'],
        datasets: [{
          label: 'Frequency',
          data: [0, 0, 0, 0],
          backgroundColor: ['#10b981', '#3b82f6', '#f59e0b', '#ef4444']
        }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { labels: { color: 'white' } } },
        scales: {
          x: { ticks: { color: 'white' }, grid: { color: '#333' } },
          y: { ticks: { color: 'white' }, grid: { color: '#333' } }
        }
      }
    });
    
    // Doughnut Chart
    const doughnutCtx = document.getElementById('doughnutChart').getContext('2d');
    const doughnutChart = new Chart(doughnutCtx, {
      type: 'doughnut',
      data: {
        labels: ['Sensor 1', 'Sensor 2'],
        datasets: [{
          data: [0, 0],
          backgroundColor: ['#667eea', '#f59e0b']
        }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { labels: { color: 'white' } } }
      }
    });
    
    // WebSocket connection
    function connect() {
      const socket = new WebSocket('ws://' + location.hostname + '/ws');
      
      socket.onopen = () => {
        document.getElementById('connection').textContent = '✅ Connected';
        document.getElementById('connection').className = 'status connected';
      };
    
      socket.onclose = () => {
        document.getElementById('connection').textContent = '⚠️ Disconnected';
        document.getElementById('connection').className = 'status disconnected';
        setTimeout(connect, 2000);  // Try again until the board answers
      };
    
      socket.onmessage = (event) => {
        const data = JSON.parse(event.data);
      
        // Update stats
        document.getElementById('sensor1').textContent = data.sensor1;
        document.getElementById('sensor2').textContent = data.sensor2;
        document.getElementById('temp').textContent = data.temp.toFixed(1) + '°C';
        document.getElementById('uptime').textContent = data.uptime + 's';
      
        // Update line chart
        if (lineChart.data.labels.length >= maxDataPoints) {
          lineChart.data.labels.shift();
          lineChart.data.datasets[0].data.shift();
          lineChart.data.datasets[1].data.shift();
        }
      
        const time = new Date().toLocaleTimeString();
        lineChart.data.labels.push(time);
        lineChart.data.datasets[0].data.push(data.sensor1);
        lineChart.data.datasets[1].data.push(data.sensor2);
        lineChart.update('none');
      
        // Update bar chart (distribution)
        const s1 = data.sensor1;
        if (s1 < 1000) barChart.data.datasets[0].data[0]++;
        else if (s1 < 2000) barChart.data.datasets[0].data[1]++;
        else if (s1 < 3000) barChart.data.datasets[0].data[2]++;
        else barChart.data.datasets[0].data[3]++;
        barChart.update('none');
      
        // Update doughnut chart
        doughnutChart.data.datasets[0].data = [data.sensor1, data.sensor2];
        doughnutChart.update('none');
      };
    }
    connect();
  </script>
</body>
</html>
)rawliteral";

// ============ WEBSOCKET HANDLER ============
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.println("📱 Client connected: " + String(client->id()));
  } else if (type == WS_EVT_DISCONNECT) {
    Serial.println("📱 Client disconnected: " + String(client->id()));
  }
}

void sendSensorData() {
  int sensor1 = analogRead(SENSOR1_PIN);
  int sensor2 = analogRead(SENSOR2_PIN);
  
  #ifdef ESP32
    float temp = temperatureRead();
  #else
    float temp = 25.0;  // Placeholder for ESP8266
  #endif
  
  unsigned long uptime = millis() / 1000;
  
  JsonDocument doc;
  doc["sensor1"] = sensor1;
  doc["sensor2"] = sensor2;
  doc["temp"] = temp;
  doc["uptime"] = uptime;
  
  String json;
  serializeJson(doc, json);
  
  ws.textAll(json);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📊 Real-time Charts Dashboard");
  Serial.println("==============================\n");
  
  pinMode(SENSOR1_PIN, INPUT);
  pinMode(SENSOR2_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  
  // Setup WebSocket
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  // Setup web server
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", dashboard_html);
  });
  
  server.begin();
  
  Serial.println("📊 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("✅ Ready!\n");
}

// ============ LOOP ============
void loop() {
  ws.cleanupClients();
  
  if (millis() - lastUpdate >= UPDATE_INTERVAL) {
    lastUpdate = millis();
    sendSensorData();
    
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  }
}

/*
 * REAL-TIME DASHBOARD FEATURES:
 * 
 * - Chart.js for professional visualization
 * - WebSocket for instant updates (no refresh!)
 * - Multiple chart types:
 *   • Line chart - trends over time
 *   • Bar chart - value distribution
 *   • Doughnut chart - current values
 * - Live statistics cards
 * - 60-second rolling window
 * - Auto-reconnect on disconnect
 * - Responsive design
 * 
 * CHART TYPES:
 * - Line: Time-series data
 * - Bar: Frequency/distribution
 * - Doughnut: Proportions
 * - Radar: Multi-dimensional
 * - Scatter: Correlation
 * - Mixed: Combined types
 * 
 * APPLICATIONS:
 * - Environmental monitoring
 * - Production dashboards
 * - System health monitoring
 * - Real-time analytics
 * - Industrial IoT
 * 
 * CUSTOMIZATION:
 * - Add more sensors
 * - Change update rate
 * - Different chart types
 * - Historical data storage
 * - Export to CSV
 * - Alerts/thresholds
 * 
 * PERFORMANCE:
 * - WebSocket is very efficient
 * - 1-second updates work well
 * - Can handle 100+ data points
 * - Multiple clients supported
 */
