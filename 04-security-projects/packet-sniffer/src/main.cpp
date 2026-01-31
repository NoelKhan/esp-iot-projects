/**
 * WiFi Packet Sniffer (Educational)
 * Captures and displays 802.11 packets
 * Shows probe requests, beacons, and data frames
 * 
 * FOR EDUCATIONAL PURPOSES ONLY
 */

#include <Arduino.h>

#ifdef ESP32
  #include "esp_wifi.h"
  #include "esp_wifi_types.h"
  #include "esp_system.h"
  #include "esp_event.h"
  #include "nvs_flash.h"
#elif defined(ESP8266)
  extern "C" {
    #include "user_interface.h"
  }
#endif

// ============ PACKET STRUCTURES ============
typedef struct {
  unsigned frame_ctrl:16;
  unsigned duration_id:16;
  uint8_t addr1[6];
  uint8_t addr2[6];
  uint8_t addr3[6];
  unsigned sequence_ctrl:16;
  uint8_t addr4[6];
} wifi_ieee80211_mac_hdr_t;

typedef struct {
  wifi_ieee80211_mac_hdr_t hdr;
  uint8_t payload[0];
} wifi_ieee80211_packet_t;

// ============ GLOBALS ============
int currentChannel = 1;
bool channelHopping = true;
unsigned long lastChannelChange = 0;
const int CHANNEL_CHANGE_INTERVAL = 500;  // ms

// Statistics
struct Stats {
  unsigned long beacons;
  unsigned long probeReq;
  unsigned long probeResp;
  unsigned long data;
  unsigned long deauth;
  unsigned long other;
  unsigned long total;
} stats = {0};

// Filter settings
bool showBeacons = false;
bool showProbes = true;
bool showData = false;
bool showDeauth = true;

// ============ HELPERS ============
void printMAC(uint8_t* mac) {
  for (int i = 0; i < 6; i++) {
    if (mac[i] < 0x10) Serial.print("0");
    Serial.print(mac[i], HEX);
    if (i < 5) Serial.print(":");
  }
}

String getMACString(uint8_t* mac) {
  String result = "";
  for (int i = 0; i < 6; i++) {
    if (mac[i] < 0x10) result += "0";
    result += String(mac[i], HEX);
    if (i < 5) result += ":";
  }
  result.toUpperCase();
  return result;
}

String getVendor(uint8_t* mac) {
  // Common OUI prefixes
  uint32_t oui = (mac[0] << 16) | (mac[1] << 8) | mac[2];
  
  switch(oui) {
    case 0x001A2B: return "Cisco";
    case 0x001D73: return "Cisco";
    case 0xF0B429: return "Apple";
    case 0x28CFDA: return "Apple";
    case 0xAC220B: return "Apple";
    case 0x001E7D: return "Samsung";
    case 0x94B86D: return "Samsung";
    case 0xDCA904: return "Apple";
    case 0x60F262: return "Intel";
    case 0x48D705: return "Google";
    case 0x00155D: return "Microsoft";
    case 0xB827EB: return "RaspberryPi";
    case 0xDC4F22: return "RaspberryPi";
    case 0x7CDFA1: return "Amazon";
    case 0x40F520: return "Amazon";
    case 0x84D470: return "Sony";
    case 0x2462CE: return "Espressif";
    case 0x30AEA4: return "Espressif";
    default: return "";
  }
}

