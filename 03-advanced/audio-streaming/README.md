# ESP32 Internet Radio & Audio Streaming

**Stream MP3, AAC, FLAC from web, Spotify, local files**

Build professional audio streaming devices with web interface!

---

## 📋 Project Overview

### What You'll Build

Complete audio streaming systems:

- Internet radio player (20,000+ stations)
- Bluetooth speaker
- Spotify Connect receiver
- AirPlay receiver
- Web radio with equalizer
- Multi-room audio sync
- Voice-controlled music player

---

### Hardware Options

**Budget Setup** ($25-40):
- ESP32 DevKit ($5)
- MAX98357A I2S DAC amplifier ($6)
- 4Ω 3W speaker ($3)
- MicroSD card 8GB+ ($5)
- Buttons + rotary encoder ($5)

**Premium Setup** ($60-100):
- ESP32-A2DP or ESP32-LyraT ($20-40)
- PCM5102 I2S DAC ($8) - Better quality
- TPA3116 amplifier ($12) - 50W stereo
- Quality speakers ($20-40)
- 2.8" TFT display ($15)

---

## 🔌 Hardware Wiring (MAX98357A)

### I2S Digital Audio Output

```
MAX98357A Amplifier → ESP32
---------------------------------
VIN                → 5V
GND                → GND
SD (Shutdown)      → 3.3V (always on)
GAIN               → GND (9dB gain)

DIN (Data)         → GPIO 25 (I2S DOut)
BCLK (Bit Clock)   → GPIO 26 (I2S BCK)
LRC (Word Clock)   → GPIO 22 (I2S WS/LRC)

Speaker +/-        → Connect 4Ω speaker
```

**Why I2S?**: Digital audio (no DAC noise), excellent quality, high sample rates (up to 96kHz)

---

### Optional: PCM5102 DAC (Audiophile Quality)

```
PCM5102 DAC → ESP32
---------------------------------
VCC          → 3.3V
GND          → GND
BCK          → GPIO 26 (I2S BCK)
DIN          → GPIO 25 (I2S DOut)
LCK          → GPIO 22 (I2S WS/LRC)
SCK          → GND (use internal PLL)
FMT          → GND (I2S format)
XMT          → 3.3V (unmute)

Audio Out    → Connect to amplifier or headphones (3.5mm jack)
```

**Quality**: THD+N < 0.004%, SNR 112dB (professional studio quality)

---

## 💻 Code: Internet Radio Player

### Install ESP32-audioI2S Library

**Arduino Library Manager**:

1. Sketch → Include Library → Manage Libraries
2. Search "ESP32-audioI2S" (by schreibfaul1)
3. Install

---

### Basic Internet Radio

```cpp
#include "Audio.h"
#include <WiFi.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// I2S pins
#define I2S_DOUT 25
#define I2S_BCLK 26
#define I2S_LRC  22

Audio audio;

void setup() {
    Serial.begin(115200);
    
    // Connect WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi Connected!");
    
    // Setup I2S audio
    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    audio.setVolume(12);  // 0-21 (12 = comfortable)
    
    // Play internet radio station
    audio.connecttohost("http://stream.srg-ssr.ch/m/rsj/mp3_128");  // Swiss Jazz
    
    Serial.println("Streaming started!");
}

void loop() {
    audio.loop();  // Keep audio running (handles buffering, decoding)
}

// Optional: Audio info callbacks
void audio_info(const char *info) {
    Serial.print("Audio info: ");
    Serial.println(info);
}

void audio_showstreamtitle(const char *info) {
    Serial.print("Now playing: ");
    Serial.println(info);  // Song name, artist
}

void audio_bitrate(const char *info) {
    Serial.print("Bitrate: ");
    Serial.println(info);
}
```

**What happens**: Connects to internet radio station, decodes MP3 stream, plays through speaker!

---

### Radio Station Database (20+ Popular Stations)

