# ESP32-CAM Web Server with Face Detection

> **Not working firmware.** `fd_forward.h` and the rest of ESP-WHO's old face API were removed after Arduino core 1.x. It needs a rewrite for ESP-DL.

Complete project for streaming video with real-time face detection.

## platformio.ini

```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = arduino
monitor_speed = 115200
board_build.partitions = huge_app.csv
```

## Features

- MJPEG streaming at up to 12 FPS
- Built-in face detection (MTMNN)
- Pan/Tilt servo control via web UI
- Photo capture to SD card
- Flash LED control

## Wiring

| ESP32-CAM | Component           |
| --------- | ------------------- |
| GPIO 14   | Pan Servo           |
| GPIO 15   | Tilt Servo          |
| GPIO 4    | Flash LED (onboard) |

## Code Highlights

### Camera Initialization

```cpp
#include "esp_camera.h"

// AI Thinker ESP32-CAM pinout
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

camera_config_t config;
config.ledc_channel = LEDC_CHANNEL_0;
config.ledc_timer = LEDC_TIMER_0;
config.pin_d0 = Y2_GPIO_NUM;
// ... (all pins)
config.xclk_freq_hz = 20000000;
config.pixel_format = PIXFORMAT_JPEG;
config.frame_size = FRAMESIZE_VGA;
config.jpeg_quality = 12;
config.fb_count = 2;

esp_err_t err = esp_camera_init(&config);
```

### Face Detection Handler

```cpp
#include "fb_gfx.h"
#include "fd_forward.h"

static mtmn_config_t mtmn_config = {0};

void init_face_detection() {
    mtmn_config.type = FAST;
    mtmn_config.min_face = 80;
    mtmn_config.pyramid = 0.707;
    mtmn_config.pyramid_times = 4;
    mtmn_config.p_threshold.score = 0.6;
    mtmn_config.p_threshold.nms = 0.7;
    mtmn_config.r_threshold.score = 0.7;
    mtmn_config.r_threshold.nms = 0.7;
    mtmn_config.o_threshold.score = 0.7;
    mtmn_config.o_threshold.nms = 0.7;
}

box_array_t* detect_faces(camera_fb_t *fb) {
    dl_matrix3du_t *image_matrix = dl_matrix3du_alloc(1, fb->width, fb->height, 3);
    fmt2rgb888(fb->buf, fb->len, fb->format, image_matrix->item);

    box_array_t *boxes = face_detect(image_matrix, &mtmn_config);
    dl_matrix3du_free(image_matrix);
    return boxes;
}
```

## Web Interface

The built-in web server provides:

- `/` - Main streaming page
- `/capture` - Single JPEG snapshot
- `/stream` - MJPEG stream endpoint
- `/control?var=framesize&val=8` - Settings API
