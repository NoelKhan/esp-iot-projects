/**
 * TensorFlow Lite Micro - ML Inference
 * Run machine learning models on ESP32
 * Example: Person detection, gesture recognition
 */

#include <Arduino.h>

// TensorFlow Lite Micro headers
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"

// Include your model (converted to C array)
// Generate with: xxd -i model.tflite > model_data.h
// For this example, we'll create a simple sine model

// ============ SIMPLE SINE MODEL (Hello World) ============
// This is a tiny model that predicts sin(x)
// In production, use your own trained model

const unsigned char sine_model[] = {
  // TFLite model bytes would go here
  // For demo, we'll use a placeholder
  0x00  // Placeholder - replace with actual model
};
const unsigned int sine_model_len = 1;

// ============ CONFIGURATION ============
#define TENSOR_ARENA_SIZE 2 * 1024  // Adjust based on model

// ============ GLOBALS ============
const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;
uint8_t tensor_arena[TENSOR_ARENA_SIZE];

bool modelLoaded = false;

// ============ MODEL INITIALIZATION ============
bool setupModel() {
  Serial.println("Loading TensorFlow Lite model...");
  
  // Map the model
  model = tflite::GetModel(sine_model);
  
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    Serial.printf("Model schema version %d doesn't match %d\n",
                  model->version(), TFLITE_SCHEMA_VERSION);
    return false;
  }
  
  // Create resolver with all ops
  static tflite::AllOpsResolver resolver;
  
  // Build interpreter
  static tflite::MicroInterpreter static_interpreter(
      model, resolver, tensor_arena, TENSOR_ARENA_SIZE);
  interpreter = &static_interpreter;
  
  // Allocate tensors
  TfLiteStatus allocate_status = interpreter->AllocateTensors();
  if (allocate_status != kTfLiteOk) {
    Serial.println("AllocateTensors() failed");
    return false;
  }
  
  // Get input/output tensors
  input = interpreter->input(0);
  output = interpreter->output(0);
  
  // Print model info
  Serial.println("Model loaded successfully!");
  Serial.printf("   Input: dims=%d, type=%d\n", input->dims->size, input->type);
  Serial.printf("   Output: dims=%d, type=%d\n", output->dims->size, output->type);
  Serial.printf("   Arena used: %d bytes\n", interpreter->arena_used_bytes());
  
  return true;
}

// ============ RUN INFERENCE ============
float runInference(float inputValue) {
  if (!modelLoaded) return 0;
  
  // Quantize input if needed (for int8 models)
  if (input->type == kTfLiteInt8) {
    int8_t quantized = inputValue / input->params.scale + input->params.zero_point;
    input->data.int8[0] = quantized;
  } else {
    input->data.f[0] = inputValue;
  }
  
  // Run inference
  unsigned long startTime = micros();
  TfLiteStatus invoke_status = interpreter->Invoke();
  unsigned long inferenceTime = micros() - startTime;
  
  if (invoke_status != kTfLiteOk) {
    Serial.println("Invoke failed!");
    return 0;
  }
  
  // Dequantize output if needed
  float outputValue;
  if (output->type == kTfLiteInt8) {
    outputValue = (output->data.int8[0] - output->params.zero_point) * output->params.scale;
  } else {
    outputValue = output->data.f[0];
  }
  
  Serial.printf("Inference: %.3f → %.3f (%.0f µs)\n", 
                inputValue, outputValue, (float)inferenceTime);
  
  return outputValue;
}

// ============ DEMO: SINE WAVE PREDICTION ============
void runSineDemo() {
  Serial.println("\n📊 Sine Wave Prediction Demo:");
  Serial.println("   Input (x)  |  Predicted  |  Actual sin(x)");
  Serial.println("   -----------|-------------|----------------");
  
  for (float x = 0; x <= 6.28; x += 0.5) {
    float predicted = runInference(x);
    float actual = sin(x);
    Serial.printf("   %8.3f   |  %8.3f   |  %8.3f\n", x, predicted, actual);
    delay(100);
  }
}

// ============ ALTERNATIVE: GESTURE RECOGNITION ============
// This shows the structure for a more complex model

