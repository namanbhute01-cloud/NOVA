#include "UiController.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Apps.h"
#include "ClockManager.h"
#include "DisplayManager.h"
#include "MenuRenderer.h"
#include "StorageManager.h"
#include "WatchFaces.h"
#include "WiFiManager.h"

namespace nw {
namespace {

constexpr uint32_t kPeriodicSaveMs = 30UL * 60UL * 1000UL;
constexpr uint32_t kAlarmFlashMs = 30000UL;
constexpr uint32_t kAlarmHalfPeriodMs = 450UL;
constexpr uint8_t kTorchContrast = 0x90;

uint32_t sleepTimeoutMs(uint8_t mode) {
  static const uint32_t values[] = {5000UL, 10000UL, 20000UL, 300000UL,
                                    600000UL, 0UL};
  return values[min(mode, static_cast<uint8_t>(5))];
}

const char* const kGameItems[] = {"BREAKOUT", "CAR DODGE"};

}  // namespace

void UiController::begin(DisplayManager& display, StorageManager& storage,
                         ClockManager& clock, WiFiManager& wifi,
                         WatchFaces& faces, MenuRenderer& menus, Apps& apps) {
  display_ = &display;
  storage_ = &storage;
  clock_ = &clock;
  wifi_ = &wifi;
  faces_ = &faces;
  menus_ = &menus;
  apps_ = &apps;

  state().settings.face %= FACE_COUNT;
  state().runtime = Runtime();
  state().runtime.lastInteraction = millis();

  display_->setContrastLevel(state().settings.brightness);
  display_->setInverted(state().settings.invert);
  display_->setDisplayOn(true);
  faces_->setFace(state().settings.face);

  lastPeriodicSave_ = millis();
  fpsWindowStart_ = millis();
  fpsFrames_ = 0;
  measuredFps_ = 0;
  alarmMinuteKey_ = -1;
}

void UiController::markInteraction() {
  state().runtime.lastInteraction = millis();
}

void UiController::wakeDisplay() {
  if (state().runtime.displayAsleep) {
    state().runtime.displayAsleep = false;
    display_->setDisplayOn(true);
    display_->setInverted(alarmFlashing_ ? (alarmBaseInvert_ ^ alarmFlashPhase_)
                                         : state().settings.invert);
    fpsFrames_ = 0;
    fpsWindowStart_ = millis();
  }
  markInteraction();
}

void UiController::scheduleSave() {
  if (!dirty_) {
    dirty_ = true;
    dirtySince_ = millis();
  }
}

void UiController::saveNow() {
  if (!storage_ || !clock_) {
    return;
  }
  state().settings.savedEpoch = clock_->epochNow();
  state().settings.tzOffsetMinutes = clock_->tzOffsetMinutes();
  storage_->save(state().settings);
  dirty_ = false;
  lastPeriodicSave_ = millis();
}

void UiController::flushSaveIfDue() {
  if (dirty_ && millis() - dirtySince_ >= SETTINGS_SAVE_DEBOUNCE_MS) {
    saveNow();
  }
}

void UiController::tick() {
  flushSaveIfDue();
  serviceAlarm();
  serviceSleep();
  if (!dirty_ && millis() - lastPeriodicSave_ >= kPeriodicSaveMs) {
    saveNow();
  }
}

void UiController::startAlarmFlash() {
  if (alarmFlashing_) {
    return;
  }
  wakeDisplay();
  alarmFlashing_ = true;
  alarmBaseInvert_ = state().settings.invert;
  alarmFlashPhase_ = false;
  alarmStartedAt_ = millis();
  alarmLastToggle_ = alarmStartedAt_;
  display_->setInverted(alarmBaseInvert_);
  markInteraction();
  Serial.println("[ALARM] visual flash started (display inversion, no buzzer)");
}

void UiController::stopAlarmFlash() {
  if (!alarmFlashing_) {
    return;
  }
  alarmFlashing_ = false;
  alarmFlashPhase_ = false;
  display_->setInverted(state().settings.invert);
  // Give the normal sleep timeout a fresh start after the 30 s flash.
  markInteraction();
  Serial.println("[ALARM] visual flash finished");
}

void UiController::serviceAlarm() {
  if (!state().settings.alarmEnabled) {
    if (alarmFlashing_) {
      stopAlarmFlash();
    }
    alarmMinuteKey_ = -1;
    return;
  }

  if (alarmFlashing_) {
    const uint32_t now = millis();
    if (now - alarmStartedAt_ >= kAlarmFlashMs) {
      stopAlarmFlash();
      return;
    }
    if (now - alarmLastToggle_ >= kAlarmHalfPeriodMs) {
      alarmLastToggle_ = now;
      alarmFlashPhase_ = !alarmFlashPhase_;
      display_->setInverted(alarmBaseInvert_ ^ alarmFlashPhase_);
    }
    return;
  }

  const ClockTime t = clock_->now();
  if (t.hour != state().settings.alarmHour ||
      t.minute != state().settings.alarmMinute) {
    return;
  }
  const int32_t minuteKey = static_cast<int32_t>(clock_->epochNow() / 60UL);
  if (minuteKey != alarmMinuteKey_) {
    alarmMinuteKey_ = minuteKey;
    startAlarmFlash();
  }
}

void UiController::serviceSleep() {
  if (state().runtime.displayAsleep || alarmFlashing_) {
    return;
  }
  const uint32_t timeout = sleepTimeoutMs(state().settings.sleepMode);
  if (timeout && millis() - state().runtime.lastInteraction >= timeout) {
    display_->setDisplayOn(false);
    state().runtime.displayAsleep = true;
    measuredFps_ = 0;
    fpsFrames_ = 0;
    fpsWindowStart_ = millis();
    Serial.println("[POWER] display sleep; AP/HTTP stay active");
  }
}

void UiController::restoreTorchContrast() {
  if (!torchContrastForced_) {
    return;
  }
  torchContrastForced_ = false;
  display_->setContrastLevel(state().settings.brightness);
}

void UiController::enterScreen(Screen next, uint8_t cursor) {
  if (state().runtime.screen == Screen::TORCH && next != Screen::TORCH) {
    restoreTorchContrast();
  }

  state().runtime.screen = next;
  state().runtime.cursor = cursor;
  if (next == Screen::SETTIME) {
    state().runtime.timeField = 0;
  }
  if (next == Screen::SLEEPSET) {
    sleepSelectorStart_ = millis();
    sleepSpinStart_ = millis();
    sleepValueAnimating_ = false;
    sleepScrollDir_ = 1;
  }
  if (next == Screen::MENU || next == Screen::APPS ||
      next == Screen::SETTINGS || next == Screen::DISPSET) {
    menus_->beginIntro(next, cursor);
  }
  if (next == Screen::WALLPAPER) {
    if (!wallpaperLoaded_ &&
        !storage_->loadWallpaper(wallpaper_, WALLPAPER_BYTES)) {
      Serial.println("[WALLPAPER] no upload found; returning to watch");
      state().runtime.screen = Screen::WATCH;
    } else {
      wallpaperLoaded_ = true;
    }
  }
}

void UiController::goBack() {
  switch (state().runtime.screen) {
    case Screen::MENU:
      enterScreen(Screen::WATCH);
      break;
    case Screen::APPS:
    case Screen::GAMES:
    case Screen::ALARMS:
    case Screen::SETTINGS:
    case Screen::CONNECTION:
      enterScreen(Screen::MENU);
      break;
    case Screen::DIAG:
    case Screen::SETTIME:
    case Screen::SLEEPSET:
    case Screen::DISPSET:
    case Screen::ABOUT:
      enterScreen(Screen::SETTINGS);
      break;
    case Screen::STOPWATCH:
    case Screen::TORCH:
      enterScreen(Screen::MENU);
      break;
    case Screen::CALC:
      enterScreen(Screen::APPS);
      break;
    case Screen::BREAKOUT:
    case Screen::CARDODGE:
      enterScreen(Screen::GAMES);
      break;
    case Screen::WATCH:
    case Screen::WALLPAPER:
    default:
      enterScreen(Screen::WATCH);
      break;
  }
}

void UiController::goHome() { enterScreen(Screen::WATCH); }

void UiController::startFaceChange(int8_t direction, uint8_t nextFace) {
  faces_->setFace(nextFace);
  if (lastFrame_) {
    faces_->requestSelector(direction, lastFrame_->buffer);
  }
  state().settings.face = nextFace;
}

void UiController::handleWatch(NavCommand command) {
  const uint8_t current = state().settings.face;
  switch (command) {
    case NavCommand::LEFT: {
      const uint8_t next = (current + FACE_COUNT - 1) % FACE_COUNT;
      startFaceChange(-1, next);
      scheduleSave();
      break;
    }
    case NavCommand::RIGHT: {
      const uint8_t next = (current + 1) % FACE_COUNT;
      startFaceChange(1, next);
      scheduleSave();
      break;
    }
    case NavCommand::SELECT:
      enterScreen(Screen::MENU);
      break;
    case NavCommand::BACK:
    case NavCommand::LONG_BACK:
    case NavCommand::NONE:
      break;
  }
}

void UiController::handleMenu(NavCommand command) {
  static const Screen targets[] = {Screen::SETTINGS, Screen::STOPWATCH,
                                   Screen::GAMES,    Screen::ALARMS,
                                   Screen::CONNECTION, Screen::APPS,
                                   Screen::WATCH};
  constexpr uint8_t count = sizeof(targets) / sizeof(targets[0]);
  uint8_t& cursor = state().runtime.cursor;
  if (command == NavCommand::LEFT) {
    cursor = (cursor + count - 1) % count;
  } else if (command == NavCommand::RIGHT) {
    cursor = (cursor + 1) % count;
  } else if (command == NavCommand::SELECT) {
    const Screen target = targets[cursor % count];
    if (target == Screen::WATCH) {
      goHome();
    } else {
      enterScreen(target);
    }
  } else if (command == NavCommand::BACK) {
    goHome();
  }
}

void UiController::handleApps(NavCommand command) {
  static const Screen targets[] = {Screen::STOPWATCH, Screen::CALC,
                                   Screen::TORCH};
  constexpr uint8_t count = 3;
  uint8_t& cursor = state().runtime.cursor;
  if (command == NavCommand::LEFT) {
    cursor = (cursor + count - 1) % count;
  } else if (command == NavCommand::RIGHT) {
    cursor = (cursor + 1) % count;
  } else if (command == NavCommand::SELECT) {
    const Screen target = targets[cursor % count];
    if (target == Screen::TORCH) {
      apps_->prepareTorch();
      display_->setContrastRaw(kTorchContrast);
      torchContrastForced_ = true;
    }
    enterScreen(target);
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::MENU);
  }
}

