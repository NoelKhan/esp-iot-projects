#include <Arduino.h>
#include <ArduinoJson.h>

// ESP32 <-> Raspberry Pi (USB Serial)
// Designed to communicate with a Python script on the RPi

#define LED_PIN 2
#ifdef ESP8266
  #define LED_ON LOW  // The LED on a NodeMCU is on when its pin is low
#else
  #define LED_ON HIGH
#endif

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, !LED_ON);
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
      bool known = true;
      if (cmd && strcmp(cmd, "led_on") == 0) digitalWrite(LED_PIN, LED_ON);
      else if (cmd && strcmp(cmd, "led_off") == 0) digitalWrite(LED_PIN, !LED_ON);
      else known = false;  // Unknown, or no text under "command"
      
      // Response
      StaticJsonDocument<200> resp;
      resp["status"] = known ? "ok" : "error";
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
    data["value"] = random(20, 30);  // An example value: read your own sensor here
    data["simulated"] = true;
    String output;
    serializeJson(data, output);
    Serial.println(output);
  }
}
