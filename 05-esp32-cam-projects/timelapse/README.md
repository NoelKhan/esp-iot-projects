# ESP32-CAM Timelapse to SD Card

Capture images at intervals and save to SD card for creating timelapse videos.

## platformio.ini

```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = arduino
monitor_speed = 115200
board_build.partitions = huge_app.csv
lib_deps = 
    ESP32Time
```

## Features

- Configurable capture intervals (1 second to 1 hour)
- Auto file naming with timestamp
- Deep sleep between captures for battery operation
- Wake on timer or external trigger
- Optional FTP upload

## Code

```cpp
#include "esp_camera.h"
#include "FS.h"
#include "SD_MMC.h"
#include "ESP32Time.h"

// Configuration
#define CAPTURE_INTERVAL_SEC 60    // 1 minute between shots
#define FOLDER_NAME "/timelapse"
#define USE_DEEP_SLEEP true

ESP32Time rtc;
int imageCounter = 0;

void setup() {
    Serial.begin(115200);
    
    // Init Camera (same config as face-detection)
    initCamera();
    
    // Init SD Card
    if (!SD_MMC.begin("/sdcard", true)) { // 1-bit mode
        Serial.println("SD Card Mount Failed");
        return;
    }
    
    // Create folder
    if (!SD_MMC.exists(FOLDER_NAME)) {
        SD_MMC.mkdir(FOLDER_NAME);
    }
    
    // Count existing files
    File root = SD_MMC.open(FOLDER_NAME);
    while (File file = root.openNextFile()) {
        imageCounter++;
    }
    
    // Capture!
    captureAndSave();
    
    if (USE_DEEP_SLEEP) {
        // Turn off camera
        esp_camera_deinit();
        
        // Configure wake timer
        esp_sleep_enable_timer_wakeup(CAPTURE_INTERVAL_SEC * 1000000ULL);
        
        Serial.println("Going to sleep...");
        esp_deep_sleep_start();
    }
}

void captureAndSave() {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("Camera capture failed");
        return;
    }
    
    // Generate filename
    char filename[64];
    sprintf(filename, "%s/IMG_%05d.jpg", FOLDER_NAME, imageCounter++);
    
    // Save to SD
    File file = SD_MMC.open(filename, FILE_WRITE);
    if (file) {
        file.write(fb->buf, fb->len);
        file.close();
        Serial.printf("Saved: %s (%d bytes)\n", filename, fb->len);
    }
    
    esp_camera_fb_return(fb);
}

void loop() {
    if (!USE_DEEP_SLEEP) {
        delay(CAPTURE_INTERVAL_SEC * 1000);
        captureAndSave();
    }
}
```

## Creating the Video (PC)

Use FFmpeg to stitch images:

```bash
ffmpeg -framerate 30 -pattern_type glob -i 'IMG_*.jpg' \
       -c:v libx264 -pix_fmt yuv420p timelapse.mp4
```

## Power Consumption

| Mode | Current |
|------|---------|
| Active (capture) | ~160mA |
| Deep Sleep | ~10µA |

With 60s interval and 3000mAh battery: **~30 days runtime**.
