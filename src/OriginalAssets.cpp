/*
 * Original NWatch resources, compiled once.
 *
 * Source: NWatch 6.7.2 by Zak Kemble, ESP32-C3 rebuild by Huy Vector.
 * The two upstream headers below are GPLv3 and are included unmodified.
 */
#include <Arduino.h>

#include "OriginalAssets.h"

// Pull in the original CHARACTER_SET before the resource table that uses it.
#include "upstream/original_english.h"
#include "upstream/original_resources.h"

namespace OriginalAssets {
namespace {

constexpr uint8_t kSmallFontGlyphCount = 95;

uint8_t clampGlyph(uint8_t index) {
  return index < kSmallFontGlyphCount ? index : 0;
}

}  // namespace

const uint8_t* smallFont() { return reinterpret_cast<const uint8_t*>(::smallFont); }
const uint8_t* smallFontGlyph(uint8_t index) {
  return ::smallFont[clampGlyph(index)];
}
const uint8_t* midFont() { return reinterpret_cast<const uint8_t*>(::midFont); }
const uint8_t* small2Font() {
  return reinterpret_cast<const uint8_t*>(::small2Font);
}
const uint8_t* colon() { return reinterpret_cast<const uint8_t*>(::colon); }

const uint8_t* selectTop() { return ::selectbar_top; }
const uint8_t* selectBottom() { return ::selectbar_bottom; }

const uint8_t* menuSettings() { return ::menu_settings; }
const uint8_t* menuStopwatch() { return ::menu_stopwatch; }
const uint8_t* menuGames() { return ::menu_games; }
const uint8_t* menuAlarm() { return ::menu_alarm; }
const uint8_t* menuExit() { return ::menu_exit; }
const uint8_t* menuCalc() { return ::menu_calc; }
const uint8_t* menuTorch() { return ::menu_torch; }
const uint8_t* menuTimedate() { return ::menu_timedate; }
const uint8_t* menuSleep() { return ::menu_sleep; }
const uint8_t* menuDiagnostic() { return ::menu_diagnostic; }
const uint8_t* menuDisplay() { return ::menu_display; }
const uint8_t* menuInvert() { return ::menu_invert; }

const uint8_t* brightnessIcon(uint8_t level) {
  return ::menu_brightness[level & 0x03];
}

}  // namespace OriginalAssets
