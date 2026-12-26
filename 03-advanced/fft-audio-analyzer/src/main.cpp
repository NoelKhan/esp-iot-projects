/**
 * FFT Audio Spectrum Analyzer
 * Real-time frequency analysis with OLED display
 * The highest frequency it can show is half the sampling rate, which it measures at the start
 */

#include <Arduino.h>
#include <arduinoFFT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============ CONFIGURATION ============

// Microphone (INMP441, MAX4466, or analog mic)
#define MIC_PIN 34           // ADC pin for analog mic
// For I2S digital mic (INMP441), see I2S configuration below

// OLED Display
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// FFT Configuration
#define SAMPLES 512          // Must be power of 2
#define SAMPLING_FREQUENCY 40000  // Hz wanted. analogRead() may be too slow for it, so the real rate is measured

// Band configuration
#define NUM_BANDS 16
#define NOISE_THRESHOLD 500  // Adjust based on your mic

// ============ GLOBALS ============
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
ArduinoFFT<double> FFT = ArduinoFFT<double>();

double vReal[SAMPLES];
double vImag[SAMPLES];
unsigned int sampling_period_us;
double samplingRate = SAMPLING_FREQUENCY;  // Hz, measured with every set of samples

int bandValues[NUM_BANDS] = {0};
int bandPeaks[NUM_BANDS] = {0};

// Frequency bands (Hz) - logarithmic scale
const int bandFreqs[NUM_BANDS + 1] = {
  63, 125, 250, 500, 750, 1000, 1500, 2000,
  3000, 4000, 5000, 6000, 8000, 10000, 15000, 20000, 25000
};

// ============ AUDIO SAMPLING ============
void sampleAudio() {
  unsigned long startTime = micros();
  double sum = 0;
  
  for (int i = 0; i < SAMPLES; i++) {
    // Wait for the time of this sample
    while (micros() - startTime < sampling_period_us * i) {
      // Busy wait for precise timing
    }
    vReal[i] = analogRead(MIC_PIN);
    vImag[i] = 0;
    sum += vReal[i];
  }
  samplingRate = SAMPLES * 1000000.0 / (micros() - startTime);
  
  // The microphone's output swings around a fixed voltage. Without this it would show up as a huge signal at 0 Hz
  double average = sum / SAMPLES;
  for (int i = 0; i < SAMPLES; i++) vReal[i] -= average;
}

// ============ FFT PROCESSING ============
void computeFFT() {
  // Perform FFT
  FFT.windowing(vReal, SAMPLES, FFT_WIN_TYP_HAMMING, FFT_FORWARD);
  FFT.compute(vReal, vImag, SAMPLES, FFT_FORWARD);
  FFT.complexToMagnitude(vReal, vImag, SAMPLES);
  
  // Map FFT bins to bands
  for (int band = 0; band < NUM_BANDS; band++) {
    int startBin = ceil(bandFreqs[band] * SAMPLES / samplingRate);
    int endBin = ceil(bandFreqs[band + 1] * SAMPLES / samplingRate);
    
    double sum = 0;
    int count = 0;
    
    for (int bin = startBin; bin < endBin && bin < SAMPLES / 2; bin++) {
      sum += vReal[bin];
      count++;
    }
    
    double average = count > 0 ? sum / count : 0;
    
    // Apply noise threshold
    if (average < NOISE_THRESHOLD) {
      average = 0;
    }
    
    // Normalize to display height
    int value = map(average, 0, 2000, 0, SCREEN_HEIGHT - 10);
    value = constrain(value, 0, SCREEN_HEIGHT - 10);
    
    bandValues[band] = value;
    
    // Update peak
    if (value > bandPeaks[band]) {
      bandPeaks[band] = value;
    }
  }
}

// ============ DISPLAY ============
void drawSpectrum() {
  display.clearDisplay();
  
  int barWidth = SCREEN_WIDTH / NUM_BANDS;
  
  for (int i = 0; i < NUM_BANDS; i++) {
    int x = i * barWidth;
    int height = bandValues[i];
    int y = SCREEN_HEIGHT - height;
    
    // Draw bar
    display.fillRect(x, y, barWidth - 1, height, SSD1306_WHITE);
    
    // Draw peak indicator
    int peakY = SCREEN_HEIGHT - bandPeaks[i];
    display.drawFastHLine(x, peakY, barWidth - 1, SSD1306_WHITE);
    
    // Peak decay
    if (bandPeaks[i] > 0) {
      bandPeaks[i] -= 2;
    }
  }
  
  // Draw frequency labels
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("63");
  display.setCursor(SCREEN_WIDTH - 24, 0);
  display.print("20k");
  
  display.display();
}

void drawVU() {
  display.clearDisplay();
  
  // Calculate overall volume
  double totalEnergy = 0;
  for (int i = 1; i < SAMPLES / 2; i++) {
    totalEnergy += vReal[i];
  }
  
  int volume = map(totalEnergy, 0, SAMPLES * 500, 0, 100);
  volume = constrain(volume, 0, 100);
  
  // Draw VU meter
  int barWidth = map(volume, 0, 100, 0, SCREEN_WIDTH);
  
  // Color zones (simulated with patterns)
  display.fillRect(0, 20, barWidth, 24, SSD1306_WHITE);
  
  // Labels
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("VOLUME");
  
  display.setTextSize(1);
  display.setCursor(0, 50);
  display.print("0");
  display.setCursor(SCREEN_WIDTH - 18, 50);
  display.print("100");
  
  // Numeric value
  display.setTextSize(2);
  display.setCursor(SCREEN_WIDTH / 2 - 12, 50);
  display.print(volume);
  
  display.display();
}