void UiController::handleGames(NavCommand command) {
  static const Screen targets[] = {Screen::BREAKOUT, Screen::CARDODGE};
  uint8_t& cursor = state().runtime.cursor;
  if (command == NavCommand::LEFT) {
    cursor = (cursor + 1) % 2;
  } else if (command == NavCommand::RIGHT) {
    cursor = (cursor + 1) % 2;
  } else if (command == NavCommand::SELECT) {
    enterScreen(targets[cursor % 2]);
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::MENU);
  }
}

void UiController::handleSettings(NavCommand command) {
  uint8_t& cursor = state().runtime.cursor;
  if (command == NavCommand::LEFT) {
    cursor = (cursor + 4) % 5;
  } else if (command == NavCommand::RIGHT) {
    cursor = (cursor + 1) % 5;
  } else if (command == NavCommand::SELECT) {
    switch (cursor % 5) {
      case 0:
        enterScreen(Screen::SETTIME);
        break;
      case 1:
        sleepSelectorStart_ = millis();
        sleepSpinStart_ = millis();
        sleepValueAnimating_ = false;
        enterScreen(Screen::SLEEPSET, 1);
        break;
      case 2:
        enterScreen(Screen::DIAG);
        break;
      case 3:
        enterScreen(Screen::DISPSET);
        break;
      default:
        enterScreen(Screen::MENU);
        break;
    }
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::MENU);
  }
}

