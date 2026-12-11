/*
 * Versioned EEPROM settings plus fixed-path LittleFS wallpaper storage.
 *
 * EEPROM is used for the tiny settings record because ESP8266's EEPROM
 * emulation gives us a compact, bounds-checked image without pulling in ESP32
 * Preferences/NVS. User uploads live in LittleFS, not in the original face
 * assets.
 */
#pragma once

#include <Arduino.h>

#include "AppState.h"

namespace nw {

class StorageManager {
 public:
  bool begin();
  bool load(Settings& settings);
  bool save(const Settings& settings);

  bool filesystemMounted() const { return fsMounted_; }
  bool hasWallpaper();
  bool saveWallpaper(const uint8_t* data, size_t length);
  bool loadWallpaper(uint8_t* destination, size_t length);
  bool clearWallpaper();

  size_t settingsImageSize() const;
  const uint8_t* lastSavedImage() const { return lastSaved_; }
  bool lastSavedImageValid() const { return lastSavedValid_; }

 private:
  bool encode(const Settings& settings, uint8_t* image) const;
  bool decode(const uint8_t* image, Settings& settings) const;
  void sanitize(Settings& settings) const;
  static uint16_t crc16(const uint8_t* data, size_t length);

  bool fsMounted_ = false;
  uint8_t lastSaved_[256] = {0};
  bool lastSavedValid_ = false;
};

}  // namespace nw
