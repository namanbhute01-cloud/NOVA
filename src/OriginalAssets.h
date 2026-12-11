/*
 * Accessors for the original NWatch assets.
 *
 * original_english.h and original_resources.h are kept byte-for-byte from the
 * supplied NWatch 6.7.2 source in src/upstream/. They are compiled exactly once
 * in OriginalAssets.cpp; the rest of the firmware uses these read-only pointers.
 * That avoids duplicating the asset tables in every translation unit.
 */
#pragma once

#include <Arduino.h>

namespace OriginalAssets {

const uint8_t* smallFont();
const uint8_t* smallFontGlyph(uint8_t index);
const uint8_t* midFont();
const uint8_t* small2Font();
const uint8_t* colon();

const uint8_t* selectTop();
const uint8_t* selectBottom();

const uint8_t* menuSettings();
const uint8_t* menuStopwatch();
const uint8_t* menuGames();
const uint8_t* menuAlarm();
const uint8_t* menuExit();
const uint8_t* menuCalc();
const uint8_t* menuTorch();
const uint8_t* menuTimedate();
const uint8_t* menuSleep();
const uint8_t* menuDiagnostic();
const uint8_t* menuDisplay();
const uint8_t* menuInvert();
const uint8_t* brightnessIcon(uint8_t level);

}  // namespace OriginalAssets
