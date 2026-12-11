/*
 * N-WATCH-ESP8266 - single owner for user settings and transient UI state.
 */
#pragma once

#include <Arduino.h>

#include "AppConfig.h"

namespace nw {

enum class Screen : uint8_t {
  WATCH,
  MENU,
  APPS,
  GAMES,
  ALARMS,
  SETTINGS,
  DIAG,
  STOPWATCH,
  CALC,
  TORCH,
  BREAKOUT,
  CARDODGE,
  SETTIME,
  SLEEPSET,
  DISPSET,
  ABOUT,
  CONNECTION,
  // Additive ESP8266 feature. It never replaces one of the 11 original faces.
  WALLPAPER
};

enum class NavCommand : uint8_t {
  NONE,
  LEFT,
  SELECT,
  RIGHT,
  BACK,
  LONG_BACK
};

struct Settings {
  uint8_t face = 0;              // 0..10, original order
  uint8_t brightness = 1;        // 0..3
  uint8_t sleepMode = 5;         // 0..5: 5s,10s,20s,5m,10m,always
  bool invert = false;
  bool showFps = false;
  bool alarmEnabled = false;
  uint8_t alarmHour = 7;
  uint8_t alarmMinute = 0;

  // No RTC is installed. Persisting the software clock lets it resume from the
  // last saved moment instead of jumping to the compile time after a reboot.
  uint32_t savedEpoch = 0;       // Unix seconds, UTC
  int16_t tzOffsetMinutes = 0;   // minutes east of UTC, e.g. +330 for IST
  char staSsid[33] = {0};
  char staPass[65] = {0};
};

struct Runtime {
  Screen screen = Screen::WATCH;
  uint8_t cursor = 0;
  uint8_t timeField = 0;
  uint32_t lastInteraction = 0;
  bool displayAsleep = false;
  bool alarmFlashing = false;
  uint32_t alarmFlashUntil = 0;
  bool lastAlarmFlashPhase = false;
};

class AppState {
 public:
  Settings settings;
  Runtime runtime;

  void resetSettings();
  bool applySettingsFromJsonValue(const char* key, bool booleanValue);
};

AppState& state();

// Exact names and order from the supplied NWatch 6.7.2 main.cpp.
const char* faceName(uint8_t index);
const char* screenName(Screen screen);
const char* sleepModeName(uint8_t index);
bool isKnownNavCommand(const char* value, NavCommand& command);
const char* navCommandName(NavCommand command);

}  // namespace nw