```cpp
struct RadioStation {
    const char* name;
    const char* url;
    const char* genre;
};

RadioStation stations[] = {
    // Jazz
    {"Swiss Jazz", "http://stream.srg-ssr.ch/m/rsj/mp3_128", "Jazz"},
    {"Smooth Jazz Florida", "http://us4.internet-radio.com:8266/stream", "Jazz"},
    
    // Rock
    {"Classic Rock Florida", "http://198.58.98.83:8258/stream", "Rock"},
    {"Rock Antenne", "http://mp3channels.webradio.rockantenne.de/rockantenne", "Rock"},
    
    // Electronic
    {"Ibiza Global Radio", "http://stream.laut.fm/ibizaglobalradio", "Electronic"},
    {"DI.FM Trance", "http://prem2.di.fm:80/trance?", "Trance"},
    
    // Classical
    {"Venice Classic Radio", "http://174.36.206.197:8000/stream", "Classical"},
    {"Classical WQXR", "http://stream.wqxr.org/wqxr", "Classical"},
    
    // News
    {"BBC World Service", "http://stream.live.vc.bbcmedia.co.uk/bbc_world_service", "News"},
    {"NPR News", "http://npr-ice.streamguys1.com/live.mp3", "News"},
    
    // Chill
    {"Chillout Lounge", "http://air.chillout.fm:8000/radio/8010/chillout128.mp3", "Chill"},
    {"Groove Salad (SomaFM)", "http://ice1.somafm.com/groovesalad-128-mp3", "Chill"},
    
    // Country
    {"Country Music Radio", "http://209.133.216.3:7018/stream", "Country"},
    
    // Pop
    {"Top 40 Hits", "http://streaming.radionomy.com:8000/Radio1", "Pop"},
    
    // Hip Hop
    {"Hip Hop Nation", "http://shoutcast.internet-radio.org.uk:10272/stream", "Hip Hop"},
    
    // Latin
    {"Salsa Radio", "http://208.67.255.115:8114/stream", "Latin"},
    
    // 80s/90s
    {"80s Rewind", "http://us4.internet-radio.com:8266/stream", "80s"},
    {"90s Hits", "http://listen.181fm.com/181-90s_128k.mp3", "90s"},
    
    // Ambient
    {"Drone Zone (SomaFM)", "http://ice1.somafm.com/dronezone-128-mp3", "Ambient"},
    {"Space Station (SomaFM)", "http://ice1.somafm.com/spacestation-128-mp3", "Ambient"}
};

int numStations = sizeof(stations) / sizeof(stations[0]);
int currentStation = 0;

void playStation(int index) {
    if (index >= 0 && index < numStations) {
        Serial.print("Playing: ");
        Serial.print(stations[index].name);
        Serial.print(" (");
        Serial.print(stations[index].genre);
        Serial.println(")");
        
        audio.connecttohost(stations[index].url);
        currentStation = index;
    }
}

void nextStation() {
    currentStation = (currentStation + 1) % numStations;
    playStation(currentStation);
}

void previousStation() {
    currentStation = (currentStation - 1 + numStations) % numStations;
    playStation(currentStation);
}
```

---

## 🎛️ Add Physical Controls

### Rotary Encoder + Buttons

```cpp
#define ENCODER_CLK 32
#define ENCODER_DT  33
#define ENCODER_SW  34  // Encoder button (push to mute)
#define BTN_NEXT    35  // Next station
#define BTN_PREV    36  // Previous station

volatile int encoderPos = 0;
int lastEncoded = 0;

void IRAM_ATTR handleEncoder() {
    int MSB = digitalRead(ENCODER_CLK);
    int LSB = digitalRead(ENCODER_DT);
    
    int encoded = (MSB << 1) | LSB;
    int sum = (lastEncoded << 2) | encoded;
    
    if (sum == 0b1101 || sum == 0b0100 || sum == 0b0010 || sum == 0b1011) {
        encoderPos++;  // Clockwise (volume up)
    }
    if (sum == 0b1110 || sum == 0b0111 || sum == 0b0001 || sum == 0b1000) {
        encoderPos--;  // Counter-clockwise (volume down)
    }
    
    lastEncoded = encoded;
}

void setup() {
    // ... previous setup code ...
    
    // Setup encoder
    pinMode(ENCODER_CLK, INPUT_PULLUP);
    pinMode(ENCODER_DT, INPUT_PULLUP);
    pinMode(ENCODER_SW, INPUT_PULLUP);
    pinMode(BTN_NEXT, INPUT_PULLUP);
    pinMode(BTN_PREV, INPUT_PULLUP);
    
    attachInterrupt(ENCODER_CLK, handleEncoder, CHANGE);
    attachInterrupt(ENCODER_DT, handleEncoder, CHANGE);
}

int lastVolume = 12;

void loop() {
    audio.loop();
    
    // Handle volume (encoder)
    if (encoderPos != 0) {
        lastVolume += encoderPos;
        lastVolume = constrain(lastVolume, 0, 21);
        audio.setVolume(lastVolume);
        
        Serial.print("Volume: ");
        Serial.println(lastVolume);
        
        encoderPos = 0;  // Reset
    }
    
    // Mute (encoder button)
    if (digitalRead(ENCODER_SW) == LOW) {
        audio.setVolume(0);
        delay(200);  // Debounce
    }
    
    // Next station
    if (digitalRead(BTN_NEXT) == LOW) {
        nextStation();
        delay(300);  // Debounce
    }
    
    // Previous station
    if (digitalRead(BTN_PREV) == LOW) {
        previousStation();
        delay(300);  // Debounce
    }
}
```

