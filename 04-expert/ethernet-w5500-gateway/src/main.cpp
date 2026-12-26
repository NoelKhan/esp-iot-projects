#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>

// An Ethernet client: it fetches a web page every 10 seconds and prints it. It does not pass data between networks

// W5500 Pins (Standard for many ESP32 shields)
const int ETHERNET_CS_PIN = 5;
const int ETHERNET_RESET_PIN = -1; // Not used often

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 1, 100);

const unsigned long ANSWER_TIMEOUT = 10000;  // ms without data until the transfer is given up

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
    
    unsigned long lastData = millis();
    while(client.connected() || client.available()) {
      if(client.available()) {
        lastData = millis();
        char c = client.read();
        Serial.print(c);
      } else if (millis() - lastData > ANSWER_TIMEOUT) {
        Serial.println("\nNo data for 10 seconds, giving up. Is the cable connected?");
        break;
      } else {
        delay(1);
      }
    }
    client.stop();
    Serial.println("\nDisconnected");
  } else {
    Serial.println("Connection failed");
  }
  delay(10000);
}
