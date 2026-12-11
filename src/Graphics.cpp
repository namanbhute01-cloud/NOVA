#include "Graphics.h"

#include <math.h>
#include <string.h>

#include "OriginalAssets.h"

namespace nw {
namespace {

// Compact 3x5 font used by the ESP32-C3 rebuild's UI. Kept identical so the
// original menus, transitions and labels retain their look.
struct Glyph {
  char c;
  uint8_t d[3];
};

const Glyph kFont[] = {
    {'0', {31, 17, 31}}, {'1', {0, 31, 0}},    {'2', {29, 21, 23}},
    {'3', {21, 21, 31}}, {'4', {7, 4, 31}},    {'5', {23, 21, 29}},
    {'6', {31, 21, 29}}, {'7', {1, 1, 31}},    {'8', {31, 21, 31}},
    {'9', {23, 21, 31}}, {':', {0, 10, 0}},    {'.', {0, 16, 0}},
    {'-', {4, 4, 4}},    {'+', {4, 14, 4}},    {'/', {24, 4, 3}},
    {'=', {10, 10, 10}}, {'A', {30, 5, 30}},   {'B', {31, 21, 10}},
    {'C', {14, 17, 17}}, {'D', {31, 17, 14}},  {'E', {31, 21, 17}},
    {'F', {31, 5, 1}},   {'G', {14, 17, 29}},  {'H', {31, 4, 31}},
    {'I', {17, 31, 17}}, {'J', {8, 16, 15}},   {'K', {31, 4, 27}},
    {'L', {31, 16, 16}}, {'M', {31, 2, 31}},   {'N', {31, 1, 30}},
    {'O', {14, 17, 14}}, {'P', {31, 5, 7}},    {'Q', {14, 25, 30}},
    {'R', {31, 5, 26}},  {'S', {18, 21, 9}},   {'T', {1, 31, 1}},
    {'U', {15, 16, 15}}, {'V', {7, 24, 7}},    {'W', {31, 8, 31}},
    {'X', {27, 4, 27}},  {'Y', {3, 28, 3}},    {'Z', {25, 21, 19}},
    {' ', {0, 0, 0}},    {'?', {1, 21, 3}}};

const uint8_t* glyph(char c) {
  for (size_t i = 0; i < sizeof(kFont) / sizeof(kFont[0]); i++) {
    if (kFont[i].c == c) {
      return kFont[i].d;
    }
  }
  return kFont[sizeof(kFont) / sizeof(kFont[0]) - 1].d;
}

}  // namespace

void Graphics::clear(bool on) { memset(buffer, on ? 0xFF : 0x00, sizeof(buffer)); }

void Graphics::copyFrom(const Graphics& other) { memcpy(buffer, other.buffer, sizeof(buffer)); }

void Graphics::copyFrom(const uint8_t* data, size_t length) {
  if (!data) {
    return;
  }
  if (length > sizeof(buffer)) {
    length = sizeof(buffer);
  }
  memcpy(buffer, data, length);
}

void Graphics::blitRaw(const uint8_t* data, size_t length) { copyFrom(data, length); }

void Graphics::px(int x, int y, bool on) {
  if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) {
    return;
  }
  uint8_t& mask = buffer[x + (y >> 3) * DISPLAY_WIDTH];
  const uint8_t bit = 1 << (y & 7);
  if (on) {
    mask |= bit;
  } else {
    mask &= ~bit;
  }
}

void Graphics::xorPx(int x, int y) {
  if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) {
    return;
  }
  buffer[x + (y >> 3) * DISPLAY_WIDTH] ^= 1 << (y & 7);
}

bool Graphics::pixelAt(const uint8_t* framebuffer, int x, int y) {
  if (!framebuffer || x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) {
    return false;
  }
  return (framebuffer[x + (y >> 3) * DISPLAY_WIDTH] & (1 << (y & 7))) != 0;
}

