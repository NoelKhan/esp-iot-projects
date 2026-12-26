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
  if (!client.connected() && ETH.localIP() != IPAddress(0,0,0,0)) {
       if (client.connect("ESP32-Eth-Client")) {
           Serial.println("MQTT connected over Ethernet (this example sends no messages)");
       }
  }
  client.loop();
}
