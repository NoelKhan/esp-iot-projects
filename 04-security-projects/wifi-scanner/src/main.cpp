/**
 * WiFi Security Scanner
 * Scans and analyzes nearby WiFi networks
 * Educational purposes only - for understanding WiFi security
 */

#include <Arduino.h>
#include <WiFi.h>
#include "esp_wifi.h"

// ============ ENCRYPTION NAMES ============
const char* getAuthModeName(wifi_auth_mode_t authMode) {
  switch (authMode) {
    case WIFI_AUTH_OPEN: return "OPEN (No Security!)";
    case WIFI_AUTH_WEP: return "WEP (Weak!)";
    case WIFI_AUTH_WPA_PSK: return "WPA-PSK (Outdated)";
    case WIFI_AUTH_WPA2_PSK: return "WPA2-PSK (Good)";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2-PSK (Good)";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Enterprise (Best)";
    case WIFI_AUTH_WPA3_PSK: return "WPA3-PSK (Excellent!)";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3-PSK (Excellent)";
    default: return "Unknown";
  }
}

String getChannelBand(int channel) {
  if (channel >= 1 && channel <= 14) return "2.4 GHz";
  if (channel >= 32 && channel <= 177) return "5 GHz";
  return "Unknown";
}

// ============ SIGNAL QUALITY ============
int getSignalQuality(int rssi) {
  if (rssi >= -50) return 100;
  if (rssi <= -100) return 0;
  return 2 * (rssi + 100);
}

// ============ SCAN NETWORKS ============
void scanNetworks() {
  Serial.println("\n" + String('=', 60));
  Serial.println("         WiFi SECURITY SCANNER");
  Serial.println(String('=', 60));
  
  Serial.println("\nScanning...");
  int networkCount = WiFi.scanNetworks(false, true);  // Include hidden
  
  if (networkCount == 0) {
    Serial.println("No networks found!");
    return;
  }
  
  Serial.printf("\nFound %d networks:\n\n", networkCount);
  
  // Sort by signal strength
  int indices[networkCount];
  for (int i = 0; i < networkCount; i++) {
    indices[i] = i;
  }
  
  // Bubble sort by RSSI
  for (int i = 0; i < networkCount - 1; i++) {
    for (int j = 0; j < networkCount - i - 1; j++) {
      if (WiFi.RSSI(indices[j]) < WiFi.RSSI(indices[j + 1])) {
        int temp = indices[j];
        indices[j] = indices[j + 1];
        indices[j + 1] = temp;
      }
    }
  }
  
  // Security analysis counters
  int openNetworks = 0;
  int wepNetworks = 0;
  int wpaNetworks = 0;
  int wpa2Networks = 0;
  int wpa3Networks = 0;
  int hiddenNetworks = 0;
  
  for (int i = 0; i < networkCount; i++) {
    int idx = indices[i];
    
    String ssid = WiFi.SSID(idx);
    int rssi = WiFi.RSSI(idx);
    int channel = WiFi.channel(idx);
    wifi_auth_mode_t auth = WiFi.encryptionType(idx);
    uint8_t* bssid = WiFi.BSSID(idx);
    
    // Check for hidden SSID
    bool isHidden = (ssid.length() == 0);
    if (isHidden) {
      ssid = "[HIDDEN NETWORK]";
      hiddenNetworks++;
    }
    
    // Count security types
    switch (auth) {
      case WIFI_AUTH_OPEN: openNetworks++; break;
      case WIFI_AUTH_WEP: wepNetworks++; break;
      case WIFI_AUTH_WPA_PSK: wpaNetworks++; break;
      case WIFI_AUTH_WPA2_PSK:
      case WIFI_AUTH_WPA_WPA2_PSK:
      case WIFI_AUTH_WPA2_ENTERPRISE: wpa2Networks++; break;
      case WIFI_AUTH_WPA3_PSK:
      case WIFI_AUTH_WPA2_WPA3_PSK: wpa3Networks++; break;
      default: break;
    }
    
    // Print network info
    Serial.printf("─────────────────────────────────────\n");
    Serial.printf("📶 Network #%d\n", i + 1);
    Serial.printf("   SSID:     %s\n", ssid.c_str());
    Serial.printf("   BSSID:    %02X:%02X:%02X:%02X:%02X:%02X\n",
                  bssid[0], bssid[1], bssid[2], bssid[3], bssid[4], bssid[5]);
    Serial.printf("   Channel:  %d (%s)\n", channel, getChannelBand(channel).c_str());
    Serial.printf("   Signal:   %d dBm (%d%%)\n", rssi, getSignalQuality(rssi));
    Serial.printf("   Security: %s\n", getAuthModeName(auth));
    
    // Security warnings
    if (auth == WIFI_AUTH_OPEN) {
      Serial.println("   ⚠️  WARNING: Open network - No encryption!");
    } else if (auth == WIFI_AUTH_WEP) {
      Serial.println("   ⚠️  WARNING: WEP is easily crackable!");
    } else if (auth == WIFI_AUTH_WPA_PSK) {
      Serial.println("   ⚠️  NOTICE: WPA1 is deprecated, upgrade to WPA2/WPA3");
    }
  }
  
  // Print summary
  Serial.println("\n" + String('=', 60));
  Serial.println("                SECURITY SUMMARY");
  Serial.println(String('=', 60));
  Serial.printf("\n🔴 Open Networks (Insecure):    %d\n", openNetworks);
  Serial.printf("🟠 WEP Networks (Weak):         %d\n", wepNetworks);
  Serial.printf("🟡 WPA Networks (Outdated):     %d\n", wpaNetworks);
  Serial.printf("🟢 WPA2 Networks (Good):        %d\n", wpa2Networks);
  Serial.printf("🔵 WPA3 Networks (Excellent):   %d\n", wpa3Networks);
  Serial.printf("👁️  Hidden Networks:            %d\n", hiddenNetworks);
  
  if (openNetworks > 0 || wepNetworks > 0) {
    Serial.println("\n⚠️  SECURITY ALERT: Vulnerable networks detected in range!");
    Serial.println("   Avoid connecting to open or WEP-protected networks.");
  }
  
  WiFi.scanDelete();
}

// ============ SETUP & LOOP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n🔐 ESP32 WiFi Security Scanner");
  Serial.println("Educational tool for understanding WiFi security\n");
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  scanNetworks();
}

void loop() {
  // Scan every 30 seconds
  delay(30000);
  scanNetworks();
}
