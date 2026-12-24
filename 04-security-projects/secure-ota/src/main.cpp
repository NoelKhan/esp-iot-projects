/**
 * Secure OTA (Over-The-Air) Update System
 * Installs only firmware that you signed, that is newer, and that came from your server.
 * Goes back to the old firmware if the new one does not work.
 * ESP32 and ESP32-S3 only
 */

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <mbedtls/base64.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>

// ============ CONFIGURATION ============
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Firmware version. Raise it for every release: three numbers with dots
#define FIRMWARE_VERSION "1.0.0"

// Written by make-update.sh
const char* VERSION_URL = "https://your-server.com/firmware/version.json";

// Certificate of the authority that signed your server's certificate. Nothing is downloaded without it.
const char* ROOT_CA = R"rawliteral(
-----BEGIN CERTIFICATE-----
... your server's CA certificate ...
-----END CERTIFICATE-----
)rawliteral";

// Public half of the key you sign updates with (see README). Nothing is installed without it.
const char* PUBLIC_KEY = R"rawliteral(-----BEGIN PUBLIC KEY-----
... your public key ...
-----END PUBLIC KEY-----
)rawliteral";

const unsigned long WIFI_TIMEOUT_MS = 60000;
const int MAX_TRIES = 3;  // Times to install a version that does not stay, for example because it crashes
const unsigned long STALL_TIMEOUT_MS = 15000;  // A download without new data for this long is given up

// ============ GLOBALS ============
Preferences prefs;

struct UpdateInfo {
  String version;
  String url;
  String sha256;
  size_t size = 0;
};

// ============ CHECKS ============
bool parseVersion(const String& text, unsigned parts[3]) {
  int used = 0;
  return sscanf(text.c_str(), "%5u.%5u.%5u%n", &parts[0], &parts[1], &parts[2], &used) == 3
      && used == (int)text.length();
}

bool isNewer(const String& candidate, const String& current) {
  unsigned a[3], b[3];
  if (!parseVersion(candidate, a) || !parseVersion(current, b)) return false;
  for (int i = 0; i < 3; i++) {
    if (a[i] != b[i]) return a[i] > b[i];
  }
  return false;
}

// Checks an ECDSA signature over the text with PUBLIC_KEY
bool signatureOk(const String& text, const String& signatureBase64) {
  uint8_t signature[128];
  size_t signatureLen = 0;
  if (signatureBase64.length() == 0 ||
      mbedtls_base64_decode(signature, sizeof(signature), &signatureLen,
                            (const uint8_t*)signatureBase64.c_str(), signatureBase64.length()) != 0) {
    return false;
  }
  
  uint8_t hash[32];
  if (mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
                 (const uint8_t*)text.c_str(), text.length(), hash) != 0) {
    return false;
  }
  
  mbedtls_pk_context key;
  mbedtls_pk_init(&key);
  bool ok = mbedtls_pk_parse_public_key(&key, (const uint8_t*)PUBLIC_KEY, strlen(PUBLIC_KEY) + 1) == 0
         && mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, hash, sizeof(hash), signature, signatureLen) == 0;
  mbedtls_pk_free(&key);
  return ok;
}

// How often this version was installed already. If it is still offered, it did not stay.
int triesOf(const String& version) {
  return prefs.getString("tried", "") == version ? prefs.getInt("tries", 0) : 0;
}

// Returns false if it could not be saved
bool saveTry(const String& version) {
  int tries = triesOf(version) + 1;
  prefs.remove("tried");  // So a power cut in between cannot count this try for another version
  return prefs.putInt("tries", tries) > 0 && prefs.putString("tried", version) > 0;
}

// ============ VERSION CHECK ============
// Returns true if there is an update that may be installed
bool checkForUpdate(UpdateInfo& info) {
  Serial.println("\nChecking for firmware updates...");
  
  HTTPClient http;
  http.begin(VERSION_URL, ROOT_CA);
  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("Version check failed: %d\n", httpCode);
    http.end();
    return false;
  }
  String payload = http.getString();
  http.end();
  
  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("Version file is not valid JSON");
    return false;
  }
  info.version = doc["version"] | "";
  info.url = doc["url"] | "";
  info.sha256 = doc["sha256"] | "";
  info.size = doc["size"] | 0;
  String signature = doc["signature"] | "";
  
  // The signature covers the version too, so old firmware cannot be offered under a new number
  String signedText = "secure-ota-v1\n" + info.version + "\n" + String((unsigned)info.size) + "\n" + info.sha256 + "\n";
  if (!signatureOk(signedText, signature)) {
    Serial.println("❌ Refused: the version file is not signed with your key");
    return false;
  }
  if (!info.url.startsWith("https://")) {
    Serial.println("❌ Refused: the firmware address must start with https://");
    return false;
  }
  
  Serial.printf("Current version: %s\n", FIRMWARE_VERSION);
  Serial.printf("Latest version:  %s\n", info.version.c_str());
  if (!isNewer(info.version, FIRMWARE_VERSION)) {
    Serial.println("No newer firmware.");
    return false;
  }
  if (triesOf(info.version) >= MAX_TRIES) {
    Serial.printf("Skipped: this version was installed %d times and did not stay. Release a higher one.\n", MAX_TRIES);
    return false;
  }
  Serial.println("Update available!");
  return true;
}

// ============ PERFORM UPDATE ============
String toHex(const uint8_t* bytes, size_t len) {
  String text;
  char part[3];
  for (size_t i = 0; i < len; i++) {
    snprintf(part, sizeof(part), "%02x", bytes[i]);
    text += part;
  }
  return text;
}

