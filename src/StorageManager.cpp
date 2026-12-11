#include "StorageManager.h"

#include <EEPROM.h>
#include <LittleFS.h>
#include <string.h>

#include "AppConfig.h"

namespace nw {
namespace {

constexpr uint32_t kMagic = 0x4E575431UL;  // "NWT1" little-endian
constexpr uint8_t kVersion = 1;
constexpr size_t kEepromBytes = 256;
constexpr size_t kHeaderBytes = 7;
constexpr size_t kPayloadBytes = 110;
constexpr size_t kCrcBytes = 2;
constexpr size_t kImageBytes = kHeaderBytes + kPayloadBytes + kCrcBytes;
constexpr size_t kOffsetFace = 0;
constexpr size_t kOffsetBrightness = 1;
constexpr size_t kOffsetSleep = 2;
constexpr size_t kOffsetFlags = 3;
constexpr size_t kOffsetAlarmHour = 4;
constexpr size_t kOffsetAlarmMinute = 5;
constexpr size_t kOffsetEpoch = 6;
constexpr size_t kOffsetTz = 10;
constexpr size_t kOffsetSsid = 12;
constexpr size_t kOffsetPass = 45;

constexpr uint8_t kFlagInvert = 1 << 0;
constexpr uint8_t kFlagFps = 1 << 1;
constexpr uint8_t kFlagAlarm = 1 << 2;

uint16_t readU16(const uint8_t* data) {
  return static_cast<uint16_t>(data[0]) | (static_cast<uint16_t>(data[1]) << 8);
}

uint32_t readU32(const uint8_t* data) {
  return static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) |
         (static_cast<uint32_t>(data[2]) << 16) |
         (static_cast<uint32_t>(data[3]) << 24);
}

void writeU16(uint8_t* data, uint16_t value) {
  data[0] = value & 0xFF;
  data[1] = (value >> 8) & 0xFF;
}

void writeU32(uint8_t* data, uint32_t value) {
  data[0] = value & 0xFF;
  data[1] = (value >> 8) & 0xFF;
  data[2] = (value >> 16) & 0xFF;
  data[3] = (value >> 24) & 0xFF;
}

}  // namespace

bool StorageManager::begin() {
  EEPROM.begin(kEepromBytes);
  fsMounted_ = LittleFS.begin();
  if (!fsMounted_) {
    Serial.println("[FS] LittleFS mount failed; wallpaper upload disabled");
  } else {
    FSInfo info;
    if (LittleFS.info(info)) {
      Serial.printf("[FS] LittleFS mounted, %u of %u bytes used\r\n",
                    static_cast<unsigned>(info.usedBytes),
                    static_cast<unsigned>(info.totalBytes));
    } else {
      Serial.println("[FS] LittleFS mounted (size unknown)");
    }
  }
  return true;
}

uint16_t StorageManager::crc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < length; i++) {
    crc ^= static_cast<uint16_t>(data[i]) << 8;
    for (uint8_t bit = 0; bit < 8; bit++) {
      crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021)
                           : static_cast<uint16_t>(crc << 1);
    }
  }
  return crc;
}

size_t StorageManager::settingsImageSize() const { return kImageBytes; }

void StorageManager::sanitize(Settings& settings) const {
  settings.face %= FACE_COUNT;
  settings.brightness %= 4;
  settings.sleepMode = min(settings.sleepMode, static_cast<uint8_t>(5));
  settings.alarmHour %= 24;
  settings.alarmMinute %= 60;
  settings.tzOffsetMinutes = constrain(settings.tzOffsetMinutes, -720, 840);
  settings.staSsid[sizeof(settings.staSsid) - 1] = 0;
  settings.staPass[sizeof(settings.staPass) - 1] = 0;
}

bool StorageManager::encode(const Settings& input, uint8_t* image) const {
  if (!image) {
    return false;
  }
  Settings settings = input;
  sanitize(settings);
  memset(image, 0, kEepromBytes);
  writeU32(image, kMagic);
  image[4] = kVersion;
  writeU16(image + 5, static_cast<uint16_t>(kPayloadBytes));
  uint8_t* p = image + kHeaderBytes;
  p[kOffsetFace] = settings.face;
  p[kOffsetBrightness] = settings.brightness;
  p[kOffsetSleep] = settings.sleepMode;
  p[kOffsetFlags] = (settings.invert ? kFlagInvert : 0) |
                    (settings.showFps ? kFlagFps : 0) |
                    (settings.alarmEnabled ? kFlagAlarm : 0);
  p[kOffsetAlarmHour] = settings.alarmHour;
  p[kOffsetAlarmMinute] = settings.alarmMinute;
  writeU32(p + kOffsetEpoch, static_cast<uint32_t>(settings.savedEpoch));
  writeU16(p + kOffsetTz, static_cast<uint16_t>(settings.tzOffsetMinutes));
  memcpy(p + kOffsetSsid, settings.staSsid, sizeof(settings.staSsid));
  memcpy(p + kOffsetPass, settings.staPass, sizeof(settings.staPass));
  const uint16_t crc = crc16(p, kPayloadBytes);
  writeU16(image + kHeaderBytes + kPayloadBytes, crc);
  return true;
}

