#include <Arduino.h>
// Step counting algorithm usually involves:
// 1. Reading Accelerometer (x,y,z)
// 2. Calculating Magnitude
// 3. Low-pass filtering to remove jitter
// 4. Detecting peaks crossing a threshold

int steps = 0;
float threshold = 12.0; // m/s^2 (G is 9.8)

void setup() {
  Serial.begin(115200);
  // Init Accel
}

void loop() {
  // float mag = readAccelMagnitude();
  // if (mag > threshold && !stepFlag) {
  //    steps++;
  //    stepFlag = true;
  // }
  // if (mag < threshold) stepFlag = false;
  
  Serial.print("Steps: ");
  Serial.println(steps);
  delay(100);
}
