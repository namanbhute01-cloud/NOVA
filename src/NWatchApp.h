/*
 * N-WATCH-ESP8266 application orchestration.
 *
 * Owns one instance of every subsystem, starts them in a safe order and keeps
 * the Arduino loop non-blocking: HTTP, Wi-Fi retries, clock, alarm and display
 * rendering are all serviced from loop().
 */
#pragma once

#include "Apps.h"
#include "ClockManager.h"
#include "DisplayManager.h"
#include "Graphics.h"
#include "InputManager.h"
#include "MenuRenderer.h"
#include "StorageManager.h"
#include "UiController.h"
#include "WatchFaces.h"
#include "WebServerManager.h"
#include "WiFiManager.h"

namespace nw {

class NWatchApp {
 public:
  void begin();
  void loop();

 private:
  void drawBootSplash();
  void renderFrame();
  void reportStatus();

  StorageManager storage_;
  ClockManager clock_;
  WiFiManager wifi_;
  DisplayManager display_;
  Graphics gfx_;
  WatchFaces faces_;
  MenuRenderer menus_;
  Apps apps_;
  UiController ui_;
  InputManager input_;
  WebServerManager web_;

  uint32_t lastRender_ = 0;
  uint32_t lastPhysics_ = 0;
  uint32_t lastReport_ = 0;
  bool started_ = false;
};

}  // namespace nw