// Writes the download to the free partition. Returns true if all of it arrived and it is the signed file.
bool downloadFirmware(HTTPClient& http, const UpdateInfo& info) {
  WiFiClient* stream = http.getStreamPtr();
  uint8_t buffer[1024];
  size_t written = 0;
  int lastPercent = -1;
  unsigned long lastData = millis();
  
  mbedtls_md_context_t sha;
  mbedtls_md_init(&sha);
  bool ok = mbedtls_md_setup(&sha, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0) == 0
         && mbedtls_md_starts(&sha) == 0;
  
  while (ok && written < info.size) {
    int available = stream->available();
    if (available <= 0) {
      if (!http.connected() || millis() - lastData > STALL_TIMEOUT_MS) {
        Serial.println("\nDownload incomplete!");
        ok = false;
      }
      delay(1);
      continue;
    }
    lastData = millis();
    
    size_t toRead = min(min((size_t)available, sizeof(buffer)), info.size - written);
    size_t len = stream->readBytes(buffer, toRead);
    if (Update.write(buffer, len) != len) {
      Serial.println("\nWrite error!");
      ok = false;
    }
    mbedtls_md_update(&sha, buffer, len);
    written += len;
    
    int percent = (uint64_t)written * 100 / info.size;
    if (percent != lastPercent) {
      lastPercent = percent;
      Serial.printf("\rProgress: %d%%", percent);
    }
  }
  Serial.println();
  
  uint8_t hash[32] = {0};
  mbedtls_md_finish(&sha, hash);
  mbedtls_md_free(&sha);
  if (ok && toHex(hash, sizeof(hash)) != info.sha256) {
    Serial.println("❌ Refused: this is not the firmware that was signed");
    ok = false;
  }
  return ok;
}

void performOTAUpdate(const UpdateInfo& info) {
  Serial.printf("\nDownloading firmware from: %s\n", info.url.c_str());
  
  HTTPClient http;
  http.begin(info.url, ROOT_CA);
  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK || http.getSize() != (int)info.size) {
    Serial.printf("Download failed: code %d, %d bytes\n", httpCode, http.getSize());
    http.end();
    return;
  }
  
  // Check if there's enough space
  if (!Update.begin(info.size)) {
    Serial.println("Not enough space for update!");
    http.end();
    return;
  }
  
  bool ok = downloadFirmware(http, info);
  http.end();
  if (!ok) {
    Update.abort();
    return;
  }
  
  // Counted first, so a version that has to be rolled back is not installed again and again
  if (!saveTry(info.version)) {
    Serial.println("Could not save the version, update given up");
    Update.abort();
    return;
  }
  if (!Update.end()) {
    Serial.printf("Update error: %s\n", Update.errorString());
    prefs.remove("tried");
    return;
  }
  
  Serial.println("\n✅ OTA Update successful!");
  Serial.println("Rebooting in 3 seconds...");
  delay(3000);
  ESP.restart();
}

// ============ ROLLBACK CHECK ============
// Without this the Arduino core accepts new firmware before setup() runs, and nothing is ever rolled back
extern "C" bool verifyRollbackLater() {
  return true;
}

// On the first start after an update: keep the new firmware only if it passed the test.
// If it crashes before this point, the bootloader goes back to the old one by itself.
void confirmFirmware(bool selfTestPassed) {
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) != ESP_OK) return;
  if (state != ESP_OTA_IMG_PENDING_VERIFY) return;
  
  Serial.println("First start after an update");
  if (selfTestPassed) {
    esp_ota_mark_app_valid_cancel_rollback();
    Serial.println("✅ New firmware works and is kept");
  } else {
    Serial.println("❌ Self-test failed! Going back to the old firmware...");
    esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}

// ============ PARTITION INFO ============
void printPartitionInfo() {
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* boot = esp_ota_get_boot_partition();
  const esp_partition_t* update = esp_ota_get_next_update_partition(NULL);
  
  Serial.println("\n📦 Partition Information:");
  Serial.printf("   Running: %s (offset: 0x%06x, size: %d KB)\n", 
                running->label, running->address, running->size / 1024);
  Serial.printf("   Boot:    %s\n", boot->label);
  Serial.printf("   Next:    %s\n", update->label);
}

// ============ SETUP & LOOP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n🔄 Secure OTA Update System");
  Serial.printf("📌 Firmware Version: %s\n", FIRMWARE_VERSION);
  Serial.printf("📌 Chip: %s\n", ESP.getChipModel());
  
  printPartitionInfo();
  prefs.begin("ota", false);
  
  // Connect WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < WIFI_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  bool connected = WiFi.status() == WL_CONNECTED;
  Serial.println(connected ? "\nConnected! IP: " + WiFi.localIP().toString() : String("\nNo Wi-Fi"));
  
  // Firmware without Wi-Fi could never be updated again. Add your own tests here.
  confirmFirmware(connected);
  if (!connected) return;
  
  // Check for updates
  UpdateInfo info;
  if (checkForUpdate(info)) performOTAUpdate(info);
}

void loop() {
  // Check for updates periodically (every hour)
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 3600000) {
    lastCheck = millis();
    UpdateInfo info;
    if (WiFi.status() == WL_CONNECTED && checkForUpdate(info)) {
      Serial.println("Restart the board to install it.");
    }
  }
  
  // Your main application code here
  
  delay(1000);
}
