#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>

// Home Assistant Webhook Integration
// Send sensor data directly to HA API

const char* ssid = "WIFI";
const char* password = "PASS";

const char* ha_url = "http://homeassistant.local:8123/api/webhook/esp32-sensor-1";

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while(WiFi.status() != WL_CONNECTED) delay(500);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(ha_url);
      http.addHeader("Content-Type", "application/json");
      
      String json = "{\"temperature\": 25.5, \"humidity\": 60}";
      
      int httpResponseCode = http.POST(json);
      Serial.print("HA Response: "); Serial.println(httpResponseCode);
      
      http.end();
  }
  delay(60000); // Every minute
}
