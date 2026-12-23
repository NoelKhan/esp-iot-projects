/**
 * Touch Sensor Controller
 * ESP32 capacitive touch interface
 * Supports touch buttons, sliders, and wheels
 */

#include <Arduino.h>

#ifdef ESP32
  #include <WiFi.h>
#else
  #error "This project requires ESP32 with capacitive touch pins"
#endif

// ============ CONFIGURATION ============
// ESP32 Touch Pins: T0=GPIO4, T1=0, T2=2, T3=15, T4=13, T5=12, T6=14, T7=27, T8=33, T9=32

#define TOUCH_PIN_1 T0  // GPIO4
#define TOUCH_PIN_2 T2  // GPIO2
#define TOUCH_PIN_3 T3  // GPIO15
#define TOUCH_PIN_4 T4  // GPIO13
#define TOUCH_PIN_5 T5  // GPIO12

#define TOUCH_THRESHOLD 40  // Adjust based on your setup
#define DEBOUNCE_MS 50

// LED outputs for feedback
#define LED_1 16
#define LED_2 17
#define LED_3 18
#define LED_4 19
#define LED_5 21

// ============ GLOBALS ============
int touchPins[] = {TOUCH_PIN_1, TOUCH_PIN_2, TOUCH_PIN_3, TOUCH_PIN_4, TOUCH_PIN_5};
int ledPins[] = {LED_1, LED_2, LED_3, LED_4, LED_5};
bool touchStates[5] = {false};
bool lastTouchStates[5] = {false};
unsigned long lastDebounce[5] = {0};

int calibrationValues[5] = {0};

// Slider tracking
int sliderValue = 0;
int lastSliderValue = 0;

enum Gesture { NONE, SWIPE_LEFT, SWIPE_RIGHT, TAP, DOUBLE_TAP, LONG_PRESS };

// Prototypes (Arduino generates these for .ino sketches)
void calibrateTouchPins();
bool isTouched(int pinIndex);
void readTouchInputs();
void onTouchPress(int pinIndex);
void onTouchRelease(int pinIndex);
int readSlider();
Gesture detectGesture();
void handleGesture(Gesture g);
void printTouchValues();

// ============ TOUCH FUNCTIONS ============
void calibrateTouchPins() {
  Serial.println("📐 Calibrating touch sensors...");
  Serial.println("   Don't touch any pins during calibration!\n");
  
  delay(1000);
  
  // Take multiple readings and average
  for (int i = 0; i < 5; i++) {
    long sum = 0;
    for (int j = 0; j < 10; j++) {
      sum += touchRead(touchPins[i]);
      delay(10);
    }
    calibrationValues[i] = sum / 10;
    Serial.printf("   Touch %d (GPIO%d): baseline = %d\n", 
                  i + 1, touchPins[i], calibrationValues[i]);
  }
  
  Serial.println("\n✅ Calibration complete!\n");
}

bool isTouched(int pinIndex) {
  int value = touchRead(touchPins[pinIndex]);
  // Touch detected when value drops below threshold
  return value < (calibrationValues[pinIndex] - TOUCH_THRESHOLD);
}

void readTouchInputs() {
  for (int i = 0; i < 5; i++) {
    bool currentTouch = isTouched(i);
    
    // Debounce
    if (currentTouch != lastTouchStates[i]) {
      lastDebounce[i] = millis();
    }
    
    if ((millis() - lastDebounce[i]) > DEBOUNCE_MS) {
      if (currentTouch != touchStates[i]) {
        touchStates[i] = currentTouch;
        
        // Handle touch event
        if (currentTouch) {
          onTouchPress(i);
        } else {
          onTouchRelease(i);
        }
      }
    }
    
    lastTouchStates[i] = currentTouch;
  }
}

// ============ EVENT HANDLERS ============
void onTouchPress(int pinIndex) {
  Serial.printf("👆 Touch %d PRESSED\n", pinIndex + 1);
  digitalWrite(ledPins[pinIndex], HIGH);
  
  // Play tone (if piezo connected)
  // tone(BUZZER_PIN, 440 + pinIndex * 100, 50);
}

void onTouchRelease(int pinIndex) {
  Serial.printf("👆 Touch %d RELEASED\n", pinIndex + 1);
  digitalWrite(ledPins[pinIndex], LOW);
}

