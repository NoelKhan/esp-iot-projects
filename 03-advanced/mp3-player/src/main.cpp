/**
 * MP3 Player (DFPlayer Mini)
 * SD card MP3/WAV playback
 * Web controls, playlist, volume
 */

#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

DFRobotDFPlayerMini player;
AsyncWebServer server(80);

int currentTrack = 1;
int totalTracks = 0;
int currentVolume = 15;  // 0-30
bool isPlaying = false;

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>MP3 Player</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.player{background:linear-gradient(135deg,#6366f1,#8b5cf6);padding:30px;border-radius:20px;margin:20px auto;max-width:400px}
.track{font-size:48px;margin:20px;color:#fff}
.controls{display:flex;justify-content:center;gap:15px;margin:30px 0}
button{background:#10b981;color:#fff;border:none;width:60px;height:60px;font-size:24px;border-radius:50%;cursor:pointer;box-shadow:0 4px 12px rgba(0,0,0,0.3)}
button:active{transform:scale(0.95)}
.play{width:80px;height:80px;font-size:32px;background:#ef4444}
.volume{margin:30px 0}
input[type=range]{width:80%;height:8px;background:#444;border-radius:5px;outline:none}
.info{background:#1a1a1a;padding:15px;border-radius:10px;margin:20px 0}
</style></head><body>
<div class="player">
  <h1>🎵 MP3 Player</h1>
  <div class="track">Track <span id="track">1</span></div>
  <div style="color:#ddd">of <span id="total">0</span> tracks</div>
  <div class="controls">
    <button onclick="cmd('prev')">⏮</button>
    <button class="play" onclick="cmd('play')" id="playBtn">▶️</button>
    <button onclick="cmd('next')">⏭</button>
  </div>
  <div class="volume">
    🔊 Volume: <span id="vol">15</span>
    <br><input type="range" min="0" max="30" value="15" oninput="setVol(this.value)">
  </div>
</div>
<div class="info">Status: <span id="status">Ready</span></div>
<script>
function cmd(c){
  fetch('/cmd?action='+c).then(()=>update());
}
function setVol(v){
  document.getElementById('vol').textContent=v;
  fetch('/cmd?action=vol&value='+v);
}
function update(){
  fetch('/data').then(r=>r.json()).then(d=>{
    document.getElementById('track').textContent=d.track;
    document.getElementById('total').textContent=d.total;
    document.getElementById('vol').textContent=d.volume;
    document.getElementById('playBtn').textContent=d.playing?'⏸':'▶️';
    document.getElementById('status').textContent=d.status;
  });
}
setInterval(update,2000);
update();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);  // RX=16, TX=17
  
  Serial.println("\n🎵 MP3 Player\n");
  
  if (!player.begin(Serial2)) {
    Serial.println("❌ DFPlayer not found!");
    Serial.println("Check wiring and SD card");
    while (1);
  }
  
  Serial.println("✅ DFPlayer ready");
  
  delay(200);
  player.volume(currentVolume);
  totalTracks = player.readFileCounts();
  
  Serial.println("Total tracks: " + String(totalTracks));
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *r){
    String json = "{\"track\":" + String(currentTrack) + 
                  ",\"total\":" + String(totalTracks) + 
                  ",\"volume\":" + String(currentVolume) + 
                  ",\"playing\":" + (isPlaying ? "true" : "false") + 
                  ",\"status\":\"" + (isPlaying ? "Playing" : "Paused") + "\"}";
    r->send(200, "application/json", json);
  });
  
  server.on("/cmd", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("action")) {
      String action = r->getParam("action")->value();
      
      if (action == "play") {
        if (isPlaying) {
          player.pause();
          isPlaying = false;
          Serial.println("⏸ Paused");
        } else {
          player.start();
          isPlaying = true;
          Serial.println("▶️ Playing");
        }
      } else if (action == "next") {
        player.next();
        currentTrack++;
        if (currentTrack > totalTracks) currentTrack = 1;
        isPlaying = true;
        Serial.println("⏭ Next: Track " + String(currentTrack));
      } else if (action == "prev") {
        player.previous();
        currentTrack--;
        if (currentTrack < 1) currentTrack = totalTracks;
        isPlaying = true;
        Serial.println("⏮ Previous: Track " + String(currentTrack));
      } else if (action == "vol" && r->hasParam("value")) {
        currentVolume = r->getParam("value")->value().toInt();
        player.volume(currentVolume);
        Serial.println("🔊 Volume: " + String(currentVolume));
      }
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Player: http://" + WiFi.localIP().toString());
  Serial.println("✅ Ready to play\n");
}

void loop() {
  if (player.available()) {
    uint8_t type = player.readType();
    
    if (type == DFPlayerPlayFinished) {
      Serial.println("✅ Track finished");
      currentTrack++;
      if (currentTrack > totalTracks) currentTrack = 1;
      player.next();
    } else if (type == DFPlayerCardInserted) {
      Serial.println("💾 SD card inserted");
      totalTracks = player.readFileCounts();
    } else if (type == DFPlayerCardRemoved) {
      Serial.println("❌ SD card removed");
    } else if (type == DFPlayerError) {
      Serial.println("❌ Error: " + String(player.readType()));
    }
  }
  
  delay(100);
}

/*
 * DFPLAYER MINI:
 * - MP3/WAV playback
 * - SD card (FAT16/FAT32)
 * - Built-in amplifier (3W)
 * - Serial UART control
 * 
 * WIRING:
 * VCC → 5V (or 3.3V, check module)
 * GND → GND
 * TX  → GPIO16 (RX2)
 * RX  → GPIO17 (TX2)
 * SPK+/- → Speaker (8Ω 3W)
 * 
 * SD CARD FORMAT:
 * - FAT16 or FAT32
 * - Files: 0001.mp3, 0002.mp3...
 * - Folders: 01/001.mp3, 02/001.mp3
 * - Max 255 folders, 255 files each
 * 
 * AUDIO QUALITY:
 * - 44.1kHz/48kHz sample rate
 * - 128-320 kbps MP3
 * - 16-bit WAV
 * 
 * COMMANDS:
 * - Play/pause/stop
 * - Next/previous track
 * - Volume (0-30)
 * - Play specific track
 * - Play from folder
 * - Equalizer modes
 * 
 * APPLICATIONS:
 * - Music player
 * - Sound effects
 * - Voice announcements
 * - Doorbell chimes
 * - Alarm sounds
 * - Interactive toys
 * - Audio guide
 */