void UiController::handleSleepSet(NavCommand command) {
  uint8_t& mode = state().settings.sleepMode;
  if (command == NavCommand::LEFT || command == NavCommand::RIGHT) {
    const int next = (static_cast<int>(mode) +
                      (command == NavCommand::LEFT ? 5 : 1)) %
                     6;
    mode = static_cast<uint8_t>(next);
    const uint32_t now = millis();
    sleepScrollDir_ = command == NavCommand::RIGHT ? 1 : -1;
    sleepSelectorStart_ = now;
    sleepSpinStart_ = now;
    sleepValueAnimating_ = true;
    if (mode == 5) {
      wakeDisplay();
    }
    scheduleSave();
  } else if (command == NavCommand::SELECT) {
    enterScreen(Screen::SETTINGS, 1);
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::SETTINGS);
  }
}

void UiController::handleDisplaySet(NavCommand command) {
  uint8_t& cursor = state().runtime.cursor;
  if (command == NavCommand::LEFT) {
    cursor = (cursor + 3) % 4;
  } else if (command == NavCommand::RIGHT) {
    cursor = (cursor + 1) % 4;
  } else if (command == NavCommand::SELECT) {
    switch (cursor % 4) {
      case 0:
        setBrightness((state().settings.brightness + 1) % 4);
        break;
      case 1:
        setInvert(!state().settings.invert);
        break;
      case 2:
        setShowFps(!state().settings.showFps);
        break;
      default:
        enterScreen(Screen::SETTINGS);
        break;
    }
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::SETTINGS);
  }
}

