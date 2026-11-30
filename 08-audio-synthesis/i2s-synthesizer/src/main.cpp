#include <Arduino.h>
#include "driver/i2s.h"

// Simple Sine Wave Synthesizer via I2S (MAX98357A or PCM5102)

#define I2S_BCK 26
#define I2S_WS  25
#define I2S_DO  22
#define SAMPLE_RATE 44100
#define WAVE_FREQ 440 // A4

void setup() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S_MSB,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false
  };
  
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_DO,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
}

void loop() {
  // Generate Sine Wave
  // This is blocking code for simplicity, real synth uses buffers/DMA interrupt
  
  static float angle = 0;
  float angleStep = (2 * PI * WAVE_FREQ) / SAMPLE_RATE;
  
  int16_t sample_buffer[1024];
  size_t bytes_written;

  for (int i=0; i<1024; i+=2) {
    int16_t val = (int16_t)(sin(angle) * 10000); 
    sample_buffer[i] = val;     // Left
    sample_buffer[i+1] = val;   // Right
    angle += angleStep;
    if (angle > 2*PI) angle -= 2*PI;
  }
  
  i2s_write(I2S_NUM_0, sample_buffer, sizeof(sample_buffer), &bytes_written, portMAX_DELAY);
}
