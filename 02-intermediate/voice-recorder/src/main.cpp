/**
 * Voice Recorder (I2S INMP441 Microphone)
 * Record audio to SD card
 * WAV file format, playback
 */

#include <Arduino.h>
#include <driver/i2s.h>
#include <SD.h>
#include <SPI.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <atomic>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Login for the web page. The page refuses everything until you set your own password (8 characters or more)
const char* WEB_USER = "admin";
const char* WEB_PASSWORD = "changeme";

// I2S Microphone pins (INMP441)
#define I2S_WS  25   // LRCLK
#define I2S_SD  33   // DOUT
#define I2S_SCK 32   // BCLK

#define SD_CS 5

#define SAMPLE_RATE 16000
#define RECORD_TIME 10  // seconds

AsyncWebServer server(80);

// The web page asks, loop() records. Ten seconds of work inside a web handler would restart the board
std::atomic<bool> recordRequested(false);
std::atomic<bool> isRecording(false);
std::atomic<bool> lastRecordingOk(true);
int recordingCount = 0;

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

// Runs before every page.
void checkLogin(AsyncWebServerRequest *request, ArMiddlewareNext next) {
  int code = whyRefused(request);
  if (code == 0) next();
  else if (code == 401) request->requestAuthentication();
  else request->send(code, "text/plain", "Refused. Set your own WEB_PASSWORD (8 characters or more) in src/main.cpp and use the web page.");
}

// Only recordings may be played or deleted, not other files on the card
bool isRecordingName(const String& name) {
  return name.startsWith("/rec_") && name.endsWith(".wav") && name.indexOf('/', 1) < 0;
}

void initI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 1024,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };
  
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_SD
  };
  
  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
}

void writeWAVHeader(File& file, uint32_t sampleRate, uint32_t dataSize) {
  uint32_t byteRate = sampleRate * 2;  // 16-bit mono
  uint16_t blockAlign = 2;
  
  file.write((uint8_t*)"RIFF", 4);
  uint32_t chunkSize = dataSize + 36;
  file.write((uint8_t*)&chunkSize, 4);
  file.write((uint8_t*)"WAVE", 4);
  
  file.write((uint8_t*)"fmt ", 4);
  uint32_t subchunk1Size = 16;
  file.write((uint8_t*)&subchunk1Size, 4);
  uint16_t audioFormat = 1;  // PCM
  file.write((uint8_t*)&audioFormat, 2);
  uint16_t numChannels = 1;  // Mono
  file.write((uint8_t*)&numChannels, 2);
  file.write((uint8_t*)&sampleRate, 4);
  file.write((uint8_t*)&byteRate, 4);
  file.write((uint8_t*)&blockAlign, 2);
  uint16_t bitsPerSample = 16;
  file.write((uint8_t*)&bitsPerSample, 2);
  
  file.write((uint8_t*)"data", 4);
  file.write((uint8_t*)&dataSize, 4);
}

