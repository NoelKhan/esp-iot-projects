#include <Arduino.h>
#include <ETH.h>
#include <PubSubClient.h>

// CONNECTION EXAMPLE ONLY: it connects to a public test broker, but sends and receives no messages.
// Add client.publish(), or client.setCallback() and client.subscribe()

WiFiClient ethClient;
PubSubClient client(ethClient);

void WiFiEvent(WiFiEvent_t event) {
    // Same eth event handling as basic server...
    if(event == ARDUINO_EVENT_ETH_GOT_IP) {
        // Connect MQTT
    }
}

void setup() {
  Serial.begin(115200);
  ETH.begin();
  
  client.setServer("broker.hivemq.com", 1883);
}

void loop() {
  static unsigned long lastTry = 0;
  static bool tried = false;
  if (!client.connected() && ETH.localIP() != IPAddress(0,0,0,0) && (!tried || millis() - lastTry > 5000)) {
       tried = true;
       // With the board's own address in the name: the broker disconnects a client when another one uses the same name
       String name = "ESP32-Eth-" + ETH.macAddress();
       name.replace(":", "");
       if (client.connect(name.c_str())) {
           Serial.println("MQTT connected over Ethernet (this example sends no messages)");
       } else {
           Serial.printf("MQTT connection failed (%d), trying again in 5 seconds\n", client.state());
       }
       lastTry = millis();
  }
  client.loop();
}