void Graphics::line(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    px(x0, y0);
    if (x0 == x1 && y0 == y1) {
      break;
    }
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void Graphics::rect(int x, int y, int w, int h, bool fill) {
  if (fill) {
    fillRect(x, y, w, h, true);
    return;
  }
  line(x, y, x + w - 1, y);
  line(x, y + h - 1, x + w - 1, y + h - 1);
  line(x, y, x, y + h - 1);
  line(x + w - 1, y, x + w - 1, y + h - 1);
}

void Graphics::fillRect(int x, int y, int w, int h, bool on) {
  for (int i = x; i < x + w; i++) {
    for (int j = y; j < y + h; j++) {
      px(i, j, on);
    }
  }
}

void Graphics::circle(int cx, int cy, int r) {
  int x = r, y = 0, err = 0;
  while (x >= y) {
    px(cx + x, cy + y);
    px(cx + y, cy + x);
    px(cx - y, cy + x);
    px(cx - x, cy + y);
    px(cx - x, cy - y);
    px(cx - y, cy - x);
    px(cx + y, cy - x);
    px(cx + x, cy - y);
    y++;
    if (err <= 0) {
      err += 2 * y + 1;
    }
    if (err > 0) {
      x--;
      err -= 2 * x + 1;
    }
  }
}

void Graphics::roundedBox(int x, int y, int w, int h) {
  line(x + 2, y, x + w - 3, y);
  line(x + 2, y + h - 1, x + w - 3, y + h - 1);
  line(x, y + 2, x, y + h - 3);
  line(x + w - 1, y + 2, x + w - 1, y + h - 3);
  px(x + 1, y + 1);
  px(x + w - 2, y + 1);
  px(x + 1, y + h - 2);
  px(x + w - 2, y + h - 2);
}

void Graphics::text(const char* s, int x, int y, uint8_t z) {
  if (!s || z == 0) {
    return;
  }
  while (*s) {
    char c = *s++;
    if (c >= 'a' && c <= 'z') {
      c -= 32;
    }
    const uint8_t* g = glyph(c);
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5; j++) {
        if (g[i] & (1 << j)) {
          for (int a = 0; a < z; a++) {
            for (int b = 0; b < z; b++) {
              px(x + i * z + a, y + j * z + b);
            }
          }
        }
      }
    }
    x += 4 * z;
  }
}

void Graphics::textXY(const char* s, int x, int y, uint8_t zx, uint8_t zy) {
  if (!s || zx == 0 || zy == 0) {
    return;
  }
  while (*s) {
    char c = *s++;
    if (c >= 'a' && c <= 'z') {
      c -= 32;
    }
    const uint8_t* g = glyph(c);
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5; j++) {
        if (g[i] & (1 << j)) {
          for (int a = 0; a < zx; a++) {
            for (int b = 0; b < zy; b++) {
              px(x + i * zx + a, y + j * zy + b);
            }
          }
        }
      }
    }
    x += 4 * zx;
  }
}

void Graphics::center(const char* s, int y, uint8_t z) {
  if (!s) {
    return;
  }
  text(s, (DISPLAY_WIDTH - static_cast<int>(strlen(s)) * 4 * z) / 2, y, z);
}

void Graphics::xorText(const char* s, int x, int y) {
  if (!s) {
    return;
  }
  while (*s) {
    char c = *s++;
    if (c >= 'a' && c <= 'z') {
      c -= 32;
    }
    const uint8_t* g = glyph(c);
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5; j++) {
        if (g[i] & (1 << j)) {
          xorPx(x + i, y + j);
        }
      }
    }
    x += 4;
  }
}

void Graphics::xorTextScaled(const char* s, int x, int y, uint8_t z) {
  if (!s || z == 0) {
    return;
  }
  while (*s) {
    char c = *s++;
    if (c >= 'a' && c <= 'z') {
      c -= 32;
    }
    const uint8_t* g = glyph(c);
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5; j++) {
        if (g[i] & (1 << j)) {
          for (int a = 0; a < z; a++) {
            for (int b = 0; b < z; b++) {
              xorPx(x + i * z + a, y + j * z + b);
            }
          }
        }
      }
    }
    x += 4 * z;
  }
}

