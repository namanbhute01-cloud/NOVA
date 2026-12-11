#include "WiFiManager.h"

#include <string.h>

#include "AppConfig.h"

namespace nw {

bool WiFiManager::begin(const Settings& settings) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoConnect(false);
  WiFi.setAutoReconnect(true);
  // The AP must not be allowed to sleep away web requests.
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.hostname("n-watch");

  const IPAddress apIP(AP_IP_1, AP_IP_2, AP_IP_3, AP_IP_4);
  const IPAddress gateway(AP_IP_1, AP_IP_2, AP_IP_3, AP_IP_4);
  const IPAddress subnet(255, 255, 255, 0);
  if (!WiFi.softAPConfig(apIP, gateway, subnet)) {
    Serial.println("[WIFI] softAPConfig failed");
  }
  const bool ap = WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, false, AP_MAX_CLIENTS);
  Serial.printf("[WIFI] AP %s %s at %s\r\n", AP_SSID, ap ? "up" : "FAILED",
                WiFi.softAPIP().toString().c_str());

  applySta(settings);
  return ap;
}

void WiFiManager::applySta(const Settings& settings) {
  strncpy(ssid_, settings.staSsid, sizeof(ssid_) - 1);
  ssid_[sizeof(ssid_) - 1] = 0;
  strncpy(password_, settings.staPass, sizeof(password_) - 1);
  password_[sizeof(password_) - 1] = 0;
  staConfigured_ = ssid_[0] != 0;

  // Keep AP_STA. Clearing station credentials must never remove the AP.
  WiFi.mode(WIFI_AP_STA);
  if (!staConfigured_) {
    // Erase the remembered station config as well; otherwise the ESP8266
    // auto-reconnect logic can silently rejoin the old network after the user
    // clears the credentials from the dashboard.
    WiFi.disconnect(false, true);
    Serial.println("[WIFI] STA disabled (no home Wi-Fi configured); AP remains up");
    return;
  }

  Serial.printf("[WIFI] STA connecting to \"%s\"\r\n", ssid_);
  WiFi.begin(ssid_, password_);
  lastRetry_ = millis();
}

void WiFiManager::tick() {
  if (!staConfigured_ || staConnected()) {
    return;
  }
  const uint32_t now = millis();
  if (now - lastRetry_ >= WIFI_RETRY_INTERVAL_MS) {
    lastRetry_ = now;
    // Non-blocking retry. The AP and web server continue running throughout.
    Serial.printf("[WIFI] STA retry, status=%s\r\n", staStatusText());
    WiFi.begin(ssid_, password_);
  }
}

bool WiFiManager::apActive() const {
  return (WiFi.getMode() & WIFI_AP) && WiFi.softAPIP() != IPAddress(0, 0, 0, 0);
}

IPAddress WiFiManager::apIP() const { return WiFi.softAPIP(); }

uint8_t WiFiManager::apClients() const { return WiFi.softAPgetStationNum(); }

const char* WiFiManager::staStatusText() const {
  switch (WiFi.status()) {
    case WL_IDLE_STATUS:
      return "IDLE";
    case WL_NO_SSID_AVAIL:
      return "NO_SSID";
    case WL_SCAN_COMPLETED:
      return "SCAN_DONE";
    case WL_CONNECTED:
      return "CONNECTED";
    case WL_CONNECT_FAILED:
      return "CONNECT_FAILED";
    case WL_CONNECTION_LOST:
      return "CONNECTION_LOST";
    case WL_DISCONNECTED:
      return "DISCONNECTED";
    default:
      return "UNKNOWN";
  }
}

}  // namespace nw
