#define BLYNK_TEMPLATE_ID "TMPLxxxxxx"
#define BLYNK_TEMPLATE_NAME "Device"
#define BLYNK_AUTH_TOKEN "YourAuthToken"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "YourNetworkName";
char pass[] = "YourPassword";

// Virtual Pin V1 for LED
// Virtual Pin V5 for Uptime

void setup() {
  Serial.begin(115200);
  Blynk.begin(auth, ssid, pass);
}

void loop() {
  Blynk.run();
  
  static unsigned long lastMillis = 0;
  if(millis() - lastMillis > 1000) {
      lastMillis = millis();
      Blynk.virtualWrite(V5, millis() / 1000);
  }
}

BLYNK_WRITE(V1) {
  int pinValue = param.asInt(); 
  Serial.print("V1 Slider value is: ");
  Serial.println(pinValue);
}
