/**
 * Voice Command Recognition (ESP32-S3)
 * Offline voice control using Edge Impulse
 * Wake word + command detection
 */

#include <Arduino.h>

// This requires ESP32-S3 with PSRAM for audio buffering
#ifndef CONFIG_IDF_TARGET_ESP32S3
  #error "This project requires ESP32-S3 for audio processing"
#endif

#include <driver/i2s.h>
#include <WiFi.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// I2S Microphone pins (INMP441 or similar)
#define I2S_WS  15   // Word Select (LRCLK)
#define I2S_SD  13   // Serial Data
#define I2S_SCK 2    // Serial Clock (BCLK)

// Audio settings
#define SAMPLE_RATE 16000
#define SAMPLE_BITS 16
#define CHANNELS 1
#define BUFFER_SIZE 512

// Command output pins
#define LED_PIN 4
#define RELAY1_PIN 5
#define RELAY2_PIN 18

// ============ I2S CONFIGURATION ============
void setupI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = BUFFER_SIZE,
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

// ============ AUDIO BUFFER ============
int16_t audioBuffer[BUFFER_SIZE];
float features[BUFFER_SIZE];

bool readAudio() {
  size_t bytesRead = 0;
  i2s_read(I2S_NUM_0, audioBuffer, sizeof(audioBuffer), &bytesRead, portMAX_DELAY);
  
  if (bytesRead != sizeof(audioBuffer)) {
    return false;
  }
  
  // Convert to float and normalize
  for (int i = 0; i < BUFFER_SIZE; i++) {
    features[i] = audioBuffer[i] / 32768.0f;
  }
  
  return true;
}

// ============ SIMPLE VOICE DETECTION ============
// Note: For real voice recognition, use:
// - Edge Impulse (https://edgeimpulse.com)
// - TensorFlow Lite Micro
// This is a simplified demo showing audio level detection

float calculateRMS() {
  float sum = 0;
  for (int i = 0; i < BUFFER_SIZE; i++) {
    sum += features[i] * features[i];
  }
  return sqrt(sum / BUFFER_SIZE);
}

float calculateZeroCrossings() {
  int crossings = 0;
  for (int i = 1; i < BUFFER_SIZE; i++) {
    if ((features[i-1] >= 0 && features[i] < 0) ||
        (features[i-1] < 0 && features[i] >= 0)) {
      crossings++;
    }
  }
  return (float)crossings / BUFFER_SIZE;
}

// ============ COMMAND DETECTION (SIMULATED) ============
// In production, replace with Edge Impulse or TFLite model

enum Command {
  CMD_NONE,
  CMD_LIGHT_ON,
  CMD_LIGHT_OFF,
  CMD_FAN_ON,
  CMD_FAN_OFF,
  CMD_UNKNOWN
};

const char* commandNames[] = {
  "None", "Light On", "Light Off", "Fan On", "Fan Off", "Unknown"
};

Command detectCommand(float rms, float zcr) {
  // This is a placeholder - real implementation would use ML model
  // Edge Impulse provides easy deployment for ESP32-S3
  
  static unsigned long lastDetection = 0;
  static bool waitingForCommand = false;
  static unsigned long speechStart = 0;
  
  // Detect speech (RMS threshold)
  if (rms > 0.05) {
    if (!waitingForCommand) {
      speechStart = millis();
      waitingForCommand = true;
      Serial.println("🎤 Listening...");
    }
    lastDetection = millis();
  }
  
  // Speech ended
  if (waitingForCommand && millis() - lastDetection > 500) {
    waitingForCommand = false;
    unsigned long duration = lastDetection - speechStart;
    
    Serial.printf("   Speech duration: %lu ms\n", duration);
    Serial.printf("   RMS: %.3f, ZCR: %.3f\n", rms, zcr);
    
    // Simulate command detection based on duration
    // (Real implementation uses ML model)
    if (duration > 300 && duration < 800) {
      return CMD_LIGHT_ON;
    } else if (duration > 800 && duration < 1200) {
      return CMD_LIGHT_OFF;
    } else if (duration > 1200 && duration < 1600) {
      return CMD_FAN_ON;
    } else if (duration > 1600) {
      return CMD_FAN_OFF;
    }
    
    return CMD_UNKNOWN;
  }
  
  return CMD_NONE;
}

