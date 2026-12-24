/**
 * ESP32-CAM Streaming Server
 * Live video stream. No login: anyone on the network can watch
 * Web interface with snapshot capture
 * 
 * IMPORTANT: Use ESP32-CAM board (AI Thinker)
 */

#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Camera Pin Configuration (AI Thinker ESP32-CAM)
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

// Flash LED
#define FLASH_LED_PIN 4

// ============ GLOBALS ============
httpd_handle_t stream_httpd = NULL;
httpd_handle_t camera_httpd = NULL;

// ============ STREAM HANDLER ============
#define PART_BOUNDARY "123456789000000000000987654321"

static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  size_t _jpg_buf_len = 0;
  uint8_t *_jpg_buf = NULL;
  char part_buf[64];

  res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  if (res != ESP_OK) {
    return res;
  }

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      res = ESP_FAIL;
    } else {
      if (fb->format != PIXFORMAT_JPEG) {
        bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
        esp_camera_fb_return(fb);
        fb = NULL;
        if (!jpeg_converted) {
          Serial.println("JPEG compression failed");
          res = ESP_FAIL;
        }
      } else {
        _jpg_buf_len = fb->len;
        _jpg_buf = fb->buf;
      }
    }

    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
    }
    if (res == ESP_OK) {
      size_t hlen = snprintf(part_buf, 64, _STREAM_PART, _jpg_buf_len);
      res = httpd_resp_send_chunk(req, part_buf, hlen);
    }
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
    }

    if (fb) {
      esp_camera_fb_return(fb);
      fb = NULL;
      _jpg_buf = NULL;
    } else if (_jpg_buf) {
      free(_jpg_buf);
      _jpg_buf = NULL;
    }

    if (res != ESP_OK) {
      break;
    }
  }

  return res;
}

// ============ SNAPSHOT HANDLER ============
esp_err_t capture_handler(httpd_req_t *req) {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    httpd_resp_send_500(req);
    return ESP_FAIL;
  }

  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");
  httpd_resp_send(req, (const char *)fb->buf, fb->len);
  
  esp_camera_fb_return(fb);
  return ESP_OK;
}