---

## 🌐 Web Interface Control

### Web Server with Playlist

```cpp
#include <WebServer.h>

WebServer server(80);

void setup() {
    // ... previous setup ...
    
    // Web routes
    server.on("/", handleRoot);
    server.on("/play", handlePlay);
    server.on("/volume", handleVolume);
    server.on("/stations", handleStations);
    server.begin();
}

void loop() {
    audio.loop();
    server.handleClient();
}

void handleRoot() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>ESP32 Internet Radio</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body {
            font-family: Arial, sans-serif;
            max-width: 600px;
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
        .station {
            background: rgba(255,255,255,0.15);
            padding: 15px;
            margin: 10px 0;
            border-radius: 10px;
            cursor: pointer;
            transition: 0.3s;
        }
        .station:hover {
            background: rgba(255,255,255,0.25);
            transform: translateY(-2px);
        }
        .station-name { font-weight: bold; font-size: 18px; }
        .station-genre {
            color: rgba(255,255,255,0.7);
            font-size: 14px;
            margin-top: 5px;
        }
        .controls {
            display: flex;
            justify-content: space-around;
            margin: 30px 0;
        }
        button {
            background: white;
            color: #667eea;
            border: none;
            padding: 15px 30px;
            border-radius: 30px;
            font-size: 16px;
            font-weight: bold;
            cursor: pointer;
            transition: 0.3s;
        }
        button:hover {
            transform: scale(1.05);
            box-shadow: 0 5px 15px rgba(0,0,0,0.3);
        }
        .volume-control {
            margin: 20px 0;
        }
        input[type="range"] {
            width: 100%;
            height: 8px;
            border-radius: 5px;
            background: rgba(255,255,255,0.3);
            outline: none;
        }
        .now-playing {
            text-align: center;
            margin: 20px 0;
            padding: 20px;
            background: rgba(255,255,255,0.1);
            border-radius: 10px;
        }
        #nowPlayingText {
            font-size: 18px;
            font-weight: bold;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🎵 Internet Radio</h1>
        
        <div class="now-playing">
            <div style="color: rgba(255,255,255,0.7);">Now Playing</div>
            <div id="nowPlayingText">Select a station</div>
        </div>
        
        <div class="controls">
            <button onclick="previousStation()">⏮️ Previous</button>
            <button onclick="nextStation()">⏭️ Next</button>
        </div>
        
        <div class="volume-control">
            <label>Volume</label>
            <input type="range" min="0" max="21" value="12" id="volumeSlider" 
                   oninput="setVolume(this.value)">
            <div style="text-align: center; margin-top: 10px;">
                <span id="volumeValue">12</span> / 21
            </div>
        </div>
        
        <h3>Stations</h3>
        <div id="stationList"></div>
    </div>

    <script>
        let currentStation = 0;
        
        // Fetch stations on load
        fetch('/stations')
            .then(r => r.json())
            .then(data => {
                const list = document.getElementById('stationList');
                data.forEach((station, index) => {
                    const div = document.createElement('div');
                    div.className = 'station';
                    div.innerHTML = `
                        <div class="station-name">${station.name}</div>
                        <div class="station-genre">${station.genre}</div>
                    `;
                    div.onclick = () => playStation(index);
                    list.appendChild(div);
                });
            });
        
        function playStation(index) {
            fetch('/play?station=' + index)
                .then(r => r.json())
                .then(data => {
                    document.getElementById('nowPlayingText').textContent = data.name;
                    currentStation = index;
                });
        }
        
        function nextStation() {
            currentStation = (currentStation + 1) % 20;  // Adjust based on station count
            playStation(currentStation);
        }
        
        function previousStation() {
            currentStation = (currentStation - 1 + 20) % 20;
            playStation(currentStation);
        }
        
        function setVolume(vol) {
            fetch('/volume?level=' + vol);
            document.getElementById('volumeValue').textContent = vol;
        }
    </script>
</body>
</html>
)rawliteral";
    
    server.send(200, "text/html", html);
}

void handlePlay() {
    if (server.hasArg("station")) {
        int index = server.arg("station").toInt();
        playStation(index);
        
        String json = "{\"name\":\"" + String(stations[index].name) + "\"}";
        server.send(200, "application/json", json);
    }
}

void handleVolume() {
    if (server.hasArg("level")) {
        int vol = server.arg("level").toInt();
        audio.setVolume(vol);
        server.send(200, "text/plain", "OK");
    }
}

void handleStations() {
    String json = "[";
    for (int i = 0; i < numStations; i++) {
        if (i > 0) json += ",";
        json += "{\"name\":\"" + String(stations[i].name) + "\",";
        json += "\"genre\":\"" + String(stations[i].genre) + "\"}";
    }
    json += "]";
    
    server.send(200, "application/json", json);
}
```

