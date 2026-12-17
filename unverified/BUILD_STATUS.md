# Unverified projects

These did not compile for their default environment with the toolchain in the main README
(PlatformIO, `espressif32@^6.10.0`). They are not built by CI and are not claimed to work.
The first error is from the compile log.

| Project | Env | Result | First error |
| --- | --- | --- | --- |
| [02-intermediate/dc-motor](02-intermediate/dc-motor/) | `esp32` | **fail** | src/main.cpp:88:3: error: 'applyMotorSpeed' was not declared in this scope |
| [02-intermediate/email-alerts](02-intermediate/email-alerts/) | `esp32` | **fail** | src/main.cpp:50:24: error: 'esp_mail_secure_mode_ssl' was not declared in this scope |
| [02-intermediate/mp3-player](02-intermediate/mp3-player/) | `esp32` | **fail** | src/main.cpp:101:6: error: ambiguating new declaration of 'void pause()' |
| [02-intermediate/smoke-detector](02-intermediate/smoke-detector/) | `esp32` | **fail** | src/main.cpp:139:9: error: 'publishMQTT' was not declared in this scope |
| [02-intermediate/telegram-bot](02-intermediate/telegram-bot/) | `esp32` | **fail** | src/main.cpp:195:29: error: conversion from 'bool' to non-scalar type 'String' requested |
| [02-intermediate/touch-sensor](02-intermediate/touch-sensor/) | `esp32` | **fail** | src/main.cpp:90:11: error: 'onTouchPress' was not declared in this scope |
| [02-intermediate/water-level](02-intermediate/water-level/) | `esp32` | **fail** | src/main.cpp:169:7: error: 'setPump' was not declared in this scope |
| [03-advanced/audio-streaming](03-advanced/audio-streaming/) | `esp32` | **fail** | UnknownPackageError: Could not find the package with 'schreibfaul1/ESP32-audioI2S @ ^3.0.6' requirements |
| [03-advanced/ble-server](03-advanced/ble-server/) | `esp32` | **fail** | src/main.cpp:45:45: error: conversion from 'std::__cxx11::string' {aka 'std::__cxx11::basic_string<char>'} to non-scalar type 'String' requested |
| [03-advanced/esp-now-mesh](03-advanced/esp-now-mesh/) | `esp32` | **fail** | src/main.cpp:42:27: error: 'esp_now_recv_info' does not name a type; did you mean 'esp_now_peer_info'? |
| [03-advanced/fft-audio-analyzer](03-advanced/fft-audio-analyzer/) | `esp32` | **fail** | src/main.cpp:11:10: fatal error: Adafruit_SSD1306.h: No such file or directory |
| [03-advanced/gps-tracker](03-advanced/gps-tracker/) | `esp32` | **fail** | src/main.cpp:105:9: error: 'logPosition' was not declared in this scope |
| [03-advanced/led-matrix](03-advanced/led-matrix/) | `esp32` | **fail** | src/main.cpp:67:11: error: 'class MD_Parola' has no member named 'displayBitmap'; did you mean 'displayAnimate'? |
| [03-advanced/lvgl-gui](03-advanced/lvgl-gui/) | `esp32` | **fail** | src/main.cpp:8:10: fatal error: lvgl.h: No such file or directory |
| [03-advanced/matter-device](03-advanced/matter-device/) | `esp32` | **fail** | src/main.cpp:46:3: error: 'applyLightState' was not declared in this scope |
| [03-advanced/ml-inference](03-advanced/ml-inference/) | `esp32` | **fail** | src/main.cpp:10:10: fatal error: TensorFlowLite_ESP32.h: No such file or directory |
| [03-advanced/modbus-rtu](03-advanced/modbus-rtu/) | `esp32` | **fail** | src/main.cpp:55:5: error: 'printModbusError' was not declared in this scope |
| [03-advanced/pid-controller](03-advanced/pid-controller/) | `esp32` | **fail** | src/main.cpp:10:10: fatal error: DallasTemperature.h: No such file or directory |
| [03-advanced/rest-api-server](03-advanced/rest-api-server/) | `esp32` | **fail** | src/main.cpp:245:46: error: invalid conversion from 'const AsyncWebHeader*' to 'AsyncWebHeader*' [-fpermissive] |
| [03-advanced/tft-display](03-advanced/tft-display/) | `esp32` | **fail** | src/main.cpp:81:9: error: 'class Adafruit_ILI9341' has no member named 'drawArc'; did you mean 'drawRect'? |
| [03-advanced/tft-touchscreen](03-advanced/tft-touchscreen/) | `esp32` | **fail** | UnknownPackageError: Could not find the package with 'paulstoffregen/XPT2046_Touchscreen @ ^1.4' requirements |
| [03-advanced/voice-recognition](03-advanced/voice-recognition/) | `esp32` | **fail** | src/main.cpp:11:4: error: #error "This project requires ESP32-S3 for audio processing" |
| [03-advanced/websocket-realtime](03-advanced/websocket-realtime/) | `esp32` | **fail** | src/main.cpp:372:7: error: 'broadcastStatus' was not declared in this scope |
| [03-advanced/websocket-server](03-advanced/websocket-server/) | `esp32` | **fail** | src/main.cpp:274:5: error: 'broadcastState' was not declared in this scope |
| [05-cloud-integration/azure-iot-hub](05-cloud-integration/azure-iot-hub/) | `esp32` | **fail** | src/main.cpp:8:10: fatal error: az_core.h: No such file or directory |
| [05-cloud-integration/google-cloud-iot](05-cloud-integration/google-cloud-iot/) | `esp32` | **fail** |  |
| [05-cloud-integration/influxdb-grafana](05-cloud-integration/influxdb-grafana/) | `esp32` | **fail** | src/main.cpp:170:15: error: 'class FluxValue' has no member named 'isDouble'; did you mean 'getDouble'? |
| [05-cloud-integration/node-red](05-cloud-integration/node-red/) | `esp32` | **fail** | src/main.cpp:79:20: error: 'LED_BUILTIN' was not declared in this scope |
| [05-esp32-cam-projects/doorbell-cam](05-esp32-cam-projects/doorbell-cam/) | `esp32cam` | **fail** | src/main.cpp:431:33: error: call to 'AsyncWebServerRequest::pathArg' declared with attribute error: ERR: pathArg() requires -D ASYNCWEBSERVER_REGEX and only wor |
| [05-esp32-cam-projects/face-detection](05-esp32-cam-projects/face-detection/) | `esp32cam` | **fail** | src/main.cpp:13:10: fatal error: fd_forward.h: No such file or directory |
| [05-esp32-cam-projects/telegram-camera](05-esp32-cam-projects/telegram-camera/) | `esp32cam` | **fail** | src/main.cpp:135:3: error: no matching function for call to 'UniversalTelegramBot::sendPhotoByBinary(String&, const char [11], size_t&, sendPhoto(String, String |
| [07-display-projects/hub75-matrix-panel](07-display-projects/hub75-matrix-panel/) | `esp32` | **fail** | pio/07-display-projects_hub75-matrix-panel/libdeps/esp32/ESP32 HUB75 LED MATRIX PANEL DMA Display/src/ESP32-HUB75-MatrixPanel-I2S-DMA.h:40:12: fatal error: Adaf |
| [07-display-projects/vga-output](07-display-projects/vga-output/) | `esp32` | **fail** | UnknownPackageError: Could not find the package with 'bitluni/bitluni ESP32Lib @ ^0.3.3' requirements |
| [09-protocols-advanced/canopen-node](09-protocols-advanced/canopen-node/) | `esp32` | **fail** | src/main.cpp:11:13: error: no matching function for call to 'ESP32SJA1000Class::begin()' |
| [10-retro-gaming/ble-gamepad](10-retro-gaming/ble-gamepad/) | `esp32` | **fail** | pio/10-retro-gaming_ble-gamepad/libdeps/esp32/ESP32-BLE-Gamepad/BleOutputReceiver.h:17:10: error: 'void BleOutputReceiver::onWrite(NimBLECharacteristic*)' marke |
| [14-hardware-level/ic-at24c256-eeprom](14-hardware-level/ic-at24c256-eeprom/) | `esp32` | **fail** | src/main.cpp:8:1: error: 'I2C_EEPROM' does not name a type |
| [14-hardware-level/ic-max7219-led-driver](14-hardware-level/ic-max7219-led-driver/) | `esp32` | **fail** | pio/14-hardware-level_ic-max7219-led-driver/libdeps/esp32/LedControl/src/LedControl.h:30:10: fatal error: avr/pgmspace.h: No such file or directory |
| [15-tinyml-ai/voice-keyword-spotting](15-tinyml-ai/voice-keyword-spotting/) | `esp32` | **fail** | src/main.cpp:7:10: fatal error: tensorflow/lite/version.h: No such file or directory |
| [21-motor-control-advanced/servo-easing](21-motor-control-advanced/servo-easing/) | `esp32` | **fail** | src/main.cpp:16:33: error: 'DO_NOT_WAIT' was not declared in this scope |
