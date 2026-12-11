/*
 * Original NWatch one-bit drawing model, preserved on an ESP8266 framebuffer.
 * Adafruit_SSD1306 uses the same page-major, LSB-top layout, so the renderer
 * can hand this buffer to DisplayManager without bit shuffling.
 */
#pragma once

#include <Arduino.h>

#include "AppConfig.h"

namespace nw {

class Graphics {
 public:
  uint8_t buffer[FRAMEBUFFER_BYTES];

  void clear(bool on = false);
  void copyFrom(const Graphics& other);
  void copyFrom(const uint8_t* data, size_t length = FRAMEBUFFER_BYTES);
  void blitRaw(const uint8_t* data, size_t length = FRAMEBUFFER_BYTES);

  void px(int x, int y, bool on = true);
  void xorPx(int x, int y);
  static bool pixelAt(const uint8_t* framebuffer, int x, int y);

  void line(int x0, int y0, int x1, int y1);
  void rect(int x, int y, int w, int h, bool fill = false);
  void fillRect(int x, int y, int w, int h, bool on = true);
  void circle(int cx, int cy, int r);
  void roundedBox(int x, int y, int w, int h);

  void text(const char* s, int x, int y, uint8_t z = 1);
  void textXY(const char* s, int x, int y, uint8_t zx, uint8_t zy);
  void center(const char* s, int y, uint8_t z = 1);
  void xorText(const char* s, int x, int y);
  void xorTextScaled(const char* s, int x, int y, uint8_t z);
  void arcText(const char* s, int x, int y, int clipCx, int clipCy, int clipR);
  void arcLine(int x0, int y0, int x1, int y1, int clipCx, int clipCy, int clipR);
  void arcTriangle(int centerX, int centerY, float angle, int clipCx, int clipCy,
                   int clipR);

  // Original 5x8 font and page-major bitmaps from original_resources.h.
  void originalBitmap(int x, int y, const uint8_t* data, int w, int h,
                      bool inv = false);
  void xorOriginalChar(char c, int x, int y);
  void originalText(const char* s, int x, int y, bool inv = false);
  void originalCenter(const char* s, int y);
  void title(const char* s);
  void footer(const char* left, const char* middle, const char* right);
};

}  // namespace nw
