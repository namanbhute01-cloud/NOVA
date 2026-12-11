#include "MenuRenderer.h"

#include <math.h>
#include <string.h>

#include "OriginalAssets.h"

namespace nw {
namespace {

const char* const kMainItems[] = {"SETTINGS", "STOPWATCH", "GAMES", "ALARMS",
                                  "CONNECT",  "APPS",      "EXIT"};
const char* const kAppItems[] = {"STOPWATCH", "CALCULATOR", "TORCH"};
const char* const kGameItems[] = {"BREAKOUT", "CAR DODGE"};
const char* const kSettingItems[] = {"TIME & DATE", "SLEEP", "DIAGNOSTICS", "DISPLAY",
                                     "BACK"};
const char* const kDisplayItems[] = {"BRIGHTNESS", "INVERT", "FPS", "BACK"};

uint8_t iconMenuCount(Screen screen) {
  switch (screen) {
    case Screen::MENU:
      return 7;
    case Screen::APPS:
      return 3;
    case Screen::SETTINGS:
      return 5;
    case Screen::DISPSET:
      return 4;
    default:
      return 0;
  }
}

void drawSelectBars(Graphics& gfx) {
  gfx.originalBitmap(46, 14, OriginalAssets::selectTop(), 36, 8);
  gfx.originalBitmap(46, 42, OriginalAssets::selectBottom(), 36, 8);
}

int carouselStep(int distance) {
  if (!distance) {
    return 0;
  }
  int step = ((abs(distance) / 6 + 1) * 3 + 1) / 2;
  if (step > 15) {
    step = 15;
  }
  return distance > 0 ? step : -step;
}

}  // namespace

void MenuRenderer::beginIntro(Screen screen, uint8_t cursor) {
  introScreen_ = screen;
  introStart_ = millis();
  if (screen == Screen::MENU) {
    mainCarouselX_ = 64 - 48 * cursor;
  } else if (screen == Screen::APPS) {
    appsCarouselX_ = 64 - 48 * cursor;
  } else if (screen == Screen::SETTINGS) {
    settingsCarouselX_ = 64 - 48 * cursor;
  } else if (screen == Screen::DISPSET) {
    displayCarouselX_ = 64 - 48 * cursor;
  }
}

uint16_t MenuRenderer::introDuration(Screen screen) const {
  const uint8_t count = iconMenuCount(screen);
  if (!count) {
    return 0;
  }
  return static_cast<uint16_t>((80 + (count - 1) * 48) * 1000UL / 360UL);
}

bool MenuRenderer::introActive(Screen screen) const {
  const uint16_t duration = introDuration(screen);
  return duration && introScreen_ == screen && introStart_ &&
         millis() - introStart_ < duration;
}

int MenuRenderer::iconIntroX(uint8_t index, uint8_t count) const {
  const uint32_t age = millis() - introStart_;
  const uint16_t duration = introDuration(introScreen_);
  float t = duration ? min(1.0f, static_cast<float>(age) / duration) : 1.0f;
  const int rank = count - 1 - index;
  const int travel = 80 + (count - 1) * 48;
  return -32 - rank * 48 + lroundf(t * travel);
}

int MenuRenderer::curvedIconY(int iconX) const {
  const float distance = min(48, abs((iconX + 16) - 64));
  constexpr float kRadius = 132.5f;
  const int lift =
      lroundf(kRadius - sqrtf(kRadius * kRadius - distance * distance));
  return 16 - lift;
}

void MenuRenderer::drawAppsGridIcon(Graphics& gfx, int x, int y) const {
  for (int row = 0; row < 2; row++) {
    for (int col = 0; col < 2; col++) {
      const int xx = x + 3 + col * 15;
      const int yy = y + 3 + row * 15;
      gfx.rect(xx, yy, 11, 11);
      gfx.rect(xx + 3, yy + 3, 5, 5, true);
    }
  }
}

void MenuRenderer::drawWifiMenuIcon(Graphics& gfx, int x, int y) const {
  const int cx = x + 16;
  const int cy = y + 21;
  gfx.circle(cx, y + 16, 14);
  for (int r = 5; r <= 11; r += 6) {
    for (int angle = 230; angle <= 310; angle += 4) {
      const float q = angle * 3.14159265f / 180.0f;
      gfx.px(cx + lroundf(cosf(q) * r), cy + lroundf(sinf(q) * r));
    }
  }
  gfx.px(cx, cy);
}

void MenuRenderer::drawMain(Graphics& gfx, uint8_t cursor) {
  const uint8_t* icons[7] = {
      OriginalAssets::menuSettings(), OriginalAssets::menuStopwatch(),
      OriginalAssets::menuGames(),    OriginalAssets::menuAlarm(),
      nullptr,                        nullptr,
      OriginalAssets::menuExit()};
  gfx.originalCenter("MAIN MENU", 0);
  drawSelectBars(gfx);

  const int target = 64 - 48 * cursor;
  const int distance = target - mainCarouselX_;
  if (distance) {
    mainCarouselX_ += carouselStep(distance);
  }
  const bool intro = introActive(Screen::MENU);
  int x = mainCarouselX_ - 16;
  for (int i = 0; i < 7; i++, x += 48) {
    if (intro) {
      x = iconIntroX(i, 7);
    }
    if (x > -32 && x < 128) {
      const int y = curvedIconY(x);
      if (i == 4) {
        drawWifiMenuIcon(gfx, x, y);
      } else if (i == 5) {
        drawAppsGridIcon(gfx, x, y);
      } else {
        gfx.originalBitmap(x, y, icons[i], 32, 32);
      }
    }
  }
  gfx.originalCenter(kMainItems[cursor], 56);
}

void MenuRenderer::drawApps(Graphics& gfx, uint8_t cursor) {
  const uint8_t* icons[3] = {OriginalAssets::menuStopwatch(),
                             OriginalAssets::menuCalc(),
                             OriginalAssets::menuTorch()};
  gfx.originalCenter("APPS", 0);
  drawSelectBars(gfx);
  const int target = 64 - 48 * cursor;
  const int distance = target - appsCarouselX_;
  if (distance) {
    appsCarouselX_ += carouselStep(distance);
  }
  const bool intro = introActive(Screen::APPS);
  int x = appsCarouselX_ - 16;
  for (int i = 0; i < 3; i++, x += 48) {
    if (intro) {
      x = iconIntroX(i, 3);
    }
    if (x > -32 && x < 128) {
      gfx.originalBitmap(x, curvedIconY(x), icons[i], 32, 32);
    }
  }
  gfx.originalCenter(kAppItems[cursor], 56);
}

void MenuRenderer::drawSettings(Graphics& gfx, uint8_t cursor) {
  const uint8_t* icons[5] = {
      OriginalAssets::menuTimedate(), OriginalAssets::menuSleep(),
      OriginalAssets::menuDiagnostic(), OriginalAssets::menuDisplay(),
      OriginalAssets::menuExit()};
  gfx.originalCenter("SETTINGS", 0);
  drawSelectBars(gfx);
  const int target = 64 - 48 * cursor;
  const int distance = target - settingsCarouselX_;
  if (distance) {
    settingsCarouselX_ += carouselStep(distance);
  }
  const bool intro = introActive(Screen::SETTINGS);
  int x = settingsCarouselX_ - 16;
  for (int i = 0; i < 5; i++, x += 48) {
    if (intro) {
      x = iconIntroX(i, 5);
    }
    if (x > -32 && x < 128) {
      gfx.originalBitmap(x, curvedIconY(x), icons[i], 32, 32);
    }
  }
  gfx.originalCenter(kSettingItems[cursor], 56);
}

void MenuRenderer::drawDisplay(Graphics& gfx, uint8_t cursor, uint8_t brightness,
                               bool showFps) {
  const uint8_t* icons[4] = {OriginalAssets::brightnessIcon(brightness),
                             OriginalAssets::menuInvert(),
                             OriginalAssets::menuDiagnostic(),
                             OriginalAssets::menuExit()};
  gfx.originalCenter("DISPLAY", 0);
  drawSelectBars(gfx);
  const int target = 64 - 48 * cursor;
  const int distance = target - displayCarouselX_;
  if (distance) {
    displayCarouselX_ += carouselStep(distance);
  }
  const bool intro = introActive(Screen::DISPSET);
  int x = displayCarouselX_ - 16;
  for (int i = 0; i < 4; i++, x += 48) {
    if (intro) {
      x = iconIntroX(i, 4);
    }
    if (x > -32 && x < 128) {
      gfx.originalBitmap(x, curvedIconY(x), icons[i], 32, 32);
    }
  }
  gfx.originalCenter(kDisplayItems[cursor], 56);
  if (cursor == 2) {
    gfx.originalText(showFps ? "YES" : "NO", 55, 33);
  }
}

void MenuRenderer::drawStringList(Graphics& gfx, const char* title,
                                  const char* const* items, uint8_t count,
                                  uint8_t cursor) {
  gfx.originalCenter(title, 0);
  const uint8_t scroll = (cursor / 6) * 6;
  for (uint8_t row = 0; row < 6; row++) {
    const uint8_t idx = scroll + row;
    if (idx >= count) {
      break;
    }
    const uint8_t y = 8 + row * 8;
    if (idx == cursor) {
      gfx.originalText(">", 0, y);
    }
    gfx.originalText(items[idx], 7, y);
  }
}

}  // namespace nw