bool StorageManager::decode(const uint8_t* image, Settings& settings) const {
  if (!image || readU32(image) != kMagic || image[4] != kVersion ||
      readU16(image + 5) != kPayloadBytes) {
    return false;
  }
  const uint8_t* p = image + kHeaderBytes;
  const uint16_t expectedCrc = readU16(image + kHeaderBytes + kPayloadBytes);
  if (crc16(p, kPayloadBytes) != expectedCrc) {
    return false;
  }

  settings = Settings();
  settings.face = p[kOffsetFace];
  settings.brightness = p[kOffsetBrightness];
  settings.sleepMode = p[kOffsetSleep];
  settings.invert = (p[kOffsetFlags] & kFlagInvert) != 0;
  settings.showFps = (p[kOffsetFlags] & kFlagFps) != 0;
  settings.alarmEnabled = (p[kOffsetFlags] & kFlagAlarm) != 0;
  settings.alarmHour = p[kOffsetAlarmHour];
  settings.alarmMinute = p[kOffsetAlarmMinute];
  settings.savedEpoch = readU32(p + kOffsetEpoch);
  settings.tzOffsetMinutes = static_cast<int16_t>(readU16(p + kOffsetTz));
  memcpy(settings.staSsid, p + kOffsetSsid, sizeof(settings.staSsid));
  memcpy(settings.staPass, p + kOffsetPass, sizeof(settings.staPass));
  sanitize(settings);
  return true;
}

bool StorageManager::load(Settings& settings) {
  uint8_t image[kEepromBytes];
  for (size_t i = 0; i < kEepromBytes; i++) {
    image[i] = EEPROM.read(i);
  }
  const bool valid = decode(image, settings);
  if (valid) {
    memcpy(lastSaved_, image, sizeof(lastSaved_));
    lastSavedValid_ = true;
    Serial.println("[STORE] settings record loaded");
  } else {
    settings = Settings();
    lastSavedValid_ = false;
    Serial.println("[STORE] no valid settings record; using defaults");
  }
  return valid;
}

bool StorageManager::save(const Settings& settings) {
  uint8_t image[kEepromBytes];
  encode(settings, image);
  if (lastSavedValid_ && memcmp(image, lastSaved_, kImageBytes) == 0) {
    return true;
  }
  for (size_t i = 0; i < kEepromBytes; i++) {
    EEPROM.write(i, image[i]);
  }
  if (!EEPROM.commit()) {
    Serial.println("[STORE] EEPROM commit failed");
    return false;
  }
  memcpy(lastSaved_, image, sizeof(lastSaved_));
  lastSavedValid_ = true;
  Serial.println("[STORE] settings saved");
  return true;
}

bool StorageManager::hasWallpaper() {
  if (!fsMounted_) {
    return false;
  }
  File file = LittleFS.open(WALLPAPER_PATH, "r");
  if (!file) {
    return false;
  }
  const bool valid = file.size() == WALLPAPER_BYTES;
  file.close();
  return valid;
}

bool StorageManager::saveWallpaper(const uint8_t* data, size_t length) {
  if (!fsMounted_ || !data || length != WALLPAPER_BYTES) {
    return false;
  }
  static const char kTempPath[] = "/wallpaper.tmp";
  if (LittleFS.exists(kTempPath)) {
    LittleFS.remove(kTempPath);
  }
  File file = LittleFS.open(kTempPath, "w");
  if (!file) {
    return false;
  }
  const size_t written = file.write(data, length);
  file.close();
  if (written != WALLPAPER_BYTES) {
    LittleFS.remove(kTempPath);
    return false;
  }
  if (LittleFS.exists(WALLPAPER_PATH)) {
    LittleFS.remove(WALLPAPER_PATH);
  }
  if (!LittleFS.rename(kTempPath, WALLPAPER_PATH)) {
    LittleFS.remove(kTempPath);
    return false;
  }
  return true;
}

bool StorageManager::loadWallpaper(uint8_t* destination, size_t length) {
  if (!fsMounted_ || !destination || length != WALLPAPER_BYTES) {
    return false;
  }
  File file = LittleFS.open(WALLPAPER_PATH, "r");
  if (!file || file.size() != WALLPAPER_BYTES) {
    if (file) {
      file.close();
    }
    return false;
  }
  const size_t read = file.read(destination, length);
  file.close();
  return read == length;
}

bool StorageManager::clearWallpaper() {
  if (!fsMounted_) {
    return false;
  }
  if (LittleFS.exists(WALLPAPER_PATH)) {
    return LittleFS.remove(WALLPAPER_PATH);
  }
  return true;
}

}  // namespace nw