void UiController::handleAlarms(NavCommand command) {
  if (command == NavCommand::LEFT) {
    state().settings.alarmHour =
        static_cast<uint8_t>((state().settings.alarmHour + 1) % 24);
    scheduleSave();
  } else if (command == NavCommand::RIGHT) {
    state().settings.alarmMinute =
        static_cast<uint8_t>((state().settings.alarmMinute + 1) % 60);
    scheduleSave();
  } else if (command == NavCommand::SELECT) {
    state().settings.alarmEnabled = !state().settings.alarmEnabled;
    if (!state().settings.alarmEnabled) {
      stopAlarmFlash();
    }
    alarmMinuteKey_ = -1;
    scheduleSave();
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::MENU);
  }
}

void UiController::handleTimeSet(NavCommand command) {
  if (command == NavCommand::LEFT || command == NavCommand::RIGHT) {
    const int8_t delta = command == NavCommand::RIGHT ? 1 : -1;
    clock_->adjustLocalField(state().runtime.timeField, delta);
    scheduleSave();
  } else if (command == NavCommand::SELECT) {
    state().runtime.timeField++;
    if (state().runtime.timeField >= 5) {
      state().runtime.timeField = 0;
      // The RTC, if present, was already written by ClockManager. Persisting
      // the completed edit here mirrors the original complete-edit behaviour.
      saveNow();
    }
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::SETTINGS);
  }
}

void UiController::handleStopwatch(NavCommand command) {
  if (command == NavCommand::LEFT || command == NavCommand::SELECT) {
    apps_->handle(Screen::STOPWATCH, command);
  } else if (command == NavCommand::RIGHT || command == NavCommand::BACK) {
    enterScreen(Screen::MENU);
  }
}

void UiController::handleCalculator(NavCommand command) {
  if (command == NavCommand::LEFT || command == NavCommand::RIGHT ||
      command == NavCommand::SELECT) {
    apps_->handle(Screen::CALC, command);
  } else if (command == NavCommand::BACK) {
    enterScreen(Screen::APPS);
  }
}

void UiController::handleTorch(NavCommand command) {
  if (command == NavCommand::SELECT) {
    apps_->handle(Screen::TORCH, command);
  } else {
    goBack();
  }
}

void UiController::handleBreakout(NavCommand command) {
  if (command == NavCommand::LEFT || command == NavCommand::RIGHT) {
    apps_->handle(Screen::BREAKOUT, command);
  } else if (command == NavCommand::SELECT ||
             command == NavCommand::BACK) {
    enterScreen(Screen::GAMES);
  }
}

void UiController::handleCarDodge(NavCommand command) {
  if (command == NavCommand::LEFT || command == NavCommand::RIGHT) {
    apps_->handle(Screen::CARDODGE, command);
  } else if (command == NavCommand::SELECT ||
             command == NavCommand::BACK) {
    enterScreen(Screen::GAMES);
  }
}

void UiController::dispatch(NavCommand command) {
  if (command == NavCommand::NONE) {
    return;
  }
  wakeDisplay();

  if (command == NavCommand::LONG_BACK) {
    goHome();
    return;
  }

  switch (state().runtime.screen) {
    case Screen::WATCH:
      handleWatch(command);
      break;
    case Screen::MENU:
      handleMenu(command);
      break;
    case Screen::APPS:
      handleApps(command);
      break;
    case Screen::GAMES:
      handleGames(command);
      break;
    case Screen::SETTINGS:
      handleSettings(command);
      break;
    case Screen::SLEEPSET:
      handleSleepSet(command);
      break;
    case Screen::DISPSET:
      handleDisplaySet(command);
      break;
    case Screen::ALARMS:
      handleAlarms(command);
      break;
    case Screen::SETTIME:
      handleTimeSet(command);
      break;
    case Screen::STOPWATCH:
      handleStopwatch(command);
      break;
    case Screen::CALC:
      handleCalculator(command);
      break;
    case Screen::TORCH:
      handleTorch(command);
      break;
    case Screen::BREAKOUT:
      handleBreakout(command);
      break;
    case Screen::CARDODGE:
      handleCarDodge(command);
      break;
    case Screen::DIAG:
      if (command == NavCommand::SELECT) {
        enterScreen(Screen::ABOUT);
      } else if (command == NavCommand::BACK) {
        enterScreen(Screen::SETTINGS);
      }
      break;
    case Screen::ABOUT:
      enterScreen(Screen::SETTINGS);
      break;
    case Screen::CONNECTION:
      if (command == NavCommand::BACK) {
        enterScreen(Screen::MENU);
      }
      break;
    case Screen::WALLPAPER:
      if (command == NavCommand::BACK || command == NavCommand::SELECT) {
        enterScreen(Screen::WATCH);
      }
      break;
    default:
      enterScreen(Screen::WATCH);
      break;
  }
}

