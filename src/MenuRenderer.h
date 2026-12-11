/*
 * Original icon carousel and list renderers from NWatch 6.7.2.
 *
 * The CONNECT entry keeps its place in the source menu order, but its Bluetooth
 * icon is deliberately replaced by a Wi-Fi icon because ESP8266 has no BLE
 * radio. The surrounding carousel, select bars and labels are unchanged.
 */
#pragma once

#include <Arduino.h>

#include "AppState.h"
#include "Graphics.h"

namespace nw {

class MenuRenderer {
 public:
  void beginIntro(Screen screen, uint8_t cursor);
  bool introActive(Screen screen) const;
  uint16_t introDuration(Screen screen) const;

  void drawMain(Graphics& gfx, uint8_t cursor);
  void drawApps(Graphics& gfx, uint8_t cursor);
  void drawSettings(Graphics& gfx, uint8_t cursor);
  void drawDisplay(Graphics& gfx, uint8_t cursor, uint8_t brightness, bool showFps);
  void drawStringList(Graphics& gfx, const char* title, const char* const* items,
                      uint8_t count, uint8_t cursor);

 private:
  int iconIntroX(uint8_t index, uint8_t count) const;
  int curvedIconY(int iconX) const;
  void drawWifiMenuIcon(Graphics& gfx, int x, int y) const;
  void drawAppsGridIcon(Graphics& gfx, int x, int y) const;

  uint32_t introStart_ = 0;
  Screen introScreen_ = Screen::WATCH;
  int mainCarouselX_ = 64;
  int appsCarouselX_ = 64;
  int settingsCarouselX_ = 64;
  int displayCarouselX_ = 64;
};

}  // namespace nw
