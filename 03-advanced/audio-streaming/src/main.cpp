/**
 * ESP32 Audio Streaming Server
 * I2S DAC audio output, streaming from SD/web
 * MP3, WAV playback with web controls
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Audio.h>
#include <SD.h>
#include <atomic>
#include <mutex>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// I2S pins
#define I2S_DOUT 25
#define I2S_BCLK 27
#define I2S_LRC  26

// SD card on the default SPI pins (SCK 18, MISO 19, MOSI 23)
#define SD_CS 5

Audio audio;
AsyncWebServer server(80);

// The audio library may only be used from loop(). The web pages leave their wishes here
std::mutex wishMutex;      // For the next two
bool songChanged = false;
String nextSong = "";      // Empty: stop
std::atomic<int> wantedVolume(15);  // 0-21

void wishSong(const String& song) {
  std::lock_guard<std::mutex> lock(wishMutex);
  nextSong = song;
  songChanged = true;
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Audio Streamer</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
h1{color:#10b981}
button{background:#10b981;color:#000;border:none;padding:15px 30px;margin:10px;font-size:18px;border-radius:10px;cursor:pointer}
.stop{background:#ef4444}
input{width:80%;max-width:400px;padding:15px;font-size:16px;margin:20px}
#status{color:#fbbf24;margin:20px;font-size:18px}
</style></head><body>
<h1>🎵 Audio Streamer</h1>
<div id="status">Ready</div>
<input type="text" id="url" placeholder="Enter stream URL or file path" value="http://stream.example.com/radio.mp3">
<br><button onclick="play()">▶️ Play</button>
<button class="stop" onclick="stop()">⏹️ Stop</button>
<br><button onclick="vol('up')">🔊 Volume +</button>
<button onclick="vol('down')">🔉 Volume -</button>
<h3>Sample Streams:</h3>
<button onclick="playUrl('http://stream.radioparadise.com/aac-320')">Radio Paradise</button>
<button onclick="playUrl('http://live-radio01.mediahubaustralia.com/2TJW/mp3/')">2TJ</button>
<script>
function play(){fetch('/play?url='+encodeURIComponent(document.getElementById('url').value)).then(()=>
  document.getElementById('status').textContent='Playing...');}
function stop(){fetch('/stop').then(()=>document.getElementById('status').textContent='Stopped');}
function vol(d){fetch('/volume?dir='+d);}
function playUrl(url){document.getElementById('url').value=url;play();}
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🎵 Audio Streaming Server\n");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  if (!SD.begin(SD_CS)) Serial.println("⚠️ No SD card, web streams only");
  
  // I2S audio setup
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(wantedVolume);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "text/html", html); });
  
  server.on("/play", HTTP_GET, [](AsyncWebServerRequest *r){
    String url = r->hasParam("url") ? r->getParam("url")->value() : String("");
    if (url.length() == 0) {
      r->send(400, "text/plain", "No URL");
      return;
    }
    wishSong(url);
    r->send(200, "text/plain", "OK");
  });
  
  server.on("/stop", HTTP_GET, [](AsyncWebServerRequest *r){
    wishSong("");
    r->send(200, "text/plain", "Stopped");
  });
  
  server.on("/volume", HTTP_GET, [](AsyncWebServerRequest *r){
    if (r->hasParam("dir")) {
      int vol = wantedVolume;
      if (r->getParam("dir")->value() == "up") vol++;
      else vol--;
      vol = constrain(vol, 0, 21);
      wantedVolume = vol;
      Serial.println("🔊 Volume: " + String(vol));
    }
    r->send(200, "text/plain", "OK");
  });
  
  server.begin();
  Serial.println("📱 Dashboard: http://" + WiFi.localIP().toString());
}

void loop() {
  String song;
  bool changed;
  {
    std::lock_guard<std::mutex> lock(wishMutex);
    changed = songChanged;
    songChanged = false;
    song = nextSong;
  }
  if (changed) {
    if (song.length() == 0) {
      audio.stopSong();
    } else {
      Serial.println("▶️ Playing: " + song);
      if (song.startsWith("http")) audio.connecttohost(song.c_str());
      else audio.connecttoFS(SD, song.c_str());
    }
  }
  
  int volume = wantedVolume;
  if (volume != audio.getVolume()) audio.setVolume(volume);
  
  audio.loop();
}

// Audio events
void audio_info(const char *info){
  Serial.print("Info: "); Serial.println(info);
}
void audio_eof_mp3(const char *info){
  Serial.println("End of file");
}

/*
 * HARDWARE:
 * - MAX98357A I2S amplifier (3W)
 * - PCM5102A I2S DAC (line out)
 * - Or simple RC filter for testing
 * 
 * WIRING:
 * ESP32      MAX98357A
 * GPIO25  →  DIN (data)
 * GPIO27  →  BCLK (clock)
 * GPIO26  →  LRC (word select)
 * 5V      →  VIN
 * GND     →  GND
 * 
 * SUPPORTED:
 * - MP3, AAC, M4A, WAV, FLAC
 * - HTTP streams
 * - SD card files
 * - Internet radio
 * - Local audio files
 * 
 * APPLICATIONS:
 * - Internet radio
 * - Smart speaker
 * - Audio announcements
 * - Doorbell with custom sounds
 * - Music player
 * - TTS (text-to-speech)
 */
