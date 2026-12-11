/*
 * The eleven original NWatch watch faces, in the upstream order:
 * NORMAL, SCAN, ANALOG, PIXEL, MINIMAL, DATA, RAIN, MATRIX, CLOCK, BIGTIME, CUBE.
 */
#pragma once

#include <Arduino.h>

#include "AppConfig.h"
#include "AppState.h"
#include "ClockManager.h"
#include "Graphics.h"

namespace nw {

struct WatchStatus {
  bool apActive = true;
  bool staConfigured = false;
  bool staConnected = false;
  bool rtcPresent = false;
};

class WatchFaces {
 public:
  void setFace(uint8_t index);
  void requestSelector(int8_t direction, const uint8_t* previousFrame);
  void draw(Graphics& gfx, const ClockTime& time, const Settings& settings,
            const Runtime& runtime, const WatchStatus& status);

  uint8_t face() const { return face_; }
  bool selectorActive() const { return selectorStart_ != 0; }
  void resetAnimationState();

 private:
  void drawOriginalWatch(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s,
                         const ClockTime& time, const Runtime& runtime,
                         const Settings& settings, const WatchStatus& status);
  void drawScanFace(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s);
  void drawPixelFace(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s);
  void drawMatrixFace(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s);
  void drawNumberedAnalog(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s);
  void drawBigPixelTime(Graphics& gfx, uint8_t h, uint8_t m);
  void drawCubeFace(Graphics& gfx, uint8_t h, uint8_t m);
  void drawFaceSelector(Graphics& gfx);
  void drawMidTime(Graphics& gfx, uint8_t h, uint8_t m, int y);
  void drawTickerDigit(Graphics& gfx, int x, int y, const uint8_t* base, int w,
                       int h, uint8_t now, uint8_t previous, bool moving);
  void drawSleepCountdown(Graphics& gfx, int x, int y, const Runtime& runtime,
                          const Settings& settings);

  uint8_t face_ = 0;
  uint8_t rollPrevious_[6] = {1, 2, 0, 0, 0, 0};
  uint8_t rollNow_[6] = {1, 2, 0, 0, 0, 0};
  uint8_t rollY_ = 0;
  uint8_t lastRollSecond_ = 255;
  uint8_t lastScanMinute_ = 255;
  uint32_t scanAnimationStart_ = 0;
  uint32_t selectorStart_ = 0;
  uint32_t triangleSpinStart_ = 0;
  uint32_t selectorDuration_ = 900;
  int8_t selectorDirection_ = 1;
  uint8_t oldFrame_[FRAMEBUFFER_BYTES] = {0};
  uint8_t newFrame_[FRAMEBUFFER_BYTES] = {0};
};

}  // namespace nw
