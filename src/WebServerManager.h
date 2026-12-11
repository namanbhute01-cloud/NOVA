/*
 * HTTP API and mobile dashboard server.
 *
 * The server is same-origin only. All write routes require the local
 * X-NWATCH-Token header (the N-WATCH AP password), which acts as a small CSRF
 * guard for the prototype. It is not a substitute for a real authentication
 * system; the device must never be exposed to the public internet.
 */
#pragma once

#include <Arduino.h>
#include <ESP8266WebServer.h>

#include "AppConfig.h"

namespace nw {

class ClockManager;
class StorageManager;
class UiController;
class WiFiManager;

struct JsonObject;

class WebServerManager {
 public:
  void begin(UiController& ui, WiFiManager& wifi, StorageManager& storage,
             ClockManager& clock);
  void tick();

 private:
  void handleRoot();
  void handleFavicon();
  void handleNotFound();
  void handleStatus();
  void handleNavigation();
  void handleWatchFace();
  void handleSettings();
  void handleTime();
  void handleAlarm();
  void handleStopwatch();
  void handleWifi();
  void handleOpen();
  void handleWallpaper();

  bool requireMethod(HTTPMethod method);
  bool requireToken();
  void sendMethodNotAllowed(const char* allow);
  void sendJson(int code, const char* body);
  void sendError(int code, const char* message);
  void sendUiState();
  const JsonObject* parseBody();

  UiController* ui_ = nullptr;
  WiFiManager* wifi_ = nullptr;
  StorageManager* storage_ = nullptr;
  ClockManager* clock_ = nullptr;

  ESP8266WebServer server_{80};
  bool wallpaperAvailable_ = false;
  char json_[1800] = {0};
};

}  // namespace nw
