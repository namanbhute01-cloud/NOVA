#include "AppState.h"

#include <string.h>

namespace nw {
namespace {

AppState gState;

const char* const kFaceNames[] = {
    "NORMAL", "SCAN",  "ANALOG", "PIXEL", "MINIMAL", "DATA",
    "RAIN",   "MATRIX", "CLOCK", "BIGTIME", "CUBE"};

const char* const kSleepNames[] = {"5S", "10S", "20S", "5M", "10M", "ALWAYS ON"};

}  // namespace

void AppState::resetSettings() {
  settings = Settings();
  runtime = Runtime();
}

bool AppState::applySettingsFromJsonValue(const char* key, bool booleanValue) {
  if (strcmp(key, "invert") == 0) {
    settings.invert = booleanValue;
    return true;
  }
  if (strcmp(key, "fps") == 0) {
    settings.showFps = booleanValue;
    return true;
  }
  if (strcmp(key, "alarmEnabled") == 0) {
    settings.alarmEnabled = booleanValue;
    return true;
  }
  return false;
}

AppState& state() { return gState; }

const char* faceName(uint8_t index) {
  if (index >= FACE_COUNT) {
    index = 0;
  }
  return kFaceNames[index];
}

const char* screenName(Screen screen) {
  switch (screen) {
    case Screen::WATCH:
      return "WATCH";
    case Screen::MENU:
      return "MENU";
    case Screen::APPS:
      return "APPS";
    case Screen::GAMES:
      return "GAMES";
    case Screen::ALARMS:
      return "ALARMS";
    case Screen::SETTINGS:
      return "SETTINGS";
    case Screen::DIAG:
      return "DIAGNOSTICS";
    case Screen::STOPWATCH:
      return "STOPWATCH";
    case Screen::CALC:
      return "CALCULATOR";
    case Screen::TORCH:
      return "TORCH";
    case Screen::BREAKOUT:
      return "BREAKOUT";
    case Screen::CARDODGE:
      return "CAR DODGE";
    case Screen::SETTIME:
      return "TIME & DATE";
    case Screen::SLEEPSET:
      return "SLEEP";
    case Screen::DISPSET:
      return "DISPLAY";
    case Screen::ABOUT:
      return "ABOUT";
    case Screen::CONNECTION:
      return "CONNECT";
    case Screen::WALLPAPER:
      return "WALLPAPER";
  }
  return "UNKNOWN";
}

const char* sleepModeName(uint8_t index) {
  if (index >= sizeof(kSleepNames) / sizeof(kSleepNames[0])) {
    index = 5;
  }
  return kSleepNames[index];
}

bool isKnownNavCommand(const char* value, NavCommand& command) {
  if (!value) {
    return false;
  }
  if (strcmp(value, "LEFT") == 0) {
    command = NavCommand::LEFT;
    return true;
  }
  if (strcmp(value, "SELECT") == 0) {
    command = NavCommand::SELECT;
    return true;
  }
  if (strcmp(value, "RIGHT") == 0) {
    command = NavCommand::RIGHT;
    return true;
  }
  if (strcmp(value, "BACK") == 0) {
    command = NavCommand::BACK;
    return true;
  }
  if (strcmp(value, "LONG_BACK") == 0) {
    command = NavCommand::LONG_BACK;
    return true;
  }
  return false;
}

const char* navCommandName(NavCommand command) {
  switch (command) {
    case NavCommand::LEFT:
      return "LEFT";
    case NavCommand::SELECT:
      return "SELECT";
    case NavCommand::RIGHT:
      return "RIGHT";
    case NavCommand::BACK:
      return "BACK";
    case NavCommand::LONG_BACK:
      return "LONG_BACK";
    case NavCommand::NONE:
      break;
  }
  return "NONE";
}

}  // namespace nw