bool UiController::setWatchFace(uint8_t index) {
  if (index >= FACE_COUNT) {
    return false;
  }
  wakeDisplay();

  if (state().runtime.screen == Screen::WATCH) {
    if (index != state().settings.face || faces_->face() != index) {
      int delta = static_cast<int>(index) - static_cast<int>(state().settings.face);
      if (delta > FACE_COUNT / 2) {
        delta -= FACE_COUNT;
      } else if (delta < -(FACE_COUNT / 2)) {
        delta += FACE_COUNT;
      }
      startFaceChange(delta >= 0 ? 1 : -1, index);
      scheduleSave();
    }
  } else {
    faces_->setFace(index);
    enterScreen(Screen::WATCH);
    state().settings.face = index;
    scheduleSave();
  }
  markInteraction();
  return true;
}

bool UiController::setBrightness(uint8_t level) {
  if (level > 3) {
    return false;
  }
  wakeDisplay();
  state().settings.brightness = level;
  if (torchContrastForced_) {
    display_->setContrastRaw(kTorchContrast);
  } else {
    display_->setContrastLevel(level);
  }
  scheduleSave();
  markInteraction();
  return true;
}

bool UiController::setInvert(bool enabled) {
  wakeDisplay();
  state().settings.invert = enabled;
  if (alarmFlashing_) {
    alarmBaseInvert_ = enabled;
    display_->setInverted(enabled ^ alarmFlashPhase_);
  } else {
    display_->setInverted(enabled);
  }
  scheduleSave();
  markInteraction();
  return true;
}

bool UiController::setShowFps(bool enabled) {
  wakeDisplay();
  state().settings.showFps = enabled;
  scheduleSave();
  markInteraction();
  return true;
}

bool UiController::setSleepMode(uint8_t mode) {
  if (mode > 5) {
    return false;
  }
  wakeDisplay();
  state().settings.sleepMode = mode;
  if (mode == 5) {
    wakeDisplay();
  }
  scheduleSave();
  markInteraction();
  return true;
}

bool UiController::setAlarm(bool enabled, uint8_t hour, uint8_t minute) {
  if (hour > 23 || minute > 59) {
    return false;
  }
  wakeDisplay();
  state().settings.alarmEnabled = enabled;
  state().settings.alarmHour = hour;
  state().settings.alarmMinute = minute;
  alarmMinuteKey_ = -1;
  if (!enabled) {
    stopAlarmFlash();
  }
  scheduleSave();
  markInteraction();
  return true;
}

bool UiController::applyTimeFromEpoch(uint32_t epoch, int16_t tzOffsetMinutes) {
  if (!clock_->setFromEpoch(epoch, tzOffsetMinutes)) {
    return false;
  }
  wakeDisplay();
  state().settings.tzOffsetMinutes = tzOffsetMinutes;
  scheduleSave();
  markInteraction();
  return true;
}

bool UiController::applyLocalTime(uint16_t year, uint8_t month, uint8_t day,
                                  uint8_t hour, uint8_t minute,
                                  uint8_t second) {
  if (!clock_->setFromLocal(year, month, day, hour, minute, second)) {
    return false;
  }
  wakeDisplay();
  scheduleSave();
  markInteraction();
  return true;
}