// ============ PEAK DETECTION ============
void findDominantFrequency() {
  double peak = 0;
  int peakBin = 0;
  
  for (int i = 2; i < SAMPLES / 2; i++) {
    if (vReal[i] > peak) {
      peak = vReal[i];
      peakBin = i;
    }
  }
  
  double frequency = peakBin * samplingRate / SAMPLES;
  
  if (peak > NOISE_THRESHOLD) {
    Serial.printf("🎵 Peak: %.1f Hz (magnitude: %.0f)\n", frequency, peak);
  }
}

// ============ MODES ============
enum DisplayMode {
  MODE_SPECTRUM,
  MODE_VU_METER,
  MODE_PEAK_DETECT
};

DisplayMode currentMode = MODE_SPECTRUM;

void switchMode() {
  currentMode = (DisplayMode)((currentMode + 1) % 3);
  
  const char* modeNames[] = {"Spectrum", "VU Meter", "Peak Detect"};
  Serial.printf("📊 Mode: %s\n", modeNames[currentMode]);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🎵 FFT Audio Spectrum Analyzer");
  Serial.println("===============================\n");
  
  // Initialize display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("❌ OLED not found!");
    while (1);
  }
  
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20);
  display.println("AUDIO");
  display.setCursor(0, 40);
  display.println("ANALYZER");
  display.display();
  delay(2000);
  
  Serial.println("✅ Display initialized");
  
  // Initialize ADC
  #ifdef ESP32
    analogReadResolution(12);  // 12-bit ADC
    analogSetAttenuation(ADC_11db);
  #endif
  
  // Calculate sampling period
  sampling_period_us = round(1000000 * (1.0 / SAMPLING_FREQUENCY));
  
  Serial.printf("📊 FFT Configuration:\n");
  Serial.printf("   Samples: %d\n", SAMPLES);
  sampleAudio();
  Serial.printf("   Sampling rate: %.0f Hz (wanted: %d Hz)\n", samplingRate, SAMPLING_FREQUENCY);
  Serial.printf("   Max frequency: %.0f Hz\n", samplingRate / 2);
  Serial.printf("   Frequency resolution: %.1f Hz\n", samplingRate / SAMPLES);
  Serial.printf("   Bands: %d\n", NUM_BANDS);
  
  Serial.println("\n🎤 Microphone ready");
  Serial.println("\n📋 Serial Commands:");
  Serial.println("   m - Switch display mode");
  Serial.println("   p - Show peak frequency\n");
}

// ============ LOOP ============
void loop() {
  // Sample audio
  sampleAudio();
  
  // Compute FFT
  computeFFT();
  
  // Update display based on mode
  switch (currentMode) {
    case MODE_SPECTRUM:
      drawSpectrum();
      break;
    case MODE_VU_METER:
      drawVU();
      break;
    case MODE_PEAK_DETECT:
      findDominantFrequency();
      drawSpectrum();
      break;
  }
  
  // Serial commands
  if (Serial.available()) {
    char cmd = Serial.read();
    
    if (cmd == 'm' || cmd == 'M') {
      switchMode();
    }
    else if (cmd == 'p' || cmd == 'P') {
      findDominantFrequency();
    }
  }
}

/*
 * WIRING (Analog Microphone):
 *   MAX4466/MAX9814
 *   ----------------
 *   VCC    ── 3.3V
 *   GND    ── GND
 *   OUT    ── GPIO34 (ADC)
 *   GAIN   ── Adjust pot for ~1.6V DC offset
 * 
 * WIRING (I2S Digital Mic - INMP441):
 *   INMP441   ESP32
 *   -------   -----
 *   VDD    ── 3.3V
 *   GND    ── GND
 *   WS     ── GPIO15 (Word Select/LRCLK)
 *   SCK    ── GPIO14 (Bit Clock)
 *   SD     ── GPIO32 (Serial Data)
 *   L/R    ── GND (Left channel)
 * 
 * OLED Display:
 *   SSD1306   ESP32
 *   -------   -----
 *   VCC    ── 3.3V
 *   GND    ── GND
 *   SDA    ── GPIO21
 *   SCL    ── GPIO22
 * 
 * FFT BASICS:
 * - Converts time-domain signal to frequency domain
 * - Shows which frequencies are present
 * - Sample rate must be 2x max frequency (Nyquist)
 * - More samples = better frequency resolution
 * - Windowing reduces spectral leakage
 * 
 * MICROPHONE TYPES:
 * - Analog: MAX4466, MAX9814 (easy to use)
 * - I2S Digital: INMP441, ICS43434 (better quality)
 * - Electret with amp (requires external circuit)
 * 
 * FREQUENCY BANDS:
 * - Sub-bass: 20-60 Hz
 * - Bass: 60-250 Hz
 * - Low mids: 250-500 Hz
 * - Mids: 500-2000 Hz
 * - High mids: 2000-4000 Hz
 * - Highs: 4000-20000 Hz
 * 
 * APPLICATIONS:
 * - Music visualizer
 * - Sound level meter
 * - Frequency analyzer
 * - Tuning instrument
 * - Voice detection
 * - Audio reactive lighting
 */