bool recordAudio() {
  // Do not overwrite recordings from before a restart
  String filename;
  do {
    recordingCount++;
    filename = "/rec_" + String(recordingCount) + ".wav";
  } while (SD.exists(filename));
  
  Serial.println("🎙️ Recording to: " + filename);
  
  File file = SD.open(filename, FILE_WRITE);
  if (!file) {
    Serial.println("❌ Failed to create file");
    return false;
  }
  
  writeWAVHeader(file, SAMPLE_RATE, 0);  // Reserves the space, the real size follows at the end
  
  bool ok = true;
  uint32_t totalBytes = 0;
  uint32_t startTime = millis();
  
  while (millis() - startTime < RECORD_TIME * 1000) {
    static int32_t samples[512];
    static int16_t pcm[512];
    size_t bytes_read = 0;
    
    i2s_read(I2S_NUM_0, samples, sizeof(samples), &bytes_read, pdMS_TO_TICKS(1000));
    size_t count = bytes_read / 4;
    if (count == 0) {
      Serial.println("❌ No data from the microphone");
      ok = false;
      break;
    }
    
    // Convert 32-bit to 16-bit
    for (size_t i = 0; i < count; i++) {
      int32_t sample = samples[i] >> 14;  // Scale down
      pcm[i] = constrain(sample, -32768, 32767);
    }
    if (file.write((uint8_t*)pcm, count * 2) != count * 2) {
      Serial.println("❌ SD card write failed, is it full?");
      ok = false;
      break;
    }
    totalBytes += count * 2;
  }
  
  // Write WAV header
  file.seek(0);
  writeWAVHeader(file, SAMPLE_RATE, totalBytes);
  file.close();
  
  Serial.println("🎙️ Recording finished: " + String(totalBytes) + " bytes");
  return ok;
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Voice Recorder</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;text-align:center}
.header{background:linear-gradient(135deg,#ef4444,#f97316);padding:20px;border-radius:15px}
.record-btn{width:150px;height:150px;border-radius:50%;background:#ef4444;color:#fff;border:none;font-size:64px;cursor:pointer;margin:30px}
.record-btn:active{transform:scale(0.95)}
.recording{animation:pulse 1s infinite;background:#10b981}
@keyframes pulse{0%,100%{box-shadow:0 0 0 0 rgba(239,68,68,0.7)}50%{box-shadow:0 0 0 20px rgba(239,68,68,0)}}
.info{background:#1a1a1a;padding:20px;border-radius:10px;margin:20px 0}
audio{width:100%;margin:20px 0}
button{background:#3b82f6;color:#fff;border:none;padding:15px 30px;margin:5px;font-size:16px;border-radius:8px;cursor:pointer}
</style></head><body>
<div class="header"><h1>🎙️ Voice Recorder</h1></div>
<button class="record-btn" id="recBtn" onclick="record()">🎤</button>
<div class="info" id="status">Ready to record (10 seconds)</div>
<div id="player"></div>
<script>
const CHANGE={method:'POST',headers:{'X-Web-UI':'1'}};  // For requests that change something
let recording=false;
function record(){
  if(recording) return;
  recording=true;
  document.getElementById('recBtn').className='record-btn recording';
  document.getElementById('status').textContent='🔴 Recording...';
  fetch('/record',CHANGE).then(r=>{
    if(!r.ok) throw new Error();
    setTimeout(checkStatus,1000);
  }).catch(()=>finished('❌ Could not start the recording'));
}
function checkStatus(){
  fetch('/status').then(r=>r.json()).then(d=>{
    if(d.recording) setTimeout(checkStatus,1000);
    else finished(d.ok?'✅ Recording saved!':'❌ Recording failed, see the serial monitor');
  }).catch(()=>setTimeout(checkStatus,2000));
}
function finished(text){
  recording=false;
  document.getElementById('recBtn').className='record-btn';
  document.getElementById('status').textContent=text;
  loadRecordings();
}
function loadRecordings(){
  fetch('/list').then(r=>r.json()).then(files=>{
    let html='<h3>Recordings:</h3>';
    files.forEach(f=>{
      html+='<div><audio controls><source src="/play?file='+f+'" type="audio/wav"></audio>';
      html+='<button onclick="del(\''+f+'\')">🗑️</button></div>';
    });
    document.getElementById('player').innerHTML=html;
  });
}
function del(file){
  if(confirm('Delete '+file+'?')){
    fetch('/delete?file='+file,CHANGE).then(()=>loadRecordings());
  }
}
loadRecordings();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n🎙️ Voice Recorder\n");
  
  initI2S();
  
  if (!SD.begin(SD_CS)) {
    Serial.println("❌ SD card failed!");
    while (1);
  }
  Serial.println("✅ SD card ready");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  server.addMiddleware(checkLogin);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.on("/record", HTTP_POST, [](AsyncWebServerRequest *r){
    if (recordRequested || isRecording) {
      r->send(409, "text/plain", "Already recording");
      return;
    }
    recordRequested = true;
    r->send(202, "text/plain", "Recording...");
  });
  
  server.on("/status", HTTP_GET, [](AsyncWebServerRequest *r){
    bool busy = recordRequested || isRecording;
    r->send(200, "application/json", String("{\"recording\":") + (busy ? "true" : "false") +
                                     ",\"ok\":" + (lastRecordingOk ? "true" : "false") + "}");
  });
  
  server.on("/list", HTTP_GET, [](AsyncWebServerRequest *r){
    String json = "[";
    File root = SD.open("/");
    File file = root.openNextFile();
    bool first = true;
    while (file) {
      String name = "/" + String(file.name());
      if (isRecordingName(name)) {
        if (!first) json += ",";
        json += "\"" + name + "\"";
        first = false;
      }
      file = root.openNextFile();
    }
    json += "]";
    r->send(200, "application/json", json);
  });
  
  server.on("/play", HTTP_GET, [](AsyncWebServerRequest *r){
    String file = r->hasParam("file") ? r->getParam("file")->value() : String("");
    if (isRecordingName(file) && SD.exists(file)) r->send(SD, file, "audio/wav");
    else r->send(404, "text/plain", "No such recording");
  });
  
  server.on("/delete", HTTP_POST, [](AsyncWebServerRequest *r){
    String file = r->hasParam("file") ? r->getParam("file")->value() : String("");
    if (recordRequested || isRecording) r->send(409, "text/plain", "Recording, try again later");
    else if (isRecordingName(file) && SD.remove(file)) r->send(200, "text/plain", "Deleted");
    else r->send(404, "text/plain", "No such recording");
  });
  
  server.begin();
  Serial.println("📱 Recorder: http://" + WiFi.localIP().toString());
  Serial.println("✅ Ready\n");
}

void loop() {
  if (recordRequested) {
    isRecording = true;
    recordRequested = false;
    lastRecordingOk = recordAudio();
    isRecording = false;
  }
  delay(10);
}

/*
 * INMP441 MEMS MICROPHONE:
 * - I2S digital output
 * - 24-bit data
 * - Low power
 * - Good SNR (61dB)
 * 
 * WIRING:
 * VDD → 3.3V
 * GND → GND
 * WS  → GPIO25 (LRCLK)
 * SD  → GPIO33 (DOUT)
 * SCK → GPIO32 (BCLK)
 * L/R → GND (left channel)
 * 
 * WAV FORMAT:
 * - 16-bit PCM
 * - 16kHz sample rate
 * - Mono
 * - Standard WAV header
 * 
 * SAMPLE RATES:
 * - 8kHz: Phone quality
 * - 16kHz: Voice recognition
 * - 44.1kHz: CD quality
 * - 48kHz: Professional
 * 
 * APPLICATIONS:
 * - Voice memos
 * - Sound monitoring
 * - Baby monitor
 * - Voice recognition
 * - Audio logging
 * - Security
 */