// ============ FLASH CONTROL ============
esp_err_t flash_handler(httpd_req_t *req) {
  char content[10];
  int ret = httpd_req_recv(req, content, sizeof(content) - 1);
  if (ret <= 0) {
    httpd_resp_send_500(req);
    return ESP_FAIL;
  }
  content[ret] = '\0';
  
  int state = atoi(content);
  digitalWrite(FLASH_LED_PIN, state);
  
  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

// ============ WEB PAGE ============
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32-CAM</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: system-ui; background: #1a1a2e; color: #eee; }
    h1 { text-align: center; padding: 15px; background: #16213e; }
    .container { max-width: 800px; margin: 0 auto; padding: 15px; }
    .stream-container { position: relative; width: 100%; background: #000; border-radius: 10px; overflow: hidden; }
    #stream { width: 100%; display: block; }
    .controls { display: flex; gap: 10px; margin-top: 15px; flex-wrap: wrap; justify-content: center; }
    button { padding: 12px 25px; font-size: 16px; border: none; border-radius: 5px; cursor: pointer; transition: 0.3s; }
    .btn-primary { background: #00d9ff; color: #000; }
    .btn-secondary { background: #333; color: #fff; }
    .btn-danger { background: #ff4444; color: #fff; }
    button:hover { opacity: 0.8; transform: scale(1.05); }
    .settings { margin-top: 20px; background: #16213e; padding: 15px; border-radius: 10px; }
    .setting { display: flex; justify-content: space-between; align-items: center; margin: 10px 0; }
    select { padding: 8px; border-radius: 5px; background: #333; color: #fff; border: none; }
    .status { text-align: center; padding: 10px; margin-top: 10px; border-radius: 5px; }
    .status.online { background: #00ff8833; color: #00ff88; }
  </style>
</head>
<body>
  <h1>📹 ESP32-CAM</h1>
  <div class="container">
    <div class="stream-container">
      <img id="stream" src="" alt="Stream">
    </div>
    
    <div class="controls">
      <button class="btn-primary" onclick="startStream()">▶️ Start</button>
      <button class="btn-secondary" onclick="stopStream()">⏸️ Stop</button>
      <button class="btn-primary" onclick="capture()">📸 Snapshot</button>
      <button class="btn-danger" id="flashBtn" onclick="toggleFlash()">💡 Flash OFF</button>
    </div>
    
    <div class="settings">
      <h3>⚙️ Settings</h3>
      <div class="setting">
        <label>Resolution:</label>
        <select id="resolution" onchange="setResolution(this.value)">
          <option value="13">UXGA (1600x1200)</option>
          <option value="12">SXGA (1280x1024)</option>
          <option value="11">HD (1280x720)</option>
          <option value="10" selected>XGA (1024x768)</option>
          <option value="9">SVGA (800x600)</option>
          <option value="8">VGA (640x480)</option>
          <option value="5">CIF (400x296)</option>
          <option value="4">QVGA (320x240)</option>
        </select>
      </div>
      <div class="setting">
        <label>Quality:</label>
        <select id="quality" onchange="setQuality(this.value)">
          <option value="10">High</option>
          <option value="15" selected>Medium</option>
          <option value="25">Low</option>
        </select>
      </div>
    </div>
    
    <div class="status online">🟢 Camera Online</div>
  </div>
  
  <script>
    var flashState = false;
    var streamImg = document.getElementById('stream');
    
    function startStream() {
      streamImg.src = 'http://' + location.hostname + ':81/stream?' + Date.now();
    }
    
    function stopStream() {
      streamImg.src = '';
    }
    
    function capture() {
      window.open('/capture', '_blank');
    }
    
    function toggleFlash() {
      flashState = !flashState;
      fetch('/flash', {
        method: 'POST',
        body: flashState ? '1' : '0'
      });
      document.getElementById('flashBtn').textContent = flashState ? '💡 Flash ON' : '💡 Flash OFF';
    }
    
    function setResolution(val) {
      fetch('/control?var=framesize&val=' + val);
    }
    
    function setQuality(val) {
      fetch('/control?var=quality&val=' + val);
    }
    
    // Auto-start stream
    startStream();
  </script>
</body>
</html>
)rawliteral";

esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, index_html, strlen(index_html));
}

// ============ CAMERA CONTROL ============
esp_err_t cmd_handler(httpd_req_t *req) {
  char *buf;
  size_t buf_len;
  char variable[32] = {0,};
  char value[32] = {0,};

  buf_len = httpd_req_get_url_query_len(req) + 1;
  if (buf_len > 1) {
    buf = (char *)malloc(buf_len);
    if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK) {
      httpd_query_key_value(buf, "var", variable, sizeof(variable));
      httpd_query_key_value(buf, "val", value, sizeof(value));
    }
    free(buf);
  }

  int val = atoi(value);
  sensor_t *s = esp_camera_sensor_get();

  if (!strcmp(variable, "framesize")) {
    s->set_framesize(s, (framesize_t)val);
  } else if (!strcmp(variable, "quality")) {
    s->set_quality(s, val);
  } else if (!strcmp(variable, "brightness")) {
    s->set_brightness(s, val);
  } else if (!strcmp(variable, "contrast")) {
    s->set_contrast(s, val);
  }

  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

// ============ START SERVERS ============
void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;

  httpd_uri_t index_uri = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = index_handler,
    .user_ctx  = NULL
  };

  httpd_uri_t capture_uri = {
    .uri       = "/capture",
    .method    = HTTP_GET,
    .handler   = capture_handler,
    .user_ctx  = NULL
  };

  httpd_uri_t control_uri = {
    .uri       = "/control",
    .method    = HTTP_GET,
    .handler   = cmd_handler,
    .user_ctx  = NULL
  };

  httpd_uri_t flash_uri = {
    .uri       = "/flash",
    .method    = HTTP_POST,
    .handler   = flash_handler,
    .user_ctx  = NULL
  };

  if (httpd_start(&camera_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(camera_httpd, &index_uri);
    httpd_register_uri_handler(camera_httpd, &capture_uri);
    httpd_register_uri_handler(camera_httpd, &control_uri);
    httpd_register_uri_handler(camera_httpd, &flash_uri);
  }

  config.server_port = 81;
  config.ctrl_port = 32769;

  httpd_uri_t stream_uri = {
    .uri       = "/stream",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };

  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📹 ESP32-CAM Streaming Server");
  Serial.println("=============================\n");
  
  // Initialize Flash LED
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);
  
  // Camera configuration
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  // Frame size based on PSRAM
  if (psramFound()) {
    config.frame_size = FRAMESIZE_XGA;
    config.jpeg_quality = 12;
    config.fb_count = 2;
    Serial.println("✅ PSRAM found");
  } else {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
    Serial.println("⚠️ No PSRAM");
  }
  
  // Initialize camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed: 0x%x\n", err);
    return;
  }
  Serial.println("✅ Camera initialized");
  
  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected!");
  
  // Start server
  startCameraServer();
  
  Serial.println("\n📱 Camera Ready!");
  Serial.print("   Web Interface: http://");
  Serial.println(WiFi.localIP());
  Serial.print("   Stream URL:    http://");
  Serial.print(WiFi.localIP());
  Serial.println(":81/stream");
}

void loop() {
  delay(10000);
}
