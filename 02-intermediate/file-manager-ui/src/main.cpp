/**
 * File Manager UI - Web-based SD Card File Browser
 * Browse, upload, download, and delete files via web interface
 * Supports SD card and LittleFS storage
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <LittleFS.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Login for the web page
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";  // At least 8 characters. The web page stays off until you change this

// SD Card pins (VSPI default)
#define SD_CS_PIN 5
#define SD_SCK_PIN 18
#define SD_MISO_PIN 19
#define SD_MOSI_PIN 23

// Storage selection
enum StorageType { STORAGE_SD, STORAGE_LITTLEFS };
StorageType currentStorage = STORAGE_SD;

// ============ GLOBALS ============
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
bool sdCardMounted = false;
bool littlefsMounted = false;

// ============ HTML/CSS/JS UI ============
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32 File Manager</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    * { box-sizing: border-box; }
    body { font-family: Arial, sans-serif; margin: 0; padding: 20px; background: #f5f5f5; }
    h1 { color: #333; margin-bottom: 20px; }
    .container { max-width: 900px; margin: 0 auto; }
    .card { background: white; border-radius: 8px; padding: 20px; margin-bottom: 20px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }
    .storage-tabs { display: flex; gap: 10px; margin-bottom: 20px; }
    .storage-tabs button { padding: 10px 20px; border: none; border-radius: 4px; cursor: pointer; font-size: 14px; }
    .storage-tabs button.active { background: #2196F3; color: white; }
    .storage-tabs button:not(.active) { background: #ddd; }
    .path-bar { display: flex; align-items: center; margin-bottom: 15px; padding: 10px; background: #f0f0f0; border-radius: 4px; }
    .path-bar span { font-family: monospace; flex: 1; }
    .path-bar button { margin-left: 10px; }
    .file-list { border: 1px solid #ddd; border-radius: 4px; }
    .file-item { display: flex; align-items: center; padding: 12px 15px; border-bottom: 1px solid #eee; }
    .file-item:last-child { border-bottom: none; }
    .file-item:hover { background: #f9f9f9; }
    .file-icon { width: 24px; margin-right: 12px; font-size: 20px; }
    .file-name { flex: 1; cursor: pointer; color: #333; }
    .file-name:hover { color: #2196F3; }
    .file-size { color: #666; font-size: 13px; margin-right: 15px; min-width: 80px; text-align: right; }
    .file-actions { display: flex; gap: 8px; }
    .file-actions button { padding: 6px 12px; border: none; border-radius: 4px; cursor: pointer; font-size: 12px; }
    .btn-download { background: #4CAF50; color: white; }
    .btn-delete { background: #f44336; color: white; }
    .btn-primary { background: #2196F3; color: white; padding: 10px 20px; border: none; border-radius: 4px; cursor: pointer; }
    .upload-zone { border: 2px dashed #ccc; padding: 40px; text-align: center; border-radius: 8px; margin-top: 20px; }
    .upload-zone.dragover { border-color: #2196F3; background: #e3f2fd; }
    .upload-zone input[type=file] { display: none; }
    .status { padding: 10px; margin-top: 15px; border-radius: 4px; }
    .status.success { background: #e8f5e9; color: #2e7d32; }
    .status.error { background: #ffebee; color: #c62828; }
    .storage-info { display: flex; gap: 20px; margin-bottom: 20px; }
    .storage-info div { flex: 1; padding: 15px; background: #e3f2fd; border-radius: 4px; text-align: center; }
    .storage-info .label { font-size: 12px; color: #666; }
    .storage-info .value { font-size: 20px; font-weight: bold; color: #1976D2; }
    .progress-bar { width: 100%; height: 8px; background: #ddd; border-radius: 4px; overflow: hidden; }
    .progress-bar .fill { height: 100%; background: #4CAF50; transition: width 0.3s; }
    .modal { display: none; position: fixed; top: 0; left: 0; width: 100%; height: 100%; background: rgba(0,0,0,0.5); }
    .modal.active { display: flex; align-items: center; justify-content: center; }
    .modal-content { background: white; padding: 30px; border-radius: 8px; max-width: 400px; width: 90%; }
    .modal input { width: 100%; padding: 10px; margin: 10px 0; border: 1px solid #ddd; border-radius: 4px; }
    .modal-buttons { display: flex; gap: 10px; justify-content: flex-end; margin-top: 15px; }
  </style>
</head>
<body>
  <div class="container">
    <h1>📁 ESP32 File Manager</h1>
    
    <div class="storage-tabs">
      <button id="btn-sd" class="active" onclick="switchStorage('sd')">💾 SD Card</button>
      <button id="btn-littlefs" onclick="switchStorage('littlefs')">📦 LittleFS</button>
    </div>
    
    <div class="card">
      <div class="storage-info">
        <div>
          <div class="label">Total Space</div>
          <div class="value" id="total-space">--</div>
        </div>
        <div>
          <div class="label">Used Space</div>
          <div class="value" id="used-space">--</div>
        </div>
        <div>
          <div class="label">Free Space</div>
          <div class="value" id="free-space">--</div>
        </div>
      </div>
      <div class="progress-bar"><div class="fill" id="usage-bar" style="width: 0%"></div></div>
    </div>
    
    <div class="card">
      <div class="path-bar">
        <span id="current-path">/</span>
        <button class="btn-primary" onclick="navigateUp()">⬆️ Up</button>
        <button class="btn-primary" onclick="createFolder()">📁 New Folder</button>
        <button class="btn-primary" onclick="refresh()">🔄 Refresh</button>
      </div>
      
      <div class="file-list" id="file-list">
        <div class="file-item"><div class="file-name">Loading...</div></div>
      </div>
      
      <div class="upload-zone" id="upload-zone">
        <p>📤 Drag & drop files here or click to upload</p>
        <input type="file" id="file-input" multiple onchange="uploadFiles()">
        <button class="btn-primary" onclick="document.getElementById('file-input').click()">Select Files</button>
      </div>
      
      <div id="status" class="status" style="display: none;"></div>
    </div>
  </div>
  
  <div id="modal" class="modal">
    <div class="modal-content">
      <h3 id="modal-title">Create Folder</h3>
      <input type="text" id="modal-input" placeholder="Folder name">
      <div class="modal-buttons">
        <button onclick="closeModal()">Cancel</button>
        <button class="btn-primary" onclick="confirmModal()">Create</button>
      </div>
    </div>
  </div>
  
  <script>
    let currentPath = '/';
    let currentStorage = 'sd';
    let modalCallback = null;
    
    function switchStorage(storage) {
      currentStorage = storage;
      currentPath = '/';
      document.getElementById('btn-sd').classList.toggle('active', storage === 'sd');
      document.getElementById('btn-littlefs').classList.toggle('active', storage === 'littlefs');
      loadDirectory();
      loadStorageInfo();
    }
    
    async function loadDirectory() {
      try {
        const response = await fetch(`/api/list?path=${encodeURIComponent(currentPath)}&storage=${currentStorage}`);
        const data = await response.json();
        
        document.getElementById('current-path').textContent = currentPath;
        const fileList = document.getElementById('file-list');
        
        if (data.files.length === 0) {
          fileList.innerHTML = '<div class="file-item"><div class="file-name">📭 Empty folder</div></div>';
          return;
        }
        
        fileList.innerHTML = data.files.map(file => `
          <div class="file-item">
            <span class="file-icon">${file.isDir ? '📁' : getFileIcon(file.name)}</span>
            <span class="file-name" onclick="${file.isDir ? `navigateTo('${file.name}')` : ''}">${file.name}</span>
            <span class="file-size">${file.isDir ? '--' : formatSize(file.size)}</span>
            <div class="file-actions">
              ${!file.isDir ? `<button class="btn-download" onclick="downloadFile('${file.name}')">⬇️</button>` : ''}
              <button class="btn-delete" onclick="deleteFile('${file.name}', ${file.isDir})">🗑️</button>
            </div>
          </div>
        `).join('');
      } catch (e) {
        showStatus('Failed to load directory: ' + e.message, 'error');
      }
    }
    
    async function loadStorageInfo() {
      try {
        const response = await fetch(`/api/info?storage=${currentStorage}`);
        const data = await response.json();
        
        document.getElementById('total-space').textContent = formatSize(data.total);
        document.getElementById('used-space').textContent = formatSize(data.used);
        document.getElementById('free-space').textContent = formatSize(data.free);
        document.getElementById('usage-bar').style.width = ((data.used / data.total) * 100) + '%';
      } catch (e) {
        console.error('Failed to load storage info:', e);
      }
    }
    
    function navigateTo(folder) {
      currentPath = currentPath === '/' ? '/' + folder : currentPath + '/' + folder;
      loadDirectory();
    }
    
    function navigateUp() {
      if (currentPath === '/') return;
      const parts = currentPath.split('/').filter(p => p);
      parts.pop();
      currentPath = parts.length === 0 ? '/' : '/' + parts.join('/');
      loadDirectory();
    }
    
    function refresh() {
      loadDirectory();
      loadStorageInfo();
    }
    
    async function downloadFile(filename) {
      const path = currentPath === '/' ? '/' + filename : currentPath + '/' + filename;
      window.open(`/api/download?path=${encodeURIComponent(path)}&storage=${currentStorage}`, '_blank');
    }
    
    async function deleteFile(filename, isDir) {
      if (!confirm(`Delete ${isDir ? 'folder' : 'file'} "${filename}"?`)) return;
      
      try {
        const path = currentPath === '/' ? '/' + filename : currentPath + '/' + filename;
        const response = await fetch(`/api/delete?path=${encodeURIComponent(path)}&storage=${currentStorage}`, { method: 'DELETE', headers: { 'X-Web-UI': '1' } });
        const data = await response.json();
        
        if (data.success) {
          showStatus(`Deleted ${filename}`, 'success');
          loadDirectory();
          loadStorageInfo();
        } else {
          showStatus('Delete failed: ' + data.error, 'error');
        }
      } catch (e) {
        showStatus('Delete failed: ' + e.message, 'error');
      }
    }
    
    function createFolder() {
      document.getElementById('modal-title').textContent = 'Create Folder';
      document.getElementById('modal-input').value = '';
      document.getElementById('modal-input').placeholder = 'Folder name';
      document.getElementById('modal').classList.add('active');
      
      modalCallback = async (name) => {
        try {
          const path = currentPath === '/' ? '/' + name : currentPath + '/' + name;
          const response = await fetch(`/api/mkdir?path=${encodeURIComponent(path)}&storage=${currentStorage}`, { method: 'POST', headers: { 'X-Web-UI': '1' } });
          const data = await response.json();
          
          if (data.success) {
            showStatus(`Created folder ${name}`, 'success');
            loadDirectory();
          } else {
            showStatus('Create failed: ' + data.error, 'error');
          }
        } catch (e) {
          showStatus('Create failed: ' + e.message, 'error');
        }
      };
    }
    
    function closeModal() {
      document.getElementById('modal').classList.remove('active');
      modalCallback = null;
    }
    
    function confirmModal() {
      const value = document.getElementById('modal-input').value.trim();
      if (value && modalCallback) {
        modalCallback(value);
      }
      closeModal();
    }
    
    async function uploadFiles() {
      const input = document.getElementById('file-input');
      const files = input.files;
      
      if (files.length === 0) return;
      
      for (const file of files) {
        const formData = new FormData();
        formData.append('file', file);
        
        try {
          showStatus(`Uploading ${file.name}...`, 'success');
          
          const response = await fetch(`/api/upload?path=${encodeURIComponent(currentPath)}&storage=${currentStorage}`, {
            method: 'POST',
            headers: { 'X-Web-UI': '1' },
            body: formData
          });
          const data = await response.json();
          
          if (data.success) {
            showStatus(`Uploaded ${file.name}`, 'success');
          } else {
            showStatus(`Upload failed: ${data.error}`, 'error');
          }
        } catch (e) {
          showStatus(`Upload failed: ${e.message}`, 'error');
        }
      }
      
      input.value = '';
      loadDirectory();
      loadStorageInfo();
    }
    
    // Drag and drop
    const uploadZone = document.getElementById('upload-zone');
    uploadZone.addEventListener('dragover', (e) => {
      e.preventDefault();
      uploadZone.classList.add('dragover');
    });
    uploadZone.addEventListener('dragleave', () => {
      uploadZone.classList.remove('dragover');
    });
    uploadZone.addEventListener('drop', (e) => {
      e.preventDefault();
      uploadZone.classList.remove('dragover');
      const input = document.getElementById('file-input');
      input.files = e.dataTransfer.files;
      uploadFiles();
    });
    
    function showStatus(message, type) {
      const status = document.getElementById('status');
      status.textContent = message;
      status.className = 'status ' + type;
      status.style.display = 'block';
      setTimeout(() => { status.style.display = 'none'; }, 3000);
    }
    
    function formatSize(bytes) {
      if (bytes < 1024) return bytes + ' B';
      if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + ' KB';
      if (bytes < 1024 * 1024 * 1024) return (bytes / 1024 / 1024).toFixed(1) + ' MB';
      return (bytes / 1024 / 1024 / 1024).toFixed(1) + ' GB';
    }
    
    function getFileIcon(name) {
      const ext = name.split('.').pop().toLowerCase();
      const icons = {
        'txt': '📄', 'log': '📄', 'csv': '📊', 'json': '📋', 'xml': '📋',
        'jpg': '🖼️', 'jpeg': '🖼️', 'png': '🖼️', 'gif': '🖼️', 'bmp': '🖼️',
        'mp3': '🎵', 'wav': '🎵', 'mp4': '🎬', 'avi': '🎬',
        'html': '🌐', 'css': '🎨', 'js': '⚡', 'cpp': '💻', 'h': '💻',
        'zip': '📦', 'bin': '⚙️', 'hex': '⚙️'
      };
      return icons[ext] || '📄';
    }
    
    // Initial load
    loadDirectory();
    loadStorageInfo();
  </script>
</body>
</html>
)rawliteral";

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📁 File Manager UI Starting...");
  
  // Initialize SD Card
  SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  if (SD.begin(SD_CS_PIN)) {
    sdCardMounted = true;
    Serial.printf("✅ SD Card: %llu MB\n", SD.cardSize() / (1024 * 1024));
  } else {
    Serial.println("⚠️ SD Card not found");
  }
  
  // Initialize LittleFS
  if (LittleFS.begin(true)) {
    littlefsMounted = true;
    Serial.println("✅ LittleFS mounted");
  } else {
    Serial.println("⚠️ LittleFS mount failed");
  }
  
  // Connect WiFi
  Serial.printf("📶 Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n✅ Connected! IP: %s\n", WiFi.localIP().toString().c_str());
  
  server.addMiddleware(checkLogin);
  
  // Serve main page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });
  
  // API: List directory
  server.on("/api/list", HTTP_GET, [](AsyncWebServerRequest *request) {
    String path = request->hasParam("path") ? request->getParam("path")->value() : "/";
    String storage = request->hasParam("storage") ? request->getParam("storage")->value() : "sd";
    
    fs::FS* fs = (storage == "littlefs") ? (fs::FS*)&LittleFS : (fs::FS*)&SD;
    
    File dir = fs->open(path);
    if (!dir || !dir.isDirectory()) {
      request->send(400, "application/json", "{\"error\":\"Invalid directory\"}");
      return;
    }
    
    String json = "{\"files\":[";
    bool first = true;
    
    File file = dir.openNextFile();
    while (file) {
      if (!first) json += ",";
      first = false;
      
      json += "{\"name\":\"";
      json += file.name();
      json += "\",\"size\":";
      json += file.size();
      json += ",\"isDir\":";
      json += file.isDirectory() ? "true" : "false";
      json += "}";
      
      file = dir.openNextFile();
    }
    
    json += "]}";
    request->send(200, "application/json", json);
  });
  
  // API: Storage info
  server.on("/api/info", HTTP_GET, [](AsyncWebServerRequest *request) {
    String storage = request->hasParam("storage") ? request->getParam("storage")->value() : "sd";
    
    size_t total = 0, used = 0;
    
    if (storage == "littlefs") {
      total = LittleFS.totalBytes();
      used = LittleFS.usedBytes();
    } else {
      total = SD.totalBytes();
      used = SD.usedBytes();
    }
    
    String json = "{\"total\":" + String(total) + ",\"used\":" + String(used) + ",\"free\":" + String(total - used) + "}";
    request->send(200, "application/json", json);
  });
  
  // API: Download file
  server.on("/api/download", HTTP_GET, [](AsyncWebServerRequest *request) {
    String path = request->hasParam("path") ? request->getParam("path")->value() : "";
    String storage = request->hasParam("storage") ? request->getParam("storage")->value() : "sd";
    
    if (path.isEmpty()) {
      request->send(400, "application/json", "{\"error\":\"No path specified\"}");
      return;
    }
    
    fs::FS* fs = (storage == "littlefs") ? (fs::FS*)&LittleFS : (fs::FS*)&SD;
    
    if (!fs->exists(path)) {
      request->send(404, "application/json", "{\"error\":\"File not found\"}");
      return;
    }
    
    request->send(*fs, path, "application/octet-stream");
  });
  
  // API: Delete file/folder
  server.on("/api/delete", HTTP_DELETE, [](AsyncWebServerRequest *request) {
    String path = request->hasParam("path") ? request->getParam("path")->value() : "";
    String storage = request->hasParam("storage") ? request->getParam("storage")->value() : "sd";
    
    fs::FS* fs = (storage == "littlefs") ? (fs::FS*)&LittleFS : (fs::FS*)&SD;
    
    if (fs->remove(path) || fs->rmdir(path)) {
      request->send(200, "application/json", "{\"success\":true}");
    } else {
      request->send(400, "application/json", "{\"success\":false,\"error\":\"Delete failed\"}");
    }
  });
  
  // API: Create folder
  server.on("/api/mkdir", HTTP_POST, [](AsyncWebServerRequest *request) {
    String path = request->hasParam("path") ? request->getParam("path")->value() : "";
    String storage = request->hasParam("storage") ? request->getParam("storage")->value() : "sd";
    
    fs::FS* fs = (storage == "littlefs") ? (fs::FS*)&LittleFS : (fs::FS*)&SD;
    
    if (fs->mkdir(path)) {
      request->send(200, "application/json", "{\"success\":true}");
    } else {
      request->send(400, "application/json", "{\"success\":false,\"error\":\"Create failed\"}");
    }
  });
  
  // API: Upload file
  server.on("/api/upload", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      request->send(200, "application/json", "{\"success\":true}");
    },
    [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (whyRefused(request) != 0) return;  // Answered when the request is complete
      static File uploadFile;
      String storage = request->hasParam("storage") ? request->getParam("storage")->value() : "sd";
      String path = request->hasParam("path") ? request->getParam("path")->value() : "/";
      
      fs::FS* fs = (storage == "littlefs") ? (fs::FS*)&LittleFS : (fs::FS*)&SD;
      
      if (index == 0) {
        String fullPath = path;
        if (!fullPath.endsWith("/")) fullPath += "/";
        fullPath += filename;
        
        Serial.printf("📤 Uploading: %s\n", fullPath.c_str());
        uploadFile = fs->open(fullPath, FILE_WRITE);
      }
      
      if (uploadFile) {
        uploadFile.write(data, len);
      }
      
      if (final) {
        if (uploadFile) {
          uploadFile.close();
          Serial.printf("✅ Upload complete: %u bytes\n", index + len);
        }
      }
    }
  );
  
  server.begin();
  Serial.println("\n🌐 File Manager ready at http://" + WiFi.localIP().toString());
}

// ============ MAIN LOOP ============
void loop() {
  // Server runs asynchronously
  delay(10);
}
