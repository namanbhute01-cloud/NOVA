/*
 * AP+STA lifecycle. The N-WATCH AP is always kept alive, even when home Wi-Fi
 * is blank, unreachable or disconnected.
 */
#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "AppState.h"

namespace nw {

class WiFiManager {
 public:
  bool begin(const Settings& settings);
  void applySta(const Settings& settings);
  void tick();

  bool apActive() const;
  IPAddress apIP() const;
  uint8_t apClients() const;

  bool staConfigured() const { return staConfigured_; }
  bool staConnected() const { return WiFi.status() == WL_CONNECTED; }
  IPAddress staIP() const { return WiFi.localIP(); }
  int32_t staRssi() const { return WiFi.RSSI(); }
  const char* staStatusText() const;

 private:
  bool staConfigured_ = false;
  uint32_t lastRetry_ = 0;
  char ssid_[33] = {0};
  char password_[65] = {0};
};

}  // namespace nw
