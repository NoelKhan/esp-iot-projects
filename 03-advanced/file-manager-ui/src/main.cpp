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

// Login for the web page
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";  // At least 8 characters. The web page stays off until you change this

AsyncWebServer server(80);

// ============ LOGIN ============
// Returns 0 if the request may go on, otherwise the HTTP code to refuse it with.
// A request that changes something also needs the X-Web-UI header. Another website cannot add it, so it cannot use a
// login that the browser remembers.
int whyRefused(AsyncWebServerRequest *request) {
  if (strcmp(WEB_PASSWORD, "changeme") == 0 || strlen(WEB_PASSWORD) < 8) return 403;
  if (!request->authenticate(WEB_USER, WEB_PASSWORD)) return 401;
  if (request->method() != HTTP_GET && !request->hasHeader("X-Web-UI")) return 403;
  return 0;
}

// Runs before every page. Uploads and request bodies arrive earlier, so their handlers ask whyRefused() themselves.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}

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
  fetch('/delete?file='+encodeURIComponent(name),{method:'POST',headers:{'X-Web-UI':'1'}}).then(r=>{
    if(!r.ok)alert('Delete failed');
    loadFiles();
  });
}
function uploadFile(){
  let file=document.getElementById('upload').files[0];
  let formData=new FormData();
  formData.append('file',file);
  fetch('/upload',{method:'POST',headers:{'X-Web-UI':'1'},body:formData}).then(loadFiles);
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
  
  server.addMiddleware(checkLogin);
  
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
  
  server.on("/delete", HTTP_POST, [](AsyncWebServerRequest *r){
    // The list has names without the slash that SD.remove() needs
    if (SD.remove("/" + r->arg("file"))) r->send(200, "text/plain", "OK");
    else r->send(404, "text/plain", "Not deleted");
  });
  
  server.on("/upload", HTTP_POST, [](AsyncWebServerRequest *r){
    r->send(200);
  }, [](AsyncWebServerRequest *r, String filename, size_t index, uint8_t *data, size_t len, bool final){
    if (whyRefused(r) != 0) return;  // Answered when the request is complete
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
