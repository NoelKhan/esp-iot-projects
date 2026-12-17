/**
 * Barcode Scanner (GM67 / Serial Scanner)
 * 1D/2D barcode reading
 * Product lookup, inventory tracking
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

AsyncWebServer server(80);

// GM67 connected to Serial2
#define RXD2 16
#define TXD2 17

String lastBarcode = "";
String barcodeHistory[20];
int historyIndex = 0;
int scanCount = 0;

struct Product {
  String code;
  String name;
  float price;
};

// Sample product database
Product products[] = {
  {"7501055300891", "Coca Cola 600ml", 1.50},
  {"078000082074", "Pringles Original", 2.99},
  {"7501000111510", "Sabritas 45g", 1.25},
  {"012000161155", "Pepsi 600ml", 1.45},
  {"040000500032", "M&Ms Peanut", 1.99},
  {"041220567898", "Snickers Bar", 1.20},
  {"0", "Unknown Product", 0.00}
};

String lookupProduct(String barcode) {
  for (int i = 0; i < sizeof(products)/sizeof(products[0]) - 1; i++) {
    if (products[i].code == barcode) {
      return products[i].name;
    }
  }
  return "Unknown Product";
}

float getPrice(String barcode) {
  for (int i = 0; i < sizeof(products)/sizeof(products[0]) - 1; i++) {
    if (products[i].code == barcode) {
      return products[i].price;
    }
  }
  return 0.00;
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Barcode Scanner</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#10b981,#3b82f6);padding:20px;border-radius:15px}
.scanner{font-size:72px;margin:30px}
.barcode{background:#1a1a1a;padding:20px;margin:20px 0;border-radius:10px;font-size:32px;color:#10b981;font-family:monospace}
.product{font-size:24px;color:#fff;margin:10px}
.price{font-size:48px;color:#fbbf24;font-weight:bold;margin:20px}
.history{background:#1a1a1a;padding:20px;border-radius:10px;margin:20px 0;max-height:300px;overflow-y:auto;text-align:left}
.item{padding:10px;margin:5px 0;background:#2a2a2a;border-radius:5px}
.stats{display:grid;grid-template-columns:repeat(2,1fr);gap:15px;margin:20px 0}
.stat{background:#1a1a1a;padding:20px;border-radius:10px}
.value{font-size:32px;color:#10b981;font-weight:bold}
</style></head><body>
<div class="header"><h1>🔍 Barcode Scanner</h1></div>
<div class="scanner">📱</div>
<div class="barcode" id="barcode">Waiting for scan...</div>
<div class="product" id="product"></div>
<div class="price" id="price"></div>
<div class="stats">
  <div class="stat"><div class="value" id="count">0</div><div>Total Scans</div></div>
  <div class="stat"><div class="value" id="total">$0.00</div><div>Total Value</div></div>
</div>
<h3>Scan History:</h3>
<div class="history" id="history"></div>
<script>
let total=0;
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    if(d.barcode){
      document.getElementById('barcode').textContent=d.barcode;
      document.getElementById('product').textContent=d.product;
      document.getElementById('price').textContent='$'+d.price.toFixed(2);
      document.getElementById('count').textContent=d.count;
      
      total+=d.price;
      document.getElementById('total').textContent='$'+total.toFixed(2);
      
      let item=document.createElement('div');
      item.className='item';
      item.innerHTML='<strong>'+d.product+'</strong><br>'+d.barcode+' - $'+d.price.toFixed(2);
      document.getElementById('history').insertBefore(item,document.getElementById('history').firstChild);
    }
  });
}
setInterval(update,500);
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);
  
  Serial.println("\n🔍 Barcode Scanner\n");
  Serial.println("Scanner Types:");
  Serial.println("- GM67 1D/2D Scanner");
  Serial.println("- GM66 Mini Scanner");
  Serial.println("- QR Code Scanners");
  Serial.println();
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    if (lastBarcode != "") {
      String product = lookupProduct(lastBarcode);
      float price = getPrice(lastBarcode);
      
      String json = "{\"barcode\":\"" + lastBarcode + 
                    "\",\"product\":\"" + product + 
                    "\",\"price\":" + String(price, 2) + 
                    ",\"count\":" + String(scanCount) + "}";
      
      lastBarcode = "";  // Clear after sending
      r->send(200, "application/json", json);
    } else {
      r->send(200, "application/json", "{}");
    }
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
  Serial.println("✅ Ready to scan\n");
}

void loop() {
  if (Serial2.available()) {
    String barcode = Serial2.readStringUntil('\n');
    barcode.trim();
    
    if (barcode.length() > 0) {
      lastBarcode = barcode;
      scanCount++;
      
      String product = lookupProduct(barcode);
      float price = getPrice(barcode);
      
      // Store in history
      barcodeHistory[historyIndex] = barcode;
      historyIndex = (historyIndex + 1) % 20;
      
      Serial.println("📊 Scan #" + String(scanCount));
      Serial.println("   Barcode: " + barcode);
      Serial.println("   Product: " + product);
      Serial.println("   Price: $" + String(price, 2));
      Serial.println();
      
      // Beep confirmation (if scanner has buzzer)
      Serial2.print("\x1B[0q");  // Command to beep (GM67)
    }
  }
  
  delay(10);
}

/*
 * BARCODE SCANNERS:
 * 
 * GM67 1D/2D Scanner:
 * - USB or Serial interface
 * - Reads QR, DataMatrix, PDF417
 * - EAN-13, UPC-A, Code 128
 * - Auto-scan mode
 * - Fast read speed
 * 
 * WIRING (Serial Mode):
 * VCC → 5V
 * GND → GND
 * TX  → GPIO16 (RX2)
 * RX  → GPIO17 (TX2)
 * 
 * BARCODE TYPES:
 * 1D Barcodes:
 * - EAN-13: Products (13 digits)
 * - UPC-A: US products (12 digits)
 * - Code 128: General purpose
 * - Code 39: Alphanumeric
 * 
 * 2D Barcodes:
 * - QR Code: URLs, text, data
 * - DataMatrix: Small parts
 * - PDF417: Driver licenses
 * - Aztec Code: Tickets
 * 
 * CONFIGURATION:
 * - Baud rate: 9600, 115200
 * - Output format: ASCII
 * - Suffix: CR, LF, CR+LF
 * - Prefix: Custom string
 * - Continuous/Manual scan mode
 * 
 * PRODUCT LOOKUP:
 * - Local database
 * - UPC Database API
 * - Open Food Facts
 * - Barcode Lookup API
 * - Custom inventory system
 * 
 * APPLICATIONS:
 * - Point of Sale (POS)
 * - Inventory management
 * - Asset tracking
 * - Library systems
 * - Warehouse logistics
 * - Ticket validation
 * - Access control
 * - Package sorting
 * 
 * IMPROVEMENTS:
 * - Database integration
 * - Price calculation
 * - Stock management
 * - Receipt generation
 * - Multi-store sync
 * - Analytics dashboard
 * - Offline mode
 */
