#define BLYNK_TEMPLATE_ID "TMPLxxxxxx"
#define BLYNK_TEMPLATE_NAME "Device"
#define BLYNK_AUTH_TOKEN "YourAuthToken"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "YourNetworkName";
char pass[] = "YourPassword";

// Virtual Pin V1 for LED (0 = off, anything else = on)
// Virtual Pin V5 for Uptime
#define LED_PIN 2

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  Blynk.begin(auth, ssid, pass);
}

void loop() {
  Blynk.run();
  
  // Once a minute: every message counts towards the monthly allowance of a free Blynk plan
  static unsigned long lastMillis = 0;
  if(millis() - lastMillis > 60000) {
      lastMillis = millis();
      Blynk.virtualWrite(V5, millis() / 1000);
  }
}

BLYNK_WRITE(V1) {
  int pinValue = param.asInt(); 
  digitalWrite(LED_PIN, pinValue ? HIGH : LOW);
  Serial.print("V1 value is: ");
  Serial.println(pinValue);
}
