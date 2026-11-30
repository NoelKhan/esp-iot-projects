#include <Arduino.h>
#include <ArduinoJson.h>

// ESP32 <-> Raspberry Pi (USB Serial)
// Designed to communicate with a Python script on the RPi

void setup() {
  // Higher baud rate for data transfer
  Serial.begin(921600);
}

void loop() {
  // Receive JSON from RPi
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, input);

    if (!error) {
      const char* cmd = doc["command"];
      if (strcmp(cmd, "led_on") == 0) {
        // Execute command
      }
      
      // Response
      StaticJsonDocument<200> resp;
      resp["status"] = "ok";
      resp["received_cmd"] = cmd;
      String output;
      serializeJson(resp, output);
      Serial.println(output);
    }
  }

  // Send Telemetry
  static unsigned long lastSend = 0;
  if (millis() - lastSend > 1000) {
    lastSend = millis();
    StaticJsonDocument<200> data;
    data["sensor"] = "temperature";
    data["value"] = random(20, 30);
    String output;
    serializeJson(data, output);
    Serial.println(output);
  }
}
