/*
 * Original NWatch apps and games: stopwatch, calculator, OLED torch/strobe,
 * Breakout and Car Dodge. No buzzer or external LED is assumed.
 */
#pragma once

#include <Arduino.h>

#include "AppState.h"
#include "ClockManager.h"
#include "Graphics.h"

namespace nw {

class Apps {
 public:
  void begin();
  // Returns true when the screen should remain active, false when the caller
  // should perform a normal goBack(). BACK/LONG_BACK are handled by the UI.
  void handle(Screen screen, NavCommand command);
  void update(Screen screen);

  void drawStopwatch(Graphics& gfx, const ClockTime& time);
  void drawCalculator(Graphics& gfx);
  void drawTorch(Graphics& gfx);
  void drawBreakout(Graphics& gfx);
  void drawCarDodge(Graphics& gfx);

  void prepareTorch();
  void resetBreakout();
  void resetCarDodge();

  bool stopwatchRunning() const { return swRun_; }
  uint32_t stopwatchElapsedMs() const;
  bool setStopwatchAction(const char* action);  // start/stop/reset/toggle
  int32_t calculatorValue() const { return calcValue_; }
  uint8_t calculatorStep() const { return calcStep_; }
  uint16_t carScore() const { return carScore_; }
  uint8_t breakoutBricks() const { return bricks_; }

 private:
  static constexpr uint32_t kMaxStopwatchMs = 359999999UL;

  int32_t calcValue_ = 0;
  uint8_t calcStep_ = 0;

  uint16_t torchStrobe_ = 0;
  uint32_t torchLast_ = 0;
  bool torchOn_ = true;

  bool swRun_ = false;
  uint32_t swStart_ = 0;
  uint32_t swAccum_ = 0;

  int16_t ballX_ = 64;
  int16_t ballY_ = 36;
  int8_t ballDX_ = 1;
  int8_t ballDY_ = -1;
  int16_t paddle_ = 54;
  uint8_t bricks_ = 0xFF;

  int16_t carX_ = 60;
  int16_t enemyX_ = 20;
  int16_t enemyY_ = 12;
  uint16_t carScore_ = 0;
};

}  // namespace nw