// ============ PACKET CALLBACK ============
#ifdef ESP32
void snifferCallback(void* buf, wifi_promiscuous_pkt_type_t type) {
  wifi_promiscuous_pkt_t* pkt = (wifi_promiscuous_pkt_t*)buf;
  wifi_ieee80211_packet_t* ipkt = (wifi_ieee80211_packet_t*)pkt->payload;
  wifi_ieee80211_mac_hdr_t* hdr = &ipkt->hdr;
#elif defined(ESP8266)
void snifferCallback(uint8_t* buf, uint16_t len) {
  wifi_ieee80211_packet_t* ipkt = (wifi_ieee80211_packet_t*)buf;
  wifi_ieee80211_mac_hdr_t* hdr = &ipkt->hdr;
#endif

  stats.total++;
  
  // Frame type and subtype
  int type_frame = (hdr->frame_ctrl & 0x000C) >> 2;
  int subtype = (hdr->frame_ctrl & 0x00F0) >> 4;
  
  // Management frame (type 0)
  if (type_frame == 0) {
    switch(subtype) {
      case 0x00: // Association Request
        break;
      case 0x04: // Probe Request
        stats.probeReq++;
        if (showProbes) {
          Serial.print("📡 PROBE REQ  Ch");
          Serial.print(currentChannel);
          Serial.print("  ");
          printMAC(hdr->addr2);
          String vendor = getVendor(hdr->addr2);
          if (vendor.length() > 0) {
            Serial.print(" (" + vendor + ")");
          }
          
          // Extract SSID
          if (ipkt->payload[0] == 0x00) {  // SSID element
            int ssidLen = ipkt->payload[1];
            if (ssidLen > 0 && ssidLen < 33) {
              Serial.print(" -> \"");
              for (int i = 0; i < ssidLen; i++) {
                Serial.print((char)ipkt->payload[2 + i]);
              }
              Serial.print("\"");
            } else {
              Serial.print(" -> <broadcast>");
            }
          }
          Serial.println();
        }
        break;
      case 0x05: // Probe Response
        stats.probeResp++;
        break;
      case 0x08: // Beacon
        stats.beacons++;
        if (showBeacons) {
          Serial.print("📶 BEACON    Ch");
          Serial.print(currentChannel);
          Serial.print("  ");
          printMAC(hdr->addr2);
          // Extract SSID from beacon
          int offset = 12;  // Skip timestamp and beacon interval
          if (ipkt->payload[offset] == 0x00) {
            int ssidLen = ipkt->payload[offset + 1];
            if (ssidLen > 0 && ssidLen < 33) {
              Serial.print("  \"");
              for (int i = 0; i < ssidLen; i++) {
                Serial.print((char)ipkt->payload[offset + 2 + i]);
              }
              Serial.print("\"");
            }
          }
          Serial.println();
        }
        break;
      case 0x0C: // Deauthentication
        stats.deauth++;
        if (showDeauth) {
          Serial.print("⚠️ DEAUTH    Ch");
          Serial.print(currentChannel);
          Serial.print("  ");
          printMAC(hdr->addr2);
          Serial.print(" -> ");
          printMAC(hdr->addr1);
          // Reason code
          uint16_t reason = ipkt->payload[0] | (ipkt->payload[1] << 8);
          Serial.printf(" (reason: %d)", reason);
          Serial.println();
        }
        break;
      default:
        stats.other++;
        break;
    }
  }
  // Data frame (type 2)
  else if (type_frame == 2) {
    stats.data++;
    if (showData) {
      Serial.print("📦 DATA      Ch");
      Serial.print(currentChannel);
      Serial.print("  ");
      printMAC(hdr->addr2);
      Serial.print(" -> ");
      printMAC(hdr->addr1);
      Serial.println();
    }
  }
  else {
    stats.other++;
  }
}

// ============ SNIFFER CONTROL ============
void setChannel(int channel) {
  currentChannel = channel;
  #ifdef ESP32
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
  #elif defined(ESP8266)
    wifi_set_channel(channel);
  #endif
}

void startSniffer() {
  #ifdef ESP32
    nvs_flash_init();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_wifi_set_mode(WIFI_MODE_NULL);
    esp_wifi_start();
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_promiscuous_rx_cb(snifferCallback);
  #elif defined(ESP8266)
    wifi_set_opmode(STATION_MODE);
    wifi_promiscuous_enable(0);
    wifi_set_promiscuous_rx_cb(snifferCallback);
    wifi_promiscuous_enable(1);
  #endif
  
  setChannel(1);
  Serial.println("✅ Sniffer started");
}

void printStats() {
  Serial.println("\n📊 Packet Statistics:");
  Serial.printf("   Total:       %lu\n", stats.total);
  Serial.printf("   Beacons:     %lu\n", stats.beacons);
  Serial.printf("   Probe Req:   %lu\n", stats.probeReq);
  Serial.printf("   Probe Resp:  %lu\n", stats.probeResp);
  Serial.printf("   Data:        %lu\n", stats.data);
  Serial.printf("   Deauth:      %lu\n", stats.deauth);
  Serial.printf("   Other:       %lu\n", stats.other);
  Serial.println();
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n📡 WiFi Packet Sniffer (Educational)");
  Serial.println("=====================================\n");
  
  startSniffer();
  
  Serial.println("\n📋 Commands:");
  Serial.println("   ch N     - Set channel (1-14)");
  Serial.println("   hop      - Toggle channel hopping");
  Serial.println("   beacon   - Toggle beacon display");
  Serial.println("   probe    - Toggle probe display");
  Serial.println("   data     - Toggle data display");
  Serial.println("   deauth   - Toggle deauth display");
  Serial.println("   stats    - Show statistics");
  Serial.println("   clear    - Clear statistics\n");
}

// ============ LOOP ============
void loop() {
  // Channel hopping
  if (channelHopping && (millis() - lastChannelChange > CHANNEL_CHANGE_INTERVAL)) {
    lastChannelChange = millis();
    currentChannel++;
    if (currentChannel > 13) currentChannel = 1;
    setChannel(currentChannel);
  }
  
  // Handle Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd.startsWith("ch ")) {
      int ch = cmd.substring(3).toInt();
      if (ch >= 1 && ch <= 14) {
        channelHopping = false;
        setChannel(ch);
        Serial.printf("📻 Channel set to %d\n", ch);
      }
    }
    else if (cmd == "hop") {
      channelHopping = !channelHopping;
      Serial.println(channelHopping ? "🔄 Channel hopping ON" : "🔄 Channel hopping OFF");
    }
    else if (cmd == "beacon") {
      showBeacons = !showBeacons;
      Serial.println(showBeacons ? "📶 Beacons ON" : "📶 Beacons OFF");
    }
    else if (cmd == "probe") {
      showProbes = !showProbes;
      Serial.println(showProbes ? "📡 Probes ON" : "📡 Probes OFF");
    }
    else if (cmd == "data") {
      showData = !showData;
      Serial.println(showData ? "📦 Data ON" : "📦 Data OFF");
    }
    else if (cmd == "deauth") {
      showDeauth = !showDeauth;
      Serial.println(showDeauth ? "⚠️ Deauth ON" : "⚠️ Deauth OFF");
    }
    else if (cmd == "stats") {
      printStats();
    }
    else if (cmd == "clear") {
      memset(&stats, 0, sizeof(stats));
      Serial.println("🗑️ Statistics cleared");
    }
  }
  
  delay(1);
}