bool UiController::openScreenByName(const char* name) {
  if (!name) {
    return false;
  }
  struct Entry {
    const char* name;
    Screen screen;
  };
  static const Entry kEntries[] = {
      {"WATCH", Screen::WATCH},
      {"MENU", Screen::MENU},
      {"APPS", Screen::APPS},
      {"GAMES", Screen::GAMES},
      {"ALARMS", Screen::ALARMS},
      {"SETTINGS", Screen::SETTINGS},
      {"DIAG", Screen::DIAG},
      {"DIAGNOSTICS", Screen::DIAG},
      {"STOPWATCH", Screen::STOPWATCH},
      {"CALC", Screen::CALC},
      {"CALCULATOR", Screen::CALC},
      {"TORCH", Screen::TORCH},
      {"BREAKOUT", Screen::BREAKOUT},
      {"CARDODGE", Screen::CARDODGE},
      {"CAR DODGE", Screen::CARDODGE},
      {"SETTIME", Screen::SETTIME},
      {"TIME & DATE", Screen::SETTIME},
      {"SLEEPSET", Screen::SLEEPSET},
      {"SLEEP", Screen::SLEEPSET},
      {"DISPSET", Screen::DISPSET},
      {"DISPLAY", Screen::DISPSET},
      {"ABOUT", Screen::ABOUT},
      {"CONNECTION", Screen::CONNECTION},
      {"CONNECT", Screen::CONNECTION},
      {"WALLPAPER", Screen::WALLPAPER},
  };

  for (size_t i = 0; i < sizeof(kEntries) / sizeof(kEntries[0]); i++) {
    if (strcmp(name, kEntries[i].name) != 0) {
      continue;
    }
    wakeDisplay();
    if (kEntries[i].screen == Screen::TORCH) {
      apps_->prepareTorch();
      display_->setContrastRaw(kTorchContrast);
      torchContrastForced_ = true;
    }
    if (kEntries[i].screen == Screen::WALLPAPER) {
      return showWallpaper();
    }
    enterScreen(kEntries[i].screen);
    markInteraction();
    return true;
  }
  return false;
}

bool UiController::stopwatchAction(const char* action) {
  if (!apps_->setStopwatchAction(action)) {
    return false;
  }
  wakeDisplay();
  return true;
}

bool UiController::stopwatchRunning() const {
  return apps_ && apps_->stopwatchRunning();
}

uint32_t UiController::stopwatchElapsedMs() const {
  return apps_ ? apps_->stopwatchElapsedMs() : 0;
}

bool UiController::showWallpaper() {
  if (!storage_ || !storage_->loadWallpaper(wallpaper_, WALLPAPER_BYTES)) {
    return false;
  }
  wallpaperLoaded_ = true;
  wakeDisplay();
  enterScreen(Screen::WALLPAPER);
  markInteraction();
  return true;
}

void UiController::clearWallpaper() {
  if (storage_) {
    storage_->clearWallpaper();
  }
  wallpaperLoaded_ = false;
  memset(wallpaper_, 0, sizeof(wallpaper_));
  if (state().runtime.screen == Screen::WALLPAPER) {
    enterScreen(Screen::WATCH);
  }
  markInteraction();
}

bool UiController::wallpaperVisible() const {
  return state().runtime.screen == Screen::WALLPAPER;
}

bool UiController::wallpaperStored() {
  return storage_ && storage_->hasWallpaper();
}

void UiController::noteExternalSettingsChange() {
  scheduleSave();
  markInteraction();
}

void UiController::drawAlarms(Graphics& gfx) {
  gfx.originalCenter("ALARMS", 0);
  char b[28];
  snprintf(b, sizeof(b), "%c %02u:%02u MTWTFSS",
           state().settings.alarmEnabled ? 'X' : '.',
           static_cast<unsigned>(state().settings.alarmHour),
           static_cast<unsigned>(state().settings.alarmMinute));
  gfx.originalText(b, 7, 14);
  gfx.originalText(state().settings.alarmEnabled ? "ALARM ENABLED"
                                                  : "ALARM DISABLED",
                   7, 28);
  gfx.originalCenter("VISUAL FLASH ONLY", 40);
  gfx.originalText("HOUR", 0, 56);
  gfx.originalText("ON OFF", 43, 56);
  gfx.originalText("MIN", 107, 56);
}

void UiController::drawTimeSet(Graphics& gfx) {
  static const char* const fields[] = {"HOUR", "MINUTE", "DAY", "MONTH",
                                       "YEAR"};
  gfx.originalCenter("TIME & DATE", 0);
  const ClockTime t = clock_->now();
  char b[28];
  snprintf(b, sizeof(b), "%02u:%02u:%02u", static_cast<unsigned>(t.hour),
           static_cast<unsigned>(t.minute), static_cast<unsigned>(t.second));
  gfx.originalCenter(b, 16);
  snprintf(b, sizeof(b), "%02u/%02u/%04u", static_cast<unsigned>(t.day),
           static_cast<unsigned>(t.month), static_cast<unsigned>(t.year));
  gfx.originalCenter(b, 29);
  snprintf(b, sizeof(b), "> %s",
           fields[state().runtime.timeField % 5]);
  gfx.originalCenter(b, 43);
  gfx.originalText("DOWN", 0, 56);
  gfx.originalText("NEXT", 50, 56);
  gfx.originalText("UP", 114, 56);
}

