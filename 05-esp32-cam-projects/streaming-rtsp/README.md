# ESP32-CAM RTSP Streaming Server

Stream video via RTSP protocol for viewing in VLC, OBS, or NVR systems.

## platformio.ini

```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = arduino
monitor_speed = 115200
board_build.partitions = huge_app.csv
lib_deps = 
    https://github.com/geeksville/Micro-RTSP.git
```

## Features

- RTSP server on port 554
- Compatible with VLC, OBS, Blue Iris, and most NVR software
- Low latency streaming (~200ms)
- Multiple client support

## Code

```cpp
#include <WiFi.h>
#include "esp_camera.h"
#include "OV2640.h"
#include "OV2640Streamer.h"
#include "CRtspSession.h"

const char* ssid = "YOUR_WIFI";
const char* password = "YOUR_PASS";

OV2640 cam;
WiFiServer rtspServer(554);

void setup() {
    Serial.begin(115200);
    
    // Camera init
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = 5;
    config.pin_d1 = 18;
    config.pin_d2 = 19;
    config.pin_d3 = 21;
    config.pin_d4 = 36;
    config.pin_d5 = 39;
    config.pin_d6 = 34;
    config.pin_d7 = 35;
    config.pin_xclk = 0;
    config.pin_pclk = 22;
    config.pin_vsync = 25;
    config.pin_href = 23;
    config.pin_sscb_sda = 26;
    config.pin_sscb_scl = 27;
    config.pin_pwdn = 32;
    config.pin_reset = -1;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 12;
    config.fb_count = 2;
    
    cam.init(config);
    
    // WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    
    Serial.println("");
    Serial.print("RTSP URL: rtsp://");
    Serial.print(WiFi.localIP());
    Serial.println(":554/mjpeg/1");
    
    rtspServer.begin();
}

void loop() {
    // Accept new RTSP clients
    WiFiClient client = rtspServer.accept();
    if (client) {
        Serial.println("New RTSP client connected");
        
        OV2640Streamer* streamer = new OV2640Streamer(client, cam);
        CRtspSession* session = new CRtspSession(client, streamer);
        
        while (session->handleRequests(0)) {
            session->broadcastCurrentFrame(1000);
        }
        
        delete session;
        delete streamer;
    }
}
```

## Viewing the Stream

### VLC

1. Media → Open Network Stream
2. Enter: `rtsp://192.168.1.100:554/mjpeg/1`

### OBS Studio

1. Add Source → Media Source
2. Uncheck "Local File"
3. Enter RTSP URL

### Home Assistant

```yaml
camera:
  - platform: generic
    stream_source: rtsp://192.168.1.100:554/mjpeg/1
    name: ESP32 Camera
```