// ============ COMMAND EXECUTION ============
void executeCommand(Command cmd) {
  switch (cmd) {
    case CMD_LIGHT_ON:
      digitalWrite(LED_PIN, HIGH);
      digitalWrite(RELAY1_PIN, HIGH);
      Serial.println("💡 Light ON");
      break;
      
    case CMD_LIGHT_OFF:
      digitalWrite(LED_PIN, LOW);
      digitalWrite(RELAY1_PIN, LOW);
      Serial.println("💡 Light OFF");
      break;
      
    case CMD_FAN_ON:
      digitalWrite(RELAY2_PIN, HIGH);
      Serial.println("🌀 Fan ON");
      break;
      
    case CMD_FAN_OFF:
      digitalWrite(RELAY2_PIN, LOW);
      Serial.println("🌀 Fan OFF");
      break;
      
    case CMD_UNKNOWN:
      Serial.println("❓ Unknown command");
      // Blink LED to indicate unknown
      for (int i = 0; i < 3; i++) {
        digitalWrite(LED_PIN, HIGH);
        delay(100);
        digitalWrite(LED_PIN, LOW);
        delay(100);
      }
      break;
      
    default:
      break;
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🎤 Voice Command Recognition (ESP32-S3)");
  Serial.println("========================================\n");
  
  // Check PSRAM
  if (psramFound()) {
    Serial.printf("✅ PSRAM found: %d bytes\n", ESP.getPsramSize());
  } else {
    Serial.println("⚠️ No PSRAM - audio buffering may be limited");
  }
  
  // Initialize output pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  
  // Initialize I2S microphone
  Serial.println("Initializing I2S microphone...");
  setupI2S();
  Serial.println("✅ I2S initialized");
  
  // Connect WiFi (optional - for cloud integration)
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n⚠️ WiFi not connected (offline mode)");
  }
  
  Serial.println("\n🎤 Voice Commands Ready!");
  Serial.println("   Supported commands (simulated):");
  Serial.println("   - 'Light On' / 'Light Off'");
  Serial.println("   - 'Fan On' / 'Fan Off'");
  Serial.println("\n   Note: For real voice recognition,");
  Serial.println("   deploy an Edge Impulse model.\n");
}

// ============ LOOP ============
void loop() {
  // Read audio
  if (readAudio()) {
    // Calculate features
    float rms = calculateRMS();
    float zcr = calculateZeroCrossings();
    
    // Detect command
    Command cmd = detectCommand(rms, zcr);
    
    // Execute if command detected
    if (cmd != CMD_NONE) {
      Serial.printf("🎯 Detected: %s\n", commandNames[cmd]);
      executeCommand(cmd);
    }
  }
  
  // Small delay
  delay(10);
}

/*
 * EDGE IMPULSE INTEGRATION:
 * 
 * 1. Create project at https://edgeimpulse.com
 * 2. Record training data (keyword samples)
 * 3. Design impulse with MFCC + NN classifier
 * 4. Train model
 * 5. Deploy as Arduino library
 * 6. Replace detectCommand() with:
 *
 *    #include <your_project_inferencing.h>
 *    
 *    signal_t signal;
 *    signal.total_length = EI_CLASSIFIER_RAW_SAMPLE_COUNT;
 *    signal.get_data = &get_audio_signal_data;
 *    
 *    ei_impulse_result_t result;
 *    run_classifier(&signal, &result, false);
 *    
 *    for (int i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
 *      if (result.classification[i].value > 0.8) {
 *        // Command detected!
 *      }
 *    }
 */