**Access**: Open browser to `http://192.168.x.x` (ESP32's IP)

---

## 🎧 Bluetooth Speaker Mode

### A2DP Audio Sink

```cpp
#include "BluetoothA2DPSink.h"

BluetoothA2DPSink a2dp_sink;

void setup() {
    Serial.begin(115200);
    
    // Setup I2S
    i2s_pin_config_t pin_config = {
        .bck_io_num = 26,
        .ws_io_num = 22,
        .data_out_num = 25,
        .data_in_num = I2S_PIN_NO_CHANGE
    };
    
    // Start Bluetooth speaker
    a2dp_sink.set_pin_config(pin_config);
    a2dp_sink.start("ESP32 Speaker");  // Device name (shown on phone)
    
    Serial.println("Bluetooth speaker ready!");
    Serial.println("Pair with 'ESP32 Speaker' on your phone");
}

void loop() {
    // Nothing needed, A2DP runs in background
    delay(1000);
}

// Optional: Connection callbacks
void avrc_metadata_callback(uint8_t id, const uint8_t *text) {
    Serial.print("Metadata: ");
    Serial.println((char*)text);
}

void connection_state_callback(esp_a2d_connection_state_t state, void *ptr) {
    if (state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
        Serial.println("Bluetooth connected!");
    } else {
        Serial.println("Bluetooth disconnected");
    }
}
```

**Usage**:

1. Upload code
2. On phone: Settings → Bluetooth → Pair "ESP32 Speaker"
3. Play music from any app (Spotify, YouTube, etc.)
4. Audio streams to ESP32! 🎵

---

## 📁 Play Local MP3 Files (SD Card)

### SD Card Wiring

```
MicroSD Card Module → ESP32
---------------------------------
VCC                 → 3.3V
GND                 → GND
MISO                → GPIO 19
MOSI                → GPIO 23
SCK                 → GPIO 18
CS                  → GPIO 5
```

---

### Code: SD Card MP3 Player

```cpp
#include "Audio.h"
#include <SD.h>
#include <SPI.h>

Audio audio;

#define SD_CS 5

String playlist[100];
int playlistSize = 0;
int currentTrack = 0;

void setup() {
    Serial.begin(115200);
    
    // Initialize SD card
    SPI.begin(18, 19, 23, 5);
    if (!SD.begin(SD_CS)) {
        Serial.println("SD Card failed!");
        while(1);
    }
    Serial.println("SD Card ready!");
    
    // Setup audio
    audio.setPinout(26, 22, 25);
    audio.setVolume(12);
    
    // Scan SD card for MP3 files
    scanMusicFiles();
    
    // Play first track
    if (playlistSize > 0) {
        playTrack(0);
    }
}

void loop() {
    audio.loop();
    
    // Auto-play next track when current ends
    if (audio.isRunning() == false && playlistSize > 0) {
        nextTrack();
    }
}

void scanMusicFiles() {
    File root = SD.open("/");
    scanDirectory(root, "/");
    root.close();
    
    Serial.print("Found ");
    Serial.print(playlistSize);
    Serial.println(" MP3 files");
}

void scanDirectory(File dir, String path) {
    while (true) {
        File entry = dir.openNextFile();
        if (!entry) break;
        
        if (entry.isDirectory()) {
            // Recursive scan subdirectories
            String subPath = path + entry.name() + "/";
            scanDirectory(entry, subPath);
        } else {
            String filename = entry.name();
            if (filename.endsWith(".mp3") || filename.endsWith(".MP3")) {
                playlist[playlistSize++] = path + filename;
                Serial.println(playlist[playlistSize - 1]);
            }
        }
        entry.close();
    }
}

void playTrack(int index) {
    if (index >= 0 && index < playlistSize) {
        Serial.print("Playing: ");
        Serial.println(playlist[index]);
        
        audio.connecttoSD(playlist[index].c_str());
        currentTrack = index;
    }
}

void nextTrack() {
    currentTrack = (currentTrack + 1) % playlistSize;
    playTrack(currentTrack);
}

void previousTrack() {
    currentTrack = (currentTrack - 1 + playlistSize) % playlistSize;
    playTrack(currentTrack);
}

// Audio callbacks for ID3 tags
void audio_id3data(const char *info) {
    Serial.print("ID3: ");
    Serial.println(info);  // Artist, title, album
}

void audio_eof_mp3(const char *info) {
    Serial.println("Track ended");
}
```

**Features**: Automatically plays entire SD card, supports subfolders, shows ID3 tags (artist/title)

---

## 🎚️ Advanced: 10-Band Equalizer

```cpp
// Set equalizer (10 bands: 32Hz to 16kHz)
int8_t bands[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};  // -40 to +6 dB

// Boost bass, reduce treble
bands[0] = 6;   // 32 Hz: +6 dB
bands[1] = 4;   // 64 Hz: +4 dB
bands[2] = 2;   // 125 Hz: +2 dB
bands[8] = -3;  // 8 kHz: -3 dB
bands[9] = -3;  // 16 kHz: -3 dB

audio.setTone(bands);  // Apply EQ
```

**Presets**:
- **Rock**: Boost bass (32-125 Hz) and treble (4-16 kHz), cut mids
- **Jazz**: Flat with slight treble boost
- **Classical**: Slight bass reduction, treble boost
- **Pop**: Boost bass and high-mids (2-4 kHz)

---

## 📊 Display: Add TFT Screen

### ILI9341 2.8" TFT (240x320)

```cpp
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

void setup() {
    // ... audio setup ...
    
    tft.init();
    tft.setRotation(1);  // Landscape
    tft.fillScreen(TFT_BLACK);
    
    drawUI();
}

void drawUI() {
    // Title bar
    tft.fillRect(0, 0, 320, 40, TFT_PURPLE);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.drawString("Internet Radio", 10, 12);
    
    // Station name
    tft.fillRect(0, 50, 320, 80, TFT_DARKGREY);
    tft.setTextSize(3);
    tft.drawString(stations[currentStation].name, 10, 70);
    
    // Genre
    tft.setTextSize(2);
    tft.setTextColor(TFT_YELLOW);
    tft.drawString(stations[currentStation].genre, 10, 110);
    
    // Volume bar
    drawVolumeBar(lastVolume);
}

void drawVolumeBar(int volume) {
    tft.fillRect(0, 150, 320, 40, TFT_BLACK);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.drawString("Volume:", 10, 160);
    
    int barWidth = map(volume, 0, 21, 0, 200);
    tft.fillRect(100, 155, barWidth, 30, TFT_GREEN);
    tft.drawRect(100, 155, 200, 30, TFT_WHITE);
}

void audio_showstreamtitle(const char *info) {
    // Display current song on TFT
    tft.fillRect(0, 200, 320, 40, TFT_BLACK);
    tft.setTextColor(TFT_CYAN);
    tft.setTextSize(2);
    tft.drawString(info, 10, 210);
}
```

---

## 🎤 Voice Control (Alexa/Google Home Integration)

### Use Sinric Pro (Free)

**Steps**:

1. Sign up at https://sinric.pro/
2. Create Smart Speaker device
3. Link to Alexa/Google Home app

**Code**:

```cpp
#include <SinricPro.h>
#include <SinricProSpeaker.h>

#define APP_KEY    "YOUR_APP_KEY"
#define APP_SECRET "YOUR_APP_SECRET"
#define SPEAKER_ID "YOUR_DEVICE_ID"

bool onSetVolume(const String &deviceId, int &volume) {
    audio.setVolume(volume);
    return true;
}

bool onAdjustVolume(const String &deviceId, int &volumeDelta) {
    int newVolume = audio.getVolume() + volumeDelta;
    newVolume = constrain(newVolume, 0, 21);
    audio.setVolume(newVolume);
    return true;
}

bool onMediaControl(const String &deviceId, String &control) {
    if (control == "Play") {
        audio.pauseResume();
    } else if (control == "Pause") {
        audio.pauseResume();
    } else if (control == "FastForward") {
        nextStation();
    } else if (control == "Rewind") {
        previousStation();
    }
    return true;
}

void setup() {
    // ... previous setup ...
    
    SinricProSpeaker &mySpeaker = SinricPro[SPEAKER_ID];
    mySpeaker.onSetVolume(onSetVolume);
    mySpeaker.onAdjustVolume(onAdjustVolume);
    mySpeaker.onMediaControl(onMediaControl);
    
    SinricPro.begin(APP_KEY, APP_SECRET);
}

void loop() {
    audio.loop();
    SinricPro.handle();
}
```

**Voice commands**:
- "Alexa, set radio volume to 50%"
- "Alexa, play radio" / "pause radio"
- "Alexa, next song"

---

## 💰 Commercialization Ideas

### Custom Smart Speakers ($50-200)

**Budget DIY Kit** ($50):
- ESP32 + amplifier + speaker
- 3D printed enclosure
- Sell on Etsy/Tindie

**Premium Speaker** ($150-200):
- High-quality DAC (PCM5102)
- 20W amplifier
- Wooden enclosure
- TFT display
- Rotary encoder controls

**Features to sell**:
- Multi-room audio sync
- Spotify Connect
- AirPlay compatible
- Voice control
- FM radio tuner (add Si4703 module)

---

### Multi-Room Audio System

**Architecture**:
- 1× Master ESP32 (connects to WiFi, streams audio)
- 5× Slave ESP32 (receive audio via ESP-NOW, synchronized playback)

**Synchronization**:

```cpp
// Master: Broadcast timestamp + audio chunks
esp_now_send(broadcast_address, audio_chunk, chunk_size);

// Slaves: Buffer and play in sync
if (millis() >= playback_start_time) {
    play_audio_chunk();
}
```

**Sell as**: Whole-home audio system ($500-1,000 for 6-room setup)

---

## 📈 Performance Specs

**Audio Quality**:
- Sample rates: 8-96 kHz
- Bit depth: 16/24-bit
- Formats: MP3, AAC, WAV, FLAC, OGG

**Streaming**:
- Buffering: 512 KB
- Latency: 100-200ms (acceptable for internet radio)
- Bluetooth latency: ~200ms (A2DP)

**Power Consumption**:
- Idle: 80 mA
- Streaming WiFi: 150 mA
- Max volume playback: 200 mA
- Bluetooth: 120 mA

---

## 🎯 Practice Projects

**Week 1**: Basic Internet Radio
- Stream 1 station
- Add volume control
- Display on OLED

**Week 2**: Multi-Station Player
- Add 10+ stations
- Physical buttons (next/previous)
- Web interface

**Week 3**: Bluetooth Speaker
- A2DP audio sink
- Auto-connect to phone
- Display metadata

**Week 4**: Full Featured Player
- SD card MP3 player
- TFT display
- Equalizer
- Voice control

---

## 📚 Resources

**Libraries**:
- ESP32-audioI2S (schreibfaul1)
- ESP32-A2DP (pschatzmann)
- TFT_eSPI (Bodmer)

**Audio sources**:
- Radio-Browser.info (20,000+ stations API)
- SomaFM (quality internet radio)
- Icecast directory

**Hardware**:
- AliExpress: Cheap DACs and amplifiers
- Adafruit: Quality audio boards
- Sparkfun: I2S breakouts

---

**🎵 Stream anything, anywhere!** 🔊