void UiController::drawSleepSet(Graphics& gfx) {
  gfx.originalText("SLEEP", 0, 0);
  const uint8_t mode = state().settings.sleepMode;
  if (mode == 5) {
    gfx.text("ALWAYS", 12, 16, 2);
    gfx.text("ON", 24, 39, 3);
  } else {
    const char* value = sleepModeName(mode);
    const int width = static_cast<int>(strlen(value)) * 12;
    gfx.text(value, (73 - width) / 2, 23, 3);
  }
  gfx.originalText("SAVE", 20, 56);
  drawSleepSelector(gfx);
}

void UiController::drawSleepSelector(Graphics& gfx) {
  if (!sleepSelectorStart_) {
    return;
  }
  constexpr uint32_t kSlideMs = 173;
  constexpr uint32_t kHoldMs = 600;
  constexpr uint32_t kEndMs = 900;
  const uint32_t age = millis() - sleepSelectorStart_;
  if (age >= kEndMs) {
    sleepSelectorStart_ = 0;
    sleepValueAnimating_ = false;
    return;
  }

  constexpr int cx = 135;
  constexpr int cy = 32;
  constexpr int maxR = 62;
  const int splitX = cx - maxR;
  float slideT = min(1.0f, static_cast<float>(age) / kSlideMs);
  slideT = slideT * slideT * (3.0f - 2.0f * slideT);

  int r = maxR;
  if (age > kHoldMs) {
    r = maxR - static_cast<int>(((age - kHoldMs) * maxR) / (kEndMs - kHoldMs));
  }
  r = max(1, r);

  for (int y = max(0, cy - r + 1); y < min(64, cy + r); y++) {
    for (int x = max(splitX + 1, cx - r + 1); x < 128; x++) {
      if ((x - cx) * (x - cx) + (y - cy) * (y - cy) < (r - 1) * (r - 1)) {
        gfx.px(x, y, false);
      }
    }
  }
  gfx.circle(cx, cy, r);

  if (r > 18) {
    const int scroll =
        sleepValueAnimating_
            ? lroundf(sleepScrollDir_ * 13.0f * (1.0f - slideT))
            : 0;
    for (int rel = -2; rel <= 2; rel++) {
      const int y = 30 + rel * 13 + scroll;
      const int midY = y + 2;
      const int dy = midY - cy;
      const int inside = (r - 3) * (r - 3) - dy * dy;
      if (inside <= 0) {
        continue;
      }
      const int x = cx - static_cast<int>(sqrtf(inside)) + 14;
      const uint8_t index =
          static_cast<uint8_t>((state().settings.sleepMode + rel + 6) % 6);
      gfx.arcText(sleepModeName(index), x, y, cx, cy, r - 2);
    }
    const uint32_t spinAge = millis() - sleepSpinStart_;
    const float angle = spinAge < 127 ? spinAge * 0.137f : 0.0f;
    gfx.arcTriangle(82, 32, angle, cx, cy, r - 2);
  }
}

void UiController::drawDiagnostics(Graphics& gfx) {
  gfx.originalCenter("DIAGNOSTICS", 0);
  char b[32];
  gfx.originalText("> MCU  ESP8266", 0, 9);
  gfx.originalText("  OLED SSD1306", 0, 17);
  snprintf(b, sizeof(b), "  RTC 0X68 %s",
           (clock_->rtcPresent() && clock_->rtcTimeValid()) ? "OK" : "MISS");
  gfx.originalText(b, 0, 25);
  snprintf(b, sizeof(b), "  WIFI %s",
           wifi_->staConnected()
               ? "AP+STA OK"
               : (wifi_->staConfigured() ? "AP+STA WAIT" : "AP ONLY"));
  gfx.originalText(b, 0, 33);
  snprintf(b, sizeof(b), "  HEAP %uK",
           static_cast<unsigned>(ESP.getFreeHeap() / 1024));
  gfx.originalText(b, 0, 41);
  snprintf(b, sizeof(b), "  FW %s", FW_SHORT_VERSION);
  gfx.originalText(b, 0, 49);
}

void UiController::drawAbout(Graphics& gfx) {
  gfx.originalCenter("ABOUT", 0);
  gfx.originalCenter("N|WATCH ESP8266", 12);
  gfx.originalCenter("ZAK KEMBLE", 24);
  gfx.originalCenter("HUY VECTOR C3", 36);
  gfx.originalCenter("GPL V3", 48);
}

