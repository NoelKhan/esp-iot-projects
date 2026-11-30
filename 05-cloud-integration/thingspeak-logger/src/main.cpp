#include <Arduino.h>
#include <WiFi.h>
#include "ThingSpeak.h" 

const char* ssid = "SECRET_SSID";   
const char* password = "SECRET_PASS";   

unsigned long myChannelNumber = 123456;
const char * myWriteAPIKey = "XYZ";

WiFiClient  client;

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  ThingSpeak.begin(client);  
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(ssid);
    while (WiFi.status() != WL_CONNECTED) {
      WiFi.begin(ssid, password); 
      Serial.print(".");
      delay(5000);     
    } 
    Serial.println("\nConnected.");
  }

  // Read data
  int val = random(0, 100);
  
  // Write to ThingSpeak. There are up to 8 fields in a channel view in your ThingSpeak installation.
  // On a free account, update interval must be > 15 seconds
  
  int x = ThingSpeak.writeField(myChannelNumber, 1, val, myWriteAPIKey);
  if(x == 200){
    Serial.println("Channel update successful.");
  }
  else{
    Serial.println("Problem updating channel. HTTP error code " + String(x));
  }
  
  delay(20000); // Wait 20 seconds to post again
}