void Graphics::arcText(const char* s, int x, int y, int clipCx, int clipCy, int clipR) {
  if (!s) {
    return;
  }
  while (*s) {
    char c = *s++;
    if (c >= 'a' && c <= 'z') {
      c -= 32;
    }
    const uint8_t* g = glyph(c);
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5; j++) {
        if (g[i] & (1 << j)) {
          int xx = x + i, yy = y + j;
          if ((xx - clipCx) * (xx - clipCx) + (yy - clipCy) * (yy - clipCy) <
              clipR * clipR) {
            px(xx, yy);
          }
        }
      }
    }
    x += 4;
  }
}

void Graphics::arcLine(int x0, int y0, int x1, int y1, int clipCx, int clipCy,
                       int clipR) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    if ((x0 - clipCx) * (x0 - clipCx) + (y0 - clipCy) * (y0 - clipCy) <
        clipR * clipR) {
      px(x0, y0);
    }
    if (x0 == x1 && y0 == y1) {
      break;
    }
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void Graphics::arcTriangle(int centerX, int centerY, float angle, int clipCx,
                           int clipCy, int clipR) {
  static const int8_t vx[3] = {-4, -4, 5};
  static const int8_t vy[3] = {-5, 5, 0};
  int x[3], y[3];
  const float ca = cosf(angle), sa = sinf(angle);
  for (int i = 0; i < 3; i++) {
    x[i] = centerX + lroundf(vx[i] * ca - vy[i] * sa);
    y[i] = centerY + lroundf(vx[i] * sa + vy[i] * ca);
  }
  arcLine(x[0], y[0], x[1], y[1], clipCx, clipCy, clipR);
  arcLine(x[1], y[1], x[2], y[2], clipCx, clipCy, clipR);
  arcLine(x[2], y[2], x[0], y[0], clipCx, clipCy, clipR);
}

void Graphics::originalBitmap(int x, int y, const uint8_t* data, int w, int h,
                              bool inv) {
  if (!data || w <= 0 || h <= 0) {
    return;
  }
  for (int row = 0; row < h / 8; row++) {
    for (int col = 0; col < w; col++) {
      uint8_t v = pgm_read_byte(data + row * w + col);
      if (inv) {
        v = ~v;
      }
      for (int bit = 0; bit < 8; bit++) {
        if (v & (1 << bit)) {
          px(x + col, y + row * 8 + bit);
        }
      }
    }
  }
}

void Graphics::xorOriginalChar(char c, int x, int y) {
  const uint8_t idx = (c >= ' ' && c <= 0x7F) ? c - ' ' : 0;
  const uint8_t* glyphData = OriginalAssets::smallFontGlyph(idx);
  for (int col = 0; col < 5; col++) {
    uint8_t v = pgm_read_byte(glyphData + col);
    for (int bit = 0; bit < 8; bit++) {
      if (v & (1 << bit)) {
        xorPx(x + col, y + bit);
      }
    }
  }
}

void Graphics::originalText(const char* s, int x, int y, bool inv) {
  if (!s) {
    return;
  }
  while (*s) {
    const uint8_t c = (*s >= ' ' && *s <= 0x7F) ? *s - ' ' : 0;
    originalBitmap(x, y, OriginalAssets::smallFontGlyph(c), 5, 8, inv);
    x += 7;
    s++;
  }
}

void Graphics::originalCenter(const char* s, int y) {
  if (!s) {
    return;
  }
  originalText(s, (DISPLAY_WIDTH - static_cast<int>(strlen(s)) * 7) / 2, y);
}

void Graphics::title(const char* s) {
  center(s, 2);
  for (int x = 0; x < DISPLAY_WIDTH; x++) {
    for (int y = 0; y < 10; y++) {
      px(x, y, !((buffer[x + (y >> 3) * DISPLAY_WIDTH] >> (y & 7)) & 1));
    }
  }
}

void Graphics::footer(const char* left, const char* middle, const char* right) {
  if (left) {
    text(left, 1, 58);
  }
  if (middle) {
    center(middle, 58);
  }
  if (right) {
    text(right, DISPLAY_WIDTH - static_cast<int>(strlen(right)) * 4, 58);
  }
}

}  // namespace nw
