/**
 * LoRa Gateway (SX1278/RFM95)
 * Long range communication (10km+)
 * Receive/transmit, node network
 */

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// LoRa pins
#define LORA_SCK   5
#define LORA_MISO  19
#define LORA_MOSI  27
#define LORA_CS    18
#define LORA_RST   14
#define LORA_DIO0  26

// LoRa frequency (915MHz US, 868MHz EU, 433MHz Asia)
#define LORA_FREQ  915E6

AsyncWebServer server(80);

String lastMessage = "Waiting...";
int messageCount = 0;
int rssi = 0;
float snr = 0;

void sendLoRaMessage(String msg) {
  LoRa.beginPacket();
  LoRa.print(msg);
  LoRa.endPacket();
  Serial.println("📤 Sent: " + msg);
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>LoRa Gateway</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#8b5cf6,#ec4899);padding:20px;border-radius:15px}
.message{background:#1a1a1a;padding:20px;margin:20px 0;border-radius:10px;border-left:4px solid #8b5cf6}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:15px;margin:20px 0}
.stat{background:#1a1a1a;padding:15px;border-radius:10px}
.value{font-size:32px;color:#8b5cf6;font-weight:bold}
input{width:80%;padding:15px;font-size:16px;margin:10px;background:#1a1a1a;color:#fff;border:2px solid #8b5cf6;border-radius:8px}
button{background:#8b5cf6;color:#fff;border:none;padding:15px 30px;font-size:16px;border-radius:8px;cursor:pointer}
</style></head><body>
<div class="header"><h1>📡 LoRa Gateway</h1></div>
<div class="stats">
  <div class="stat"><div class="value" id="count">0</div><div>Messages</div></div>
  <div class="stat"><div class="value" id="rssi">--</div><div>RSSI dBm</div></div>
  <div class="stat"><div class="value" id="snr">--</div><div>SNR dB</div></div>
</div>
<h3>Last Message:</h3>
<div class="message" id="message">Waiting...</div>
<h3>Send Message:</h3>
<input type="text" id="input" placeholder="Enter message">
<br><button onclick="send()">Send</button>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('message').textContent=d.message;
    document.getElementById('count').textContent=d.count;
    document.getElementById('rssi').textContent=d.rssi;
    document.getElementById('snr').textContent=d.snr.toFixed(1);
  });
}
function send(){
  let msg=document.getElementById('input').value;
  if(msg){
    fetch('/send?msg='+encodeURIComponent(msg));
    document.getElementById('input').value='';
  }
}
setInterval(update,1000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n📡 LoRa Gateway\n");
  
  // LoRa setup
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("❌ LoRa init failed!");
    while (1);
  }
  
  // LoRa configuration
  LoRa.setSpreadingFactor(7);     // 7-12, higher = longer range
  LoRa.setSignalBandwidth(125E3); // 125kHz
  LoRa.setCodingRate4(5);         // 5-8
  LoRa.setTxPower(20);            // 2-20 dBm
  
  Serial.println("✅ LoRa initialized");
  Serial.println("Frequency: " + String(LORA_FREQ/1E6) + " MHz");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    String json = "{\"message\":\"" + lastMessage + 
                  "\",\"count\":" + String(messageCount) + 
                  ",\"rssi\":" + String(rssi) + 
                  ",\"snr\":" + String(snr) + "}";
    r->send(200, "application/json", json);
  });
  
  server.on("/send", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("msg")) {
      sendLoRaMessage(r->getParam("msg")->value());
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("\n📻 Listening for LoRa messages...\n");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    lastMessage = "";
    while (LoRa.available()) {
      lastMessage += (char)LoRa.read();
    }
    
    rssi = LoRa.packetRssi();
    snr = LoRa.packetSnr();
    messageCount++;
    
    Serial.println("📥 Received: " + lastMessage);
    Serial.println("   RSSI: " + String(rssi) + " dBm");
    Serial.println("   SNR: " + String(snr) + " dB\n");
  }
  
  delay(10);
}

/*
 * LORA MODULES:
 * - SX1278 (RFM95): 433/868/915 MHz
 * - SX1276: Similar to SX1278
 * - Ra-02: Cheap alternative
 * - TTGO LoRa32: ESP32 + LoRa board
 * 
 * FREQUENCY BANDS:
 * - 433 MHz: Asia (good penetration)
 * - 868 MHz: Europe (best range)
 * - 915 MHz: Americas (license-free)
 * Check local regulations!
 * 
 * RANGE:
 * - Urban: 2-5 km
 * - Suburban: 5-10 km
 * - Rural: 10-15 km
 * - Line-of-sight: 20+ km
 * 
 * SPREADING FACTOR (SF):
 * SF7: Fast, short range
 * SF12: Slow, long range
 * Higher SF = better sensitivity
 * 
 * BANDWIDTH:
 * 125 kHz: Good for most uses
 * 250/500 kHz: Faster data rate
 * Lower = better sensitivity
 * 
 * APPLICATIONS:
 * - Remote sensors
 * - Agricultural monitoring
 * - Environmental sensing
 * - Asset tracking
 * - Smart cities
 * - Emergency communication
 * - IoT networks (LoRaWAN)
 * 
 * LORAWAN:
 * - Use The Things Network (TTN)
 * - Global IoT network
 * - Free tier available
 * - MQTT integration
 */
