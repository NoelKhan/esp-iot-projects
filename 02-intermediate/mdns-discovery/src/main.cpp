/**
 * mDNS Device Discovery
 * Access device as esp32.local instead of IP
 * Bonjour/Zeroconf service discovery
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* hostname = "esp32";  // Access as esp32.local

WebServer server(80);

void handleRoot() {
  String html = "<h1>mDNS Working!</h1>";
  html += "<p>Access this page at: <strong>http://" + String(hostname) + ".local</strong></p>";
  html += "<p>Or IP: " + WiFi.localIP().toString() + "</p>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n🔍 mDNS Discovery\n");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  // Start mDNS
  if (MDNS.begin(hostname)) {
    Serial.println("✅ mDNS started: http://" + String(hostname) + ".local");
  } else {
    Serial.println("❌ mDNS failed!");
  }
  
  // Add service
  MDNS.addService("http", "tcp", 80);
  
  server.on("/", handleRoot);
  server.begin();
  
  Serial.println("📱 Ready!");
}

void loop() {
  server.handleClient();
  delay(10);
}

/*
 * ACCESS DEVICE:
 * - http://esp32.local (instead of 192.168.x.x)
 * - Works on Mac, Linux, Windows (with Bonjour)
 * 
 * SERVICES:
 * - HTTP: "_http._tcp"
 * - MQTT: "_mqtt._tcp"
 * - FTP: "_ftp._tcp"
 * 
 * DISCOVERY:
 * - iOS: Bonjour Browser app
 * - Mac: dns-sd -B _http._tcp
 * - Linux: avahi-browse -a
 */
