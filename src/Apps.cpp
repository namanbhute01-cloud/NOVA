#include "Apps.h"

#include <stdio.h>
#include <string.h>

#include "OriginalAssets.h"

namespace nw {
namespace {

uint8_t popcount8(uint8_t value) {
  uint8_t count = 0;
  while (value) {
    count += value & 1;
    value >>= 1;
  }
  return count;
}

}  // namespace

void Apps::begin() {
  randomSeed(micros() ^ static_cast<uint32_t>(analogRead(A0)));
  resetBreakout();
  resetCarDodge();
}

void Apps::prepareTorch() {
  torchStrobe_ = 0;
  torchOn_ = true;
  torchLast_ = millis();
}

void Apps::resetBreakout() {
  ballX_ = 64;
  ballY_ = 36;
  ballDX_ = 1;
  ballDY_ = -1;
  paddle_ = 54;
  bricks_ = 0xFF;
}

void Apps::resetCarDodge() {
  carX_ = 60;
  enemyX_ = 20;
  enemyY_ = 12;
  carScore_ = 0;
}

uint32_t Apps::stopwatchElapsedMs() const {
  uint32_t timer = swAccum_ + (swRun_ ? millis() - swStart_ : 0);
  return timer > kMaxStopwatchMs ? kMaxStopwatchMs : timer;
}

bool Apps::setStopwatchAction(const char* action) {
  if (!action) {
    return false;
  }
  if (strcmp(action, "start") == 0) {
    if (!swRun_) {
      swStart_ = millis();
      swRun_ = true;
    }
    return true;
  }
  if (strcmp(action, "stop") == 0) {
    if (swRun_) {
      swAccum_ += millis() - swStart_;
      swRun_ = false;
    }
    return true;
  }
  if (strcmp(action, "reset") == 0) {
    swRun_ = false;
    swAccum_ = 0;
    swStart_ = millis();
    return true;
  }
  if (strcmp(action, "toggle") == 0) {
    if (swRun_) {
      swAccum_ += millis() - swStart_;
      swRun_ = false;
    } else {
      swStart_ = millis();
      swRun_ = true;
    }
    return true;
  }
  return false;
}

void Apps::handle(Screen screen, NavCommand command) {
  switch (screen) {
    case Screen::STOPWATCH:
      if (command == NavCommand::LEFT) {
        swRun_ = false;
        swAccum_ = 0;
      } else if (command == NavCommand::SELECT) {
        if (swRun_) {
          swAccum_ += millis() - swStart_;
          swRun_ = false;
        } else {
          swStart_ = millis();
          swRun_ = true;
        }
      }
      break;
    case Screen::CALC:
      if (command == NavCommand::LEFT) {
        calcValue_ -= 1L << calcStep_;
        if (calcValue_ < -999999) {
          calcValue_ = -999999;
        }
      } else if (command == NavCommand::RIGHT) {
        calcValue_ += 1L << calcStep_;
        if (calcValue_ > 999999) {
          calcValue_ = 999999;
        }
      } else if (command == NavCommand::SELECT) {
        calcStep_ = (calcStep_ + 1) % 7;
      }
      break;
    case Screen::TORCH:
      if (command == NavCommand::SELECT) {
        if (torchStrobe_ < 500) {
          torchStrobe_ += 50 * ((torchStrobe_ / 50) + 1);
        } else {
          torchStrobe_ = 0;
        }
        torchLast_ = millis();
      }
      break;
    case Screen::BREAKOUT:
      if (command == NavCommand::LEFT) {
        paddle_ = max(0, static_cast<int>(paddle_) - 8);
      } else if (command == NavCommand::RIGHT) {
        paddle_ = min(106, static_cast<int>(paddle_) + 8);
      }
      break;
    case Screen::CARDODGE:
      if (command == NavCommand::LEFT) {
        carX_ = max(38, static_cast<int>(carX_) - 12);
      } else if (command == NavCommand::RIGHT) {
        carX_ = min(83, static_cast<int>(carX_) + 12);
      }
      break;
    default:
      break;
  }
}

void Apps::update(Screen screen) {
  if (screen == Screen::BREAKOUT) {
    ballX_ += ballDX_;
    ballY_ += ballDY_;
    if (ballX_ <= 0 || ballX_ >= 126) {
      ballDX_ = -ballDX_;
    }
    if (ballY_ <= 11) {
      ballDY_ = 1;
    }
    if (ballY_ >= 55 && ballX_ >= paddle_ - 1 && ballX_ <= paddle_ + 23) {
      ballDY_ = -1;
    }
    if (ballY_ > 63) {
      ballX_ = 64;
      ballY_ = 36;
    }
    if (ballY_ >= 13 && ballY_ < 21) {
      const int i = ballX_ / 16;
      if (i < 8 && (bricks_ & (1 << i))) {
        bricks_ &= ~(1 << i);
        ballDY_ = 1;
        if (!bricks_) {
          bricks_ = 0xFF;
        }
      }
    }
  } else if (screen == Screen::CARDODGE) {
    enemyY_ += 2;
    if (enemyY_ > 63) {
      enemyY_ = 12;
      enemyX_ = 38 + random(47);
      carScore_++;
    }
    if (enemyY_ > 43 && enemyX_ + 8 > carX_ && enemyX_ < carX_ + 8) {
      carScore_ = 0;
      enemyY_ = 12;
    }
  }
}

void Apps::drawStopwatch(Graphics& gfx, const ClockTime& time) {
  uint32_t timer = stopwatchElapsedMs();
  uint8_t num1, num2, num3;
  const uint32_t secs = timer / 1000;
  if (timer < 3600000UL) {
    num3 = (timer % 1000) / 10;
    num2 = secs % 60;
    num1 = secs / 60;
  } else {
    num3 = secs % 60;
    num2 = (secs / 60) % 60;
    num1 = secs / 3600;
  }
  const uint8_t* mid = OriginalAssets::midFont();
  const uint8_t* small = OriginalAssets::small2Font();
  gfx.originalBitmap(1, 20, mid + (num1 / 10) * 57, 19, 24);
  gfx.originalBitmap(24, 20, mid + (num1 % 10) * 57, 19, 24);
  gfx.originalBitmap(49, 20, OriginalAssets::colon(), 6, 24);
  gfx.originalBitmap(60, 20, mid + (num2 / 10) * 57, 19, 24);
  gfx.originalBitmap(83, 20, mid + (num2 % 10) * 57, 19, 24);
  gfx.originalBitmap(104, 28, small + (num3 / 10) * 22, 11, 16);
  gfx.originalBitmap(116, 28, small + (num3 % 10) * 22, 11, 16);

  char now[8];
  snprintf(now, sizeof(now), "%02u:%02u", time.hour, time.minute);
  gfx.originalCenter(now, 0);
  gfx.originalText(swRun_ ? "RUN" : "STOP", 0, 56);
}

void Apps::drawCalculator(Graphics& gfx) {
  gfx.originalCenter("CALCULATOR", 0);
  char b[20];
  snprintf(b, sizeof(b), "%ld", static_cast<long>(calcValue_));
  gfx.originalCenter(b, 16);
  snprintf(b, sizeof(b), "STEP %u", 1U << calcStep_);
  gfx.originalCenter(b, 28);
  gfx.rect(1, 40, 38, 16);
  gfx.rect(45, 40, 38, 16);
  gfx.rect(89, 40, 38, 16);
  gfx.originalCenter("STEP", 44);
  gfx.originalText("-", 16, 44);
  gfx.originalText("+", 104, 44);
  gfx.originalText("MINUS", 0, 56);
  gfx.originalText("PLUS", 93, 56);
}

void Apps::drawTorch(Graphics& gfx) {
  if (!torchStrobe_) {
    gfx.clear(true);
    torchOn_ = true;
    return;
  }
  const uint32_t now = millis();
  if (now - torchLast_ >= torchStrobe_) {
    torchLast_ = now;
    torchOn_ = !torchOn_;
  }
  gfx.clear(torchOn_);
}

void Apps::drawBreakout(Graphics& gfx) {
  char b[8];
  snprintf(b, sizeof(b), "%u", 8 - popcount8(bricks_));
  gfx.originalText(b, 0, 0);
  static const uint8_t heart[] = {0x06, 0x0F, 0x1F, 0x3E, 0x1F, 0x0F, 0x06};
  gfx.originalBitmap(104, 0, heart, 7, 8);
  gfx.originalBitmap(112, 0, heart, 7, 8);
  gfx.originalBitmap(120, 0, heart, 7, 8);
  for (int i = 0; i < 8; i++) {
    if (bricks_ & (1 << i)) {
      gfx.rect(2 + i * 16, 10, 14, 6, true);
    }
  }
  gfx.rect(paddle_, 60, 22, 3, true);
  gfx.rect(ballX_, ballY_, 2, 2, true);
}

void Apps::drawCarDodge(Graphics& gfx) {
  gfx.line(35, 8, 35, 63);
  gfx.line(92, 8, 92, 63);
  for (int y = 12; y < 64; y += 12) {
    gfx.line(63, y, 63, y + 5);
  }
  gfx.rect(carX_, 51, 8, 11, true);
  gfx.rect(enemyX_, enemyY_, 8, 10, true);
  char b[12];
  snprintf(b, sizeof(b), "%u", carScore_);
  gfx.originalText(b, 0, 0);
  gfx.originalText("CAR", 100, 0);
}

}  // namespace nw