struct GestureResult {
  const char* name;
  float confidence;
};

GestureResult classifyGesture(float* accelerometerData, int dataLength) {
  GestureResult result = {"unknown", 0.0};
  
  if (!modelLoaded) return result;
  
  // Copy accelerometer data to input tensor
  for (int i = 0; i < dataLength && i < input->dims->data[1]; i++) {
    if (input->type == kTfLiteFloat32) {
      input->data.f[i] = accelerometerData[i];
    }
  }
  
  // Run inference
  if (interpreter->Invoke() != kTfLiteOk) {
    return result;
  }
  
  // Find highest confidence class
  const char* gestures[] = {"punch", "flex", "wave", "idle"};
  int numClasses = output->dims->data[1];
  float maxConf = 0;
  int maxIdx = 0;
  
  for (int i = 0; i < numClasses; i++) {
    float conf = output->data.f[i];
    if (conf > maxConf) {
      maxConf = conf;
      maxIdx = i;
    }
  }
  
  result.name = gestures[maxIdx];
  result.confidence = maxConf;
  
  return result;
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🧠 TensorFlow Lite Micro");
  Serial.println("========================\n");
  
  // Print memory info
  Serial.printf("Free heap: %d bytes\n", ESP.getFreeHeap());
  #ifdef BOARD_HAS_PSRAM
    Serial.printf("Free PSRAM: %d bytes\n", ESP.getFreePsram());
  #endif
  
  // Load model
  // Note: The placeholder model won't actually work
  // Replace sine_model with your actual TFLite model bytes
  
  Serial.println("\n⚠️ Demo Mode (placeholder model)");
  Serial.println("   To use real inference:");
  Serial.println("   1. Train a model in TensorFlow");
  Serial.println("   2. Convert to TFLite");
  Serial.println("   3. Convert to C array: xxd -i model.tflite");
  Serial.println("   4. Include in this sketch\n");
  
  // Uncomment to load actual model:
  // modelLoaded = setupModel();
  
  Serial.println("\n📋 Commands:");
  Serial.println("   sine     - Run sine prediction demo");
  Serial.println("   infer:N  - Run inference on value N");
  Serial.println("   info     - Show model info\n");
}

// ============ LOOP ============
void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "sine") {
      // Demo mode - just show what it would do
      Serial.println("\n📊 Sine Demo (simulated):");
      for (float x = 0; x <= 6.28; x += 0.5) {
        Serial.printf("   x=%.2f → sin(x)=%.3f\n", x, sin(x));
        delay(100);
      }
    }
    else if (cmd.startsWith("infer:")) {
      float value = cmd.substring(6).toFloat();
      if (modelLoaded) {
        runInference(value);
      } else {
        Serial.printf("Simulated: %.3f → %.3f\n", value, sin(value));
      }
    }
    else if (cmd == "info") {
      Serial.println("\n📊 Model Info:");
      Serial.printf("   Model loaded: %s\n", modelLoaded ? "Yes" : "No");
      Serial.printf("   Arena size: %d bytes\n", TENSOR_ARENA_SIZE);
      Serial.printf("   Free heap: %d bytes\n", ESP.getFreeHeap());
    }
  }
  
  delay(10);
}

/*
 * CREATING YOUR OWN MODEL:
 * 
 * 1. Train in Python/TensorFlow:
 *    model = tf.keras.Sequential([...])
 *    model.fit(x_train, y_train)
 *    
 * 2. Convert to TFLite:
 *    converter = tf.lite.TFLiteConverter.from_keras_model(model)
 *    converter.optimizations = [tf.lite.Optimize.DEFAULT]
 *    tflite_model = converter.convert()
 *    
 * 3. Save:
 *    with open('model.tflite', 'wb') as f:
 *        f.write(tflite_model)
 *        
 * 4. Convert to C array:
 *    xxd -i model.tflite > model_data.h
 *    
 * 5. Include in Arduino:
 *    #include "model_data.h"
 *    
 * Popular ESP32 ML applications:
 * - Wake word detection ("Hey ESP")
 * - Gesture recognition (accelerometer)
 * - Person detection (camera)
 * - Sound classification
 * - Anomaly detection (sensors)
 */
