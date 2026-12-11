#include "WatchFaces.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "OriginalAssets.h"

namespace nw {
namespace {

uint32_t sleepTimeoutMs(uint8_t sleepMode) {
  static const uint32_t values[] = {5000UL, 10000UL, 20000UL, 300000UL, 600000UL, 0};
  return values[min(sleepMode, static_cast<uint8_t>(5))];
}

// Upstream format: "SLP ON" when sleep is disabled, otherwise "SLP5"/"SLP5M".
void formatSleepCountdown(char* out, size_t capacity, const Runtime& runtime,
                          const Settings& settings) {
  const uint32_t timeout = sleepTimeoutMs(settings.sleepMode);
  if (!timeout) {
    snprintf(out, capacity, "SLP ON");
    return;
  }
  const uint32_t age = millis() - runtime.lastInteraction;
  const uint32_t seconds = age >= timeout ? 0 : (timeout - age + 999) / 1000;
  if (seconds >= 60) {
    snprintf(out, capacity, "SLP%luM",
             static_cast<unsigned long>((seconds + 59) / 60));
  } else {
    snprintf(out, capacity, "SLP%lu", static_cast<unsigned long>(seconds));
  }
}

}  // namespace

void WatchFaces::resetAnimationState() {
  rollY_ = 0;
  lastRollSecond_ = 255;
  lastScanMinute_ = 255;
  scanAnimationStart_ = 0;
  selectorStart_ = 0;
  selectorDirection_ = 1;
}

void WatchFaces::setFace(uint8_t index) {
  face_ = index % FACE_COUNT;
  resetAnimationState();
}

void WatchFaces::requestSelector(int8_t direction, const uint8_t* previousFrame) {
  if (!previousFrame) {
    return;
  }
  memcpy(oldFrame_, previousFrame, sizeof(oldFrame_));
  selectorDirection_ = direction >= 0 ? 1 : -1;
  selectorStart_ = millis();
  selectorDuration_ = 900;
  triangleSpinStart_ = selectorStart_;
}

void WatchFaces::drawSleepCountdown(Graphics& gfx, int x, int y,
                                    const Runtime& runtime,
                                    const Settings& settings) {
  char label[16];
  formatSleepCountdown(label, sizeof(label), runtime, settings);
  gfx.originalText(label, x - static_cast<int>(strlen(label)) * 7, y);
}

void WatchFaces::drawTickerDigit(Graphics& gfx, int x, int y, const uint8_t* base,
                                 int w, int h, uint8_t now, uint8_t previous,
                                 bool moving) {
  const int size = w * h / 8;
  if (!moving) {
    gfx.originalBitmap(x, y, base + now * size, w, h);
    return;
  }
  gfx.originalBitmap(x, y - rollY_, base + previous * size, w, h);
  gfx.originalBitmap(x, y + h + 4 - rollY_, base + now * size, w, h);
}

void WatchFaces::drawOriginalWatch(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s,
                                   const ClockTime& time, const Runtime& runtime,
                                   const Settings& settings,
                                   const WatchStatus& status) {
  const uint8_t d[6] = {static_cast<uint8_t>(h / 10), static_cast<uint8_t>(h % 10),
                        static_cast<uint8_t>(m / 10), static_cast<uint8_t>(m % 10),
                        static_cast<uint8_t>(s / 10), static_cast<uint8_t>(s % 10)};
  if (s != lastRollSecond_) {
    memcpy(rollPrevious_, rollNow_, sizeof(rollPrevious_));
    memcpy(rollNow_, d, sizeof(rollNow_));
    rollY_ = 1;
    lastRollSecond_ = s;
  }
  if (rollY_) {
    if (rollY_ < 4) {
      rollY_ += 2;
    } else if (rollY_ < 10) {
      rollY_ += 4;
    } else if (rollY_ < 23) {
      rollY_ += 7;
    } else {
      rollY_ += 5;
    }
    if (rollY_ >= 28) {
      rollY_ = 0;
    }
  }

  static const char* dows[] = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};
  static const char* months[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                 "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  char date[24];
  snprintf(date, sizeof(date), "%s %02u %s %04u", dows[time.dayOfWeekMon], time.day,
           months[time.month - 1], time.year);
  gfx.originalCenter(date, 0);

  const uint8_t* mid = OriginalAssets::midFont();
  const uint8_t* small = OriginalAssets::small2Font();
  drawTickerDigit(gfx, 1, 20, mid, 19, 24, d[0], rollPrevious_[0], rollY_ && d[0] != rollPrevious_[0]);
  drawTickerDigit(gfx, 24, 20, mid, 19, 24, d[1], rollPrevious_[1], rollY_ && d[1] != rollPrevious_[1]);
  gfx.originalBitmap(49, 20, OriginalAssets::colon(), 6, 24);
  drawTickerDigit(gfx, 60, 20, mid, 19, 24, d[2], rollPrevious_[2], rollY_ && d[2] != rollPrevious_[2]);
  drawTickerDigit(gfx, 83, 20, mid, 19, 24, d[3], rollPrevious_[3], rollY_ && d[3] != rollPrevious_[3]);
  drawTickerDigit(gfx, 104, 28, small, 11, 16, d[4], rollPrevious_[4], rollY_ && d[4] != rollPrevious_[4]);
  drawTickerDigit(gfx, 116, 28, small, 11, 16, d[5], rollPrevious_[5], rollY_ != 0);

  // Bluetooth/ANCS is not available on ESP8266. Keep the original footer slot
  // but show the real network transport instead of inventing a BLE state.
  gfx.originalText("NET", 1, 56);
  gfx.originalText(status.staConnected ? "STA" : status.apActive ? "AP" : "OFF",
                   24, 56);
  drawSleepCountdown(gfx, 126, 56, runtime, settings);
}

void WatchFaces::drawMidTime(Graphics& gfx, uint8_t h, uint8_t m, int y) {
  const uint8_t d[4] = {static_cast<uint8_t>(h / 10), static_cast<uint8_t>(h % 10),
                        static_cast<uint8_t>(m / 10), static_cast<uint8_t>(m % 10)};
  const uint8_t* mid = OriginalAssets::midFont();
  gfx.originalBitmap(8, y, mid + d[0] * 57, 19, 24);
  gfx.originalBitmap(31, y, mid + d[1] * 57, 19, 24);
  gfx.originalBitmap(55, y, OriginalAssets::colon(), 6, 24);
  gfx.originalBitmap(67, y, mid + d[2] * 57, 19, 24);
  gfx.originalBitmap(90, y, mid + d[3] * 57, 19, 24);
}

void WatchFaces::drawScanFace(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s) {
  if (lastScanMinute_ == 255) {
    lastScanMinute_ = m;
  } else if (m != lastScanMinute_) {
    lastScanMinute_ = m;
    scanAnimationStart_ = millis();
  }
  int offset = 0;
  if (scanAnimationStart_) {
    const uint32_t age = millis() - scanAnimationStart_;
    if (age >= 320) {
      scanAnimationStart_ = 0;
    } else {
      float t = age < 160 ? static_cast<float>(age) / 160.0f
                          : static_cast<float>(age - 160) / 160.0f;
      t = t * t * (3.0f - 2.0f * t);
      offset = age < 160 ? -lroundf(36.0f * t) : -lroundf(36.0f * (1.0f - t));
    }
  }
  drawMidTime(gfx, h, m, 14);
  for (int i = 0; i < 6; i++) {
    gfx.line(0, 46 + i * 3 + offset, 127, 46 + i * 3 + offset);
  }
  char b[4];
  snprintf(b, sizeof(b), "%02u", s);
  gfx.originalText(b, 112, 0);
}

void WatchFaces::drawPixelFace(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s) {
  char b[4];
  snprintf(b, sizeof(b), "%02u", h);
  gfx.textXY(b, 0, 4, 8, 11);
  snprintf(b, sizeof(b), "%02u", m);
  gfx.textXY(b, 64, 3, 8, 5);
  snprintf(b, sizeof(b), "%02u", s);
  gfx.textXY(b, 64, 36, 8, 5);
}

void WatchFaces::drawMatrixFace(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s) {
  const uint8_t d[6] = {static_cast<uint8_t>(h / 10), static_cast<uint8_t>(h % 10),
                        static_cast<uint8_t>(m / 10), static_cast<uint8_t>(m % 10),
                        static_cast<uint8_t>(s / 10), static_cast<uint8_t>(s % 10)};
  const uint8_t* mid = OriginalAssets::midFont();
  const uint8_t* small = OriginalAssets::small2Font();
  gfx.originalBitmap(1, 20, mid + d[0] * 57, 19, 24);
  gfx.originalBitmap(24, 20, mid + d[1] * 57, 19, 24);
  gfx.originalBitmap(49, 20, OriginalAssets::colon(), 6, 24);
  gfx.originalBitmap(60, 20, mid + d[2] * 57, 19, 24);
  gfx.originalBitmap(83, 20, mid + d[3] * 57, 19, 24);
  gfx.originalBitmap(104, 28, small + d[4] * 22, 11, 16);
  gfx.originalBitmap(116, 28, small + d[5] * 22, 11, 16);

  static const char chars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  static const int8_t laneX[10] = {0, 10, 20, 41, 52, 72, 92, 104, 116, 123};
  static const uint8_t laneSpeed[10] = {29, 53, 37, 71, 43, 31, 67, 47, 83, 59};
  static const uint8_t laneLength[10] = {7, 5, 9, 6, 8, 5, 9, 7, 6, 8};
  static const uint8_t lanePhase[10] = {8, 47, 19, 63, 31, 74, 12, 55, 27, 68};
  const uint32_t nowMillis = millis();
  for (int lane = 0; lane < 10; lane++) {
    const bool large = lane == 2 || lane == 7;
    const int gap = large ? 12 : 8;
    const int len = laneLength[lane];
    const int cycle = 72 + len * gap;
    const uint32_t tick = nowMillis / laneSpeed[lane];
    const int head = static_cast<int>((tick + lanePhase[lane]) % cycle) - gap;
    for (int n = 0; n < len; n++) {
      const int y = head - n * gap;
      if (y < -(large ? 10 : 8) || y >= 64) {
        continue;
      }
      const char c = chars[(lane * 11 + n * 7 + tick / (3 + (lane % 4))) % 36];
      if (large) {
        const char one[2] = {c, 0};
        gfx.xorTextScaled(one, laneX[lane], y, 2);
      } else {
        gfx.xorOriginalChar(c, laneX[lane], y);
      }
    }
  }
}

void WatchFaces::drawNumberedAnalog(Graphics& gfx, uint8_t h, uint8_t m, uint8_t s) {
  const int cx = 64, cy = 32, r = 30;
  gfx.circle(cx, cy, r);
  gfx.text("12", 60, 2);
  gfx.text("3", 88, 30);
  gfx.text("6", 62, 56);
  gfx.text("9", 38, 30);
  for (int mark = 1; mark < 12; mark++) {
    if (mark != 3 && mark != 6 && mark != 9) {
      const float q = mark * 6.2831853f / 12 - 1.5708f;
      gfx.px(cx + lroundf(cosf(q) * 26), cy + lroundf(sinf(q) * 26));
    }
  }
  const float sec = s * 6.2831853f / 60 - 1.5708f;
  const float minute = (m + s / 60.0f) * 6.2831853f / 60 - 1.5708f;
  const float hour = ((h % 12) + m / 60.0f) * 6.2831853f / 12 - 1.5708f;
  gfx.line(cx, cy, cx + lroundf(cosf(hour) * 14), cy + lroundf(sinf(hour) * 14));
  gfx.line(cx, cy, cx + lroundf(cosf(minute) * 21), cy + lroundf(sinf(minute) * 21));
  gfx.line(cx, cy, cx + lroundf(cosf(sec) * 24), cy + lroundf(sinf(sec) * 24));
  gfx.rect(cx - 1, cy - 1, 3, 3, true);
}

void WatchFaces::drawBigPixelTime(Graphics& gfx, uint8_t h, uint8_t m) {
  char b[8];
  snprintf(b, sizeof(b), "%02u:%02u", h, m);
  gfx.center(b, 17, 6);
}

void WatchFaces::drawCubeFace(Graphics& gfx, uint8_t h, uint8_t m) {
  const float ax = millis() * 0.00085f, ay = millis() * 0.00105f,
              az = millis() * 0.00065f;
  const float cax = cosf(ax), sax = sinf(ax), cay = cosf(ay), say = sinf(ay),
              caz = cosf(az), saz = sinf(az);
  int sx[8], sy[8];
  for (int i = 0; i < 8; i++) {
    const float x = (i & 1) ? 1.0f : -1.0f;
    const float y = (i & 2) ? 1.0f : -1.0f;
    const float z = (i & 4) ? 1.0f : -1.0f;
    const float y1 = y * cax - z * sax;
    const float z1 = y * sax + z * cax;
    const float x2 = x * cay + z1 * say;
    const float z2 = -x * say + z1 * cay;
    const float x3 = x2 * caz - y1 * saz;
    const float y3 = x2 * saz + y1 * caz;
    const float scale = 58.0f / (z2 + 4.2f);
    sx[i] = 32 + lroundf(x3 * scale);
    sy[i] = 32 + lroundf(y3 * scale);
  }
  for (int i = 0; i < 8; i++) {
    for (int bit = 0; bit < 3; bit++) {
      const int j = i ^ (1 << bit);
      if (i < j) {
        gfx.line(sx[i], sy[i], sx[j], sy[j]);
      }
    }
  }
  char b[4];
  snprintf(b, sizeof(b), "%02u", h);
  gfx.text(b, 83, 2, 5);
  snprintf(b, sizeof(b), "%02u", m);
  gfx.text(b, 83, 35, 5);
}

void WatchFaces::drawFaceSelector(Graphics& gfx) {
  if (!selectorStart_) {
    return;
  }
  constexpr uint32_t kSlideMs = 173;
  constexpr uint32_t kHoldMs = 600;
  const uint32_t endMs = selectorDuration_;
  const uint32_t age = millis() - selectorStart_;
  if (age >= endMs) {
    selectorStart_ = 0;
    return;
  }

  memcpy(newFrame_, gfx.buffer, sizeof(newFrame_));
  constexpr int selectorCx = 135;
  constexpr int selectorCy = 32;
  constexpr int selectorRadius = 62;
  const int splitX = selectorCx - selectorRadius;

  float slideT = min(1.0f, static_cast<float>(age) / kSlideMs);
  slideT = slideT * slideT * (3.0f - 2.0f * slideT);
  const int shift = lroundf(slideT * 64.0f);
  gfx.clear();
  for (int y = 0; y < 64; y++) {
    for (int x = 0; x < splitX; x++) {
      bool v;
      if (shift >= 64) {
        v = Graphics::pixelAt(newFrame_, x, y);
      } else if (selectorDirection_ > 0) {
        v = Graphics::pixelAt(oldFrame_, x, y + shift) ||
            Graphics::pixelAt(newFrame_, x, y - (64 - shift));
      } else {
        v = Graphics::pixelAt(oldFrame_, x, y - shift) ||
            Graphics::pixelAt(newFrame_, x, y + (64 - shift));
      }
      gfx.px(x, y, v);
    }
  }
  if (age < kHoldMs) {
    for (int y = 0; y < 64; y++) {
      for (int x = splitX; x < 128; x++) {
        gfx.px(x, y, Graphics::pixelAt(oldFrame_, x, y));
      }
    }
  }

  int r = selectorRadius;
  if (age > kHoldMs) {
    r = selectorRadius -
        static_cast<int>(((age - kHoldMs) * selectorRadius) / (endMs - kHoldMs));
  }
  r = max(1, r);
  for (int y = max(0, selectorCy - r + 1); y < min(64, selectorCy + r); y++) {
    for (int x = max(splitX + 1, selectorCx - r + 1); x < 128; x++) {
      if ((x - selectorCx) * (x - selectorCx) + (y - selectorCy) * (y - selectorCy) <
          (r - 1) * (r - 1)) {
        gfx.px(x, y, false);
      }
    }
  }
  gfx.circle(selectorCx, selectorCy, r);

  if (r > 18) {
    const int scroll = lroundf(selectorDirection_ * 13.0f * (1.0f - slideT));
    for (int rel = -2; rel <= 2; rel++) {
      const int y = 30 + rel * 13 + scroll;
      const int midY = y + 2;
      const int dy = midY - selectorCy;
      const int inside = (r - 3) * (r - 3) - dy * dy;
      if (inside <= 0) {
        continue;
      }
      const int x = selectorCx - static_cast<int>(sqrtf(inside)) + 14;
      gfx.arcText(faceName((face_ + rel + FACE_COUNT) % FACE_COUNT), x, y,
                  selectorCx, selectorCy, r - 2);
    }
    const uint32_t spinAge = millis() - triangleSpinStart_;
    const float angle = spinAge < 127 ? spinAge * 0.137f : 0.0f;
    gfx.arcTriangle(82, 32, angle, selectorCx, selectorCy, r - 2);
  }
}

void WatchFaces::draw(Graphics& gfx, const ClockTime& time, const Settings& settings,
                      const Runtime& runtime, const WatchStatus& status) {
  const uint8_t h = time.hour, m = time.minute, s = time.second;
  char b[24];
  switch (face_) {
    case 0:
      drawOriginalWatch(gfx, h, m, s, time, runtime, settings, status);
      break;
    case 1:
      drawScanFace(gfx, h, m, s);
      break;
    case 2: {
      gfx.circle(32, 33, 26);
      for (int a = 0; a < 12; a++) {
        const float q = a * 6.2831853f / 12;
        gfx.px(32 + static_cast<int>(cosf(q) * 23),
               33 + static_cast<int>(sinf(q) * 23));
      }
      const float mh = (m / 60.0f) * 6.2831853f - 1.5708f;
      const float hh = ((h % 12 + m / 60.0f) / 12) * 6.2831853f - 1.5708f;
      gfx.line(32, 33, 32 + static_cast<int>(cosf(mh) * 20),
               33 + static_cast<int>(sinf(mh) * 20));
      gfx.line(32, 33, 32 + static_cast<int>(cosf(hh) * 13),
               33 + static_cast<int>(sinf(hh) * 13));
      snprintf(b, sizeof(b), "%02u:%02u", h, m);
      gfx.text(b, 67, 18, 2);
      snprintf(b, sizeof(b), "SEC %02u", s);
      gfx.originalText(b, 72, 42);
      break;
    }
    case 3:
      drawPixelFace(gfx, h, m, s);
      break;
    case 4:
      drawMidTime(gfx, h, m, 20);
      snprintf(b, sizeof(b), "%02u", s);
      gfx.originalText(b, 112, 52);
      break;
    case 5: {
      gfx.originalText("ESP8266", 0, 0);
      snprintf(b, sizeof(b), "TIME  %02u:%02u:%02u", h, m, s);
      gfx.originalText(b, 0, 12);
      snprintf(b, sizeof(b), "DATE  %02u/%02u/%04u", time.day, time.month, time.year);
      gfx.originalText(b, 0, 24);
      gfx.originalText(status.staConnected ? "WIFI  STA OK"
                                           : status.apActive ? "WIFI  AP+STA"
                                                             : "WIFI  OFF",
                       0, 36);
      char sleepLabel[16];
      formatSleepCountdown(sleepLabel, sizeof(sleepLabel), runtime, settings);
      snprintf(b, sizeof(b), "SLEEP %s", sleepLabel + 3);
      gfx.originalText(b, 0, 48);
      break;
    }
    case 6:
      for (int x = 0; x < 128; x += 6) {
        const uint32_t seed = x * 37 + millis() / 67;
        const int len = 8 + (seed % 40);
        for (int y = seed % 16; y < min(64, static_cast<int>(seed % 16 + len)); y += 4) {
          gfx.px(x, y);
        }
      }
      snprintf(b, sizeof(b), "%02u:%02u", h, m);
      gfx.text(b, 32, 23, 2);
      break;
    case 7:
      drawMatrixFace(gfx, h, m, s);
      break;
    case 8:
      drawNumberedAnalog(gfx, h, m, s);
      break;
    case 9:
      drawBigPixelTime(gfx, h, m);
      break;
    default:
      drawCubeFace(gfx, h, m);
      break;
  }
  drawFaceSelector(gfx);
}

}  // namespace nw