void UiController::drawConnection(Graphics& gfx) {
  gfx.originalCenter("CONNECTION", 0);
  gfx.originalText("AP  N-WATCH", 0, 10);
  char b[32];
  snprintf(b, sizeof(b), "    %s", wifi_->apIP().toString().c_str());
  gfx.originalText(b, 0, 19);
  snprintf(b, sizeof(b), "STA %s", wifi_->staStatusText());
  gfx.originalText(b, 0, 28);
  if (wifi_->staConnected()) {
    snprintf(b, sizeof(b), "    %s", wifi_->staIP().toString().c_str());
  } else {
    snprintf(b, sizeof(b), "    NOT CONNECTED");
  }
  gfx.originalText(b, 0, 37);
  gfx.originalText("BT  UNSUPPORTED", 0, 46);
  gfx.originalText("WEB 192.168.4.1", 0, 55);
}

void UiController::drawWallpaperScreen(Graphics& gfx) {
  if (wallpaperLoaded_) {
    gfx.copyFrom(wallpaper_, WALLPAPER_BYTES);
    return;
  }
  gfx.originalCenter("WALLPAPER", 8);
  gfx.originalCenter("NO UPLOAD", 22);
  gfx.originalCenter("USE THE WEB TAB", 34);
}

void UiController::drawFps(Graphics& gfx) {
  if (!measuredFps_) {
    return;
  }
  char b[8];
  snprintf(b, sizeof(b), "%uFPS", static_cast<unsigned>(measuredFps_));
  gfx.fillRect(94, 0, 34, 7, false);
  gfx.text(b, 95, 0);
}

void UiController::render(Graphics& gfx) {
  lastFrame_ = &gfx;
  gfx.clear();

  switch (state().runtime.screen) {
    case Screen::WATCH: {
      WatchStatus status;
      status.apActive = wifi_->apActive();
      status.staConfigured = wifi_->staConfigured();
      status.staConnected = wifi_->staConnected();
      status.rtcPresent = clock_->rtcPresent();
      faces_->draw(gfx, clock_->now(), state().settings, state().runtime,
                   status);
      break;
    }
    case Screen::MENU:
      menus_->drawMain(gfx, state().runtime.cursor);
      break;
    case Screen::APPS:
      menus_->drawApps(gfx, state().runtime.cursor);
      break;
    case Screen::GAMES:
      menus_->drawStringList(gfx, "GAMES", kGameItems, 2,
                             state().runtime.cursor);
      break;
    case Screen::SETTINGS:
      menus_->drawSettings(gfx, state().runtime.cursor);
      break;
    case Screen::ALARMS:
      drawAlarms(gfx);
      break;
    case Screen::DIAG:
      drawDiagnostics(gfx);
      break;
    case Screen::STOPWATCH:
      apps_->drawStopwatch(gfx, clock_->now());
      break;
    case Screen::CALC:
      apps_->drawCalculator(gfx);
      break;
    case Screen::TORCH:
      apps_->drawTorch(gfx);
      break;
    case Screen::BREAKOUT:
      apps_->drawBreakout(gfx);
      break;
    case Screen::CARDODGE:
      apps_->drawCarDodge(gfx);
      break;
    case Screen::SETTIME:
      drawTimeSet(gfx);
      break;
    case Screen::SLEEPSET:
      drawSleepSet(gfx);
      break;
    case Screen::DISPSET:
      menus_->drawDisplay(gfx, state().runtime.cursor,
                          state().settings.brightness,
                          state().settings.showFps);
      break;
    case Screen::ABOUT:
      drawAbout(gfx);
      break;
    case Screen::CONNECTION:
      drawConnection(gfx);
      break;
    case Screen::WALLPAPER:
      drawWallpaperScreen(gfx);
      break;
  }

  if (state().settings.showFps) {
    drawFps(gfx);
  }

  const uint32_t now = millis();
  fpsFrames_++;
  const uint32_t elapsed = now - fpsWindowStart_;
  if (elapsed >= 1000UL) {
    uint32_t fps = (static_cast<uint32_t>(fpsFrames_) * 1000UL) / elapsed;
    if (fps > 99) {
      fps = 99;
    }
    measuredFps_ = static_cast<uint8_t>(fps);
    fpsFrames_ = 0;
    fpsWindowStart_ = now;
  }
}

}  // namespace nw