// ============ SLIDER MODE ============
// Uses multiple touch pads as a linear slider
int readSlider() {
  int totalWeight = 0;
  int weightedSum = 0;
  
  for (int i = 0; i < 5; i++) {
    int value = touchRead(touchPins[i]);
    int touch = calibrationValues[i] - value;
    
    if (touch > TOUCH_THRESHOLD) {
      weightedSum += (i + 1) * touch;
      totalWeight += touch;
    }
  }
  
  if (totalWeight > 0) {
    return map(weightedSum / totalWeight * 100 / 5, 20, 100, 0, 100);
  }
  
  return -1;  // No touch detected
}

// ============ GESTURE DETECTION ============
struct GestureState {
  int firstTouch;
  int lastTouch;
  unsigned long touchStart;
  int tapCount;
  unsigned long lastTapTime;
};

GestureState gestureState = {-1, -1, 0, 0, 0};

Gesture detectGesture() {
  static Gesture detected = NONE;
  
  // Find first and last touched pad
  int first = -1, last = -1;
  for (int i = 0; i < 5; i++) {
    if (touchStates[i]) {
      if (first == -1) first = i;
      last = i;
    }
  }
  
  // Track touch start
  if (first != -1 && gestureState.firstTouch == -1) {
    gestureState.firstTouch = first;
    gestureState.lastTouch = last;
    gestureState.touchStart = millis();
  }
  
  // Touch released
  if (first == -1 && gestureState.firstTouch != -1) {
    unsigned long duration = millis() - gestureState.touchStart;
    int delta = gestureState.lastTouch - gestureState.firstTouch;
    
    if (duration > 500) {
      detected = LONG_PRESS;
    } else if (abs(delta) >= 2) {
      detected = (delta > 0) ? SWIPE_RIGHT : SWIPE_LEFT;
    } else {
      // Check for double tap
      if (millis() - gestureState.lastTapTime < 300) {
        detected = DOUBLE_TAP;
        gestureState.tapCount = 0;
      } else {
        detected = TAP;
        gestureState.lastTapTime = millis();
      }
    }
    
    gestureState.firstTouch = -1;
    gestureState.lastTouch = -1;
    
    return detected;
  }
  
  // Update last touch position during swipe
  if (last != -1) {
    gestureState.lastTouch = last;
  }
  
  return NONE;
}

void handleGesture(Gesture g) {
  switch (g) {
    case SWIPE_LEFT:
      Serial.println("👈 SWIPE LEFT");
      break;
    case SWIPE_RIGHT:
      Serial.println("👉 SWIPE RIGHT");
      break;
    case TAP:
      Serial.println("👆 TAP");
      break;
    case DOUBLE_TAP:
      Serial.println("👆👆 DOUBLE TAP");
      break;
    case LONG_PRESS:
      Serial.println("👆⏳ LONG PRESS");
      break;
    default:
      break;
  }
}

// ============ DEBUG OUTPUT ============
void printTouchValues() {
  Serial.print("Touch values: ");
  for (int i = 0; i < 5; i++) {
    int value = touchRead(touchPins[i]);
    int delta = calibrationValues[i] - value;
    Serial.printf("T%d=%d(%+d) ", i + 1, value, delta);
  }
  Serial.println();
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n👆 ESP32 Touch Sensor Controller");
  Serial.println("=================================\n");
  
  // Initialize LED pins
  for (int i = 0; i < 5; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  
  // Calibrate touch sensors
  calibrateTouchPins();
  
  Serial.println("✅ Ready! Touch the pads...\n");
  Serial.println("Commands:");
  Serial.println("   raw    - Show raw touch values");
  Serial.println("   cal    - Recalibrate");
  Serial.println("   slider - Toggle slider mode\n");
}

// ============ LOOP ============
bool sliderMode = false;
bool showRaw = false;

void loop() {
  // Handle Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "raw") {
      showRaw = !showRaw;
      Serial.println(showRaw ? "📊 Raw mode ON" : "📊 Raw mode OFF");
    } else if (cmd == "cal") {
      calibrateTouchPins();
    } else if (cmd == "slider") {
      sliderMode = !sliderMode;
      Serial.println(sliderMode ? "📏 Slider mode ON" : "📏 Slider mode OFF");
    }
  }
  
  if (showRaw) {
    printTouchValues();
    delay(200);
    return;
  }
  
  if (sliderMode) {
    // Slider mode
    int value = readSlider();
    if (value != -1 && abs(value - lastSliderValue) > 2) {
      Serial.printf("📏 Slider: %d%%\n", value);
      lastSliderValue = value;
    }
  } else {
    // Button mode with gesture detection
    readTouchInputs();
    
    Gesture g = detectGesture();
    if (g != NONE) {
      handleGesture(g);
    }
  }
  
  delay(10);
}
