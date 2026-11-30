#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>

// W5500 Pins (Standard for many ESP32 shields)
const int ETHERNET_CS_PIN = 5;
const int ETHERNET_RESET_PIN = -1; // Not used often

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 1, 100);

EthernetClient client;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Ethernet.init(ETHERNET_CS_PIN);

  Serial.println("Initializing Ethernet...");
  if (Ethernet.begin(mac) == 0) {
    Serial.println("Failed to configure Ethernet using DHCP");
    Ethernet.begin(mac, ip);
  }
  
  Serial.print("Assigned IP: ");
  Serial.println(Ethernet.localIP());
}

void loop() {
  // Standard web client example
  if (client.connect("google.com", 80)) {
    Serial.println("Connected to Google");
    client.println("GET / HTTP/1.1");
    client.println("Host: google.com");
    client.println("Connection: close");
    client.println();
    
    while(client.connected()) {
      if(client.available()) {
        char c = client.read();
        Serial.print(c);
      }
    }
    client.stop();
    Serial.println("\nDisconnected");
  } else {
    Serial.println("Connection failed");
  }
  delay(10000);
}
