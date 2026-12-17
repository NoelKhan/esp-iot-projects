/**
 * File Manager Web UI
 * Browse, upload, delete files on SD/SPIFFS
 */

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <SD.h>
#include <FS.h>

#define SD_CS 5

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

AsyncWebServer server(80);

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>File Manager</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px}
.file{background:#1a1a1a;padding:15px;margin:10px 0;border-radius:8px;display:flex;justify-content:space-between}
button{background:#10b981;color:#000;border:none;padding:8px 15px;cursor:pointer;border-radius:5px}
.delete{background:#ef4444}
</style></head><body>
<h1>📁 File Manager</h1>
<input type="file" id="upload"><button onclick="uploadFile()">Upload</button>
<div id="files"></div>
<script>
function loadFiles(){
  fetch('/list').then(r=>r.json()).then(files=>{
    document.getElementById('files').innerHTML=files.map(f=>
      `<div class="file"><span>${f.name} (${f.size} bytes)</span>
      <button class="delete" onclick="deleteFile('${f.name}')">Delete</button></div>`
    ).join('');
  });
}
function deleteFile(name){
  fetch('/delete?file='+encodeURIComponent(name)).then(loadFiles);
}
function uploadFile(){
  let file=document.getElementById('upload').files[0];
  let formData=new FormData();
  formData.append('file',file);
  fetch('/upload',{method:'POST',body:formData}).then(loadFiles);
}
loadFiles();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n📁 File Manager\n");
  
  if (!SD.begin(SD_CS)) {
    Serial.println("❌ SD card failed!");
  } else {
    Serial.println("✅ SD card mounted");
  }
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ IP: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  
  server.on("/list", HTTP_GET, [](AsyncWebServerRequest *r){
    File root = SD.open("/");
    String json = "[";
    File file = root.openNextFile();
    while (file) {
      if (json.length() > 1) json += ",";
      json += "{\"name\":\"" + String(file.name()) + "\",\"size\":" + String(file.size()) + "}";
      file = root.openNextFile();
    }
    json += "]";
    r->send(200, "application/json", json);
  });
  
  server.on("/delete", HTTP_GET, [](AsyncWebServerRequest *r){
    SD.remove(r->arg("file"));
    r->send(200, "text/plain", "OK");
  });
  
  server.on("/upload", HTTP_POST, [](AsyncWebServerRequest *r){
    r->send(200);
  }, [](AsyncWebServerRequest *r, String filename, size_t index, uint8_t *data, size_t len, bool final){
    static File uploadFile;
    if (!index) {
      uploadFile = SD.open("/" + filename, FILE_WRITE);
    }
    uploadFile.write(data, len);
    if (final) {
      uploadFile.close();
    }
  });
  
  server.begin();
  Serial.println("📱 Manager ready!\n");
}

void loop() {
  delay(1000);
}
