/*
 * Central UI state machine and the single navigation dispatcher.
 *
 * Phone controls, future wired buttons and HTTP actions all enter through
 * dispatch()/the public setting helpers, so the OLED and the dashboard can
 * never disagree about which menu screen is open.
 */
#pragma once

#include <Arduino.h>

#include "AppConfig.h"
#include "AppState.h"
#include "Graphics.h"

namespace nw {

class Apps;
class ClockManager;
class DisplayManager;
class MenuRenderer;
class StorageManager;
class WatchFaces;
class WiFiManager;

class UiController {
 public:
  void begin(DisplayManager& display, StorageManager& storage, ClockManager& clock,
             WiFiManager& wifi, WatchFaces& faces, MenuRenderer& menus, Apps& apps);

  // The only navigation entry point. Both InputManager and the HTTP server call
  // this method.
  void dispatch(NavCommand command);
  void tick();
  void render(Graphics& gfx);

  bool setWatchFace(uint8_t index);
  bool applyTimeFromEpoch(uint32_t epoch, int16_t tzOffsetMinutes);
  bool applyLocalTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour,
                      uint8_t minute, uint8_t second);

  bool setBrightness(uint8_t level);
  bool setInvert(bool enabled);
  bool setShowFps(bool enabled);
  bool setSleepMode(uint8_t mode);
  bool setAlarm(bool enabled, uint8_t hour, uint8_t minute);

  bool openScreenByName(const char* name);
  bool stopwatchAction(const char* action);
  bool showWallpaper();
  void clearWallpaper();
  bool wallpaperVisible() const;
  bool wallpaperStored();

  // Used by the HTTP layer after changing credentials or other persisted
  // values directly on state().settings.
  void noteExternalSettingsChange();
  void markInteraction();
  void wakeDisplay();

  Screen screen() const { return state().runtime.screen; }
  bool displayAsleep() const { return state().runtime.displayAsleep; }
  bool alarmFlashing() const { return alarmFlashing_; }
  uint8_t measuredFps() const { return measuredFps_; }
  bool stopwatchRunning() const;
  uint32_t stopwatchElapsedMs() const;

 private:
  void goBack();
  void goHome();
  void enterScreen(Screen next, uint8_t cursor = 0);
  void startFaceChange(int8_t direction, uint8_t nextFace);
  void handleWatch(NavCommand command);
  void handleMenu(NavCommand command);
  void handleApps(NavCommand command);
  void handleGames(NavCommand command);
  void handleSettings(NavCommand command);
  void handleSleepSet(NavCommand command);
  void handleDisplaySet(NavCommand command);
  void handleAlarms(NavCommand command);
  void handleTimeSet(NavCommand command);
  void handleStopwatch(NavCommand command);
  void handleCalculator(NavCommand command);
  void handleTorch(NavCommand command);
  void handleBreakout(NavCommand command);
  void handleCarDodge(NavCommand command);

  void drawAlarms(Graphics& gfx);
  void drawTimeSet(Graphics& gfx);
  void drawSleepSet(Graphics& gfx);
  void drawSleepSelector(Graphics& gfx);
  void drawDiagnostics(Graphics& gfx);
  void drawAbout(Graphics& gfx);
  void drawConnection(Graphics& gfx);
  void drawWallpaperScreen(Graphics& gfx);
  void drawFps(Graphics& gfx);

  void serviceAlarm();
  void serviceSleep();
  void startAlarmFlash();
  void stopAlarmFlash();
  void restoreTorchContrast();
  void scheduleSave();
  void saveNow();
  void flushSaveIfDue();

  DisplayManager* display_ = nullptr;
  StorageManager* storage_ = nullptr;
  ClockManager* clock_ = nullptr;
  WiFiManager* wifi_ = nullptr;
  WatchFaces* faces_ = nullptr;
  MenuRenderer* menus_ = nullptr;
  Apps* apps_ = nullptr;

  Graphics* lastFrame_ = nullptr;
  uint8_t wallpaper_[WALLPAPER_BYTES] = {0};
  bool wallpaperLoaded_ = false;
  bool torchContrastForced_ = false;

  bool dirty_ = false;
  uint32_t dirtySince_ = 0;
  uint32_t lastPeriodicSave_ = 0;

  uint32_t fpsWindowStart_ = 0;
  uint16_t fpsFrames_ = 0;
  uint8_t measuredFps_ = 0;

  int32_t alarmMinuteKey_ = -1;
  bool alarmFlashing_ = false;
  bool alarmBaseInvert_ = false;
  bool alarmFlashPhase_ = false;
  uint32_t alarmLastToggle_ = 0;
  uint32_t alarmStartedAt_ = 0;

  uint32_t sleepSelectorStart_ = 0;
  uint32_t sleepSpinStart_ = 0;
  int8_t sleepScrollDir_ = 1;
  bool sleepValueAnimating_ = false;
};

}  // namespace nw
