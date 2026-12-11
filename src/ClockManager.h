/*
 * Software clock with an optional DS3231 adapter.
 *
 * No RTC is installed on the current board. The software clock is authoritative
 * until a DS3231 is detected at 0x68; if one is later fitted it becomes the
 * persistent source and the browser time endpoint writes it.
 */
#pragma once

#include <Arduino.h>

#include "AppState.h"

namespace nw {

struct ClockTime {
  uint16_t year = 2024;
  uint8_t month = 10;
  uint8_t day = 1;
  uint8_t hour = 12;
  uint8_t minute = 0;
  uint8_t second = 0;
  uint8_t dayOfWeekMon = 1;   // 0 = Monday
  uint8_t dayOfWeekSun = 2;   // 0 = Sunday
};

class ClockManager {
 public:
  void begin(const Settings& settings);
  void tick();

  ClockTime now() const;
  uint32_t epochNow() const;
  int16_t tzOffsetMinutes() const { return tzOffsetMinutes_; }

  // Browser clock sync: real Unix seconds plus minutes east of UTC.
  bool setFromEpoch(uint32_t epoch, int16_t tzOffsetMinutes);
  bool setFromLocal(uint16_t year, uint8_t month, uint8_t day, uint8_t hour,
                    uint8_t minute, uint8_t second);
  bool adjustLocalField(uint8_t field, int8_t delta);

  bool rtcPresent() const { return rtcPresent_; }
  bool rtcTimeValid() const { return rtcTimeValid_; }

  static bool dateTimeValid(uint16_t year, uint8_t month, uint8_t day, uint8_t hour,
                            uint8_t minute, uint8_t second);
  static uint8_t daysInMonth(uint16_t year, uint8_t month);

 private:
  void rebase();
  void detectRtc();
  void serviceRtc();
  bool rtcReadTime(ClockTime& out);
  bool rtcWriteTime(const ClockTime& value);
  bool rtcReadBytes(uint8_t reg, uint8_t* data, uint8_t length);
  bool rtcWriteByte(uint8_t reg, uint8_t value);
  uint32_t localEpoch(uint16_t year, uint8_t month, uint8_t day, uint8_t hour,
                      uint8_t minute, uint8_t second) const;
  ClockTime fromEpoch(uint32_t epoch) const;

  uint32_t baseEpoch_ = 0;
  uint32_t baseMillis_ = 0;
  int16_t tzOffsetMinutes_ = 0;
  bool rtcPresent_ = false;
  bool rtcTimeValid_ = false;
  uint32_t lastRtcPoll_ = 0;
  uint32_t lastRtcDetect_ = 0;
  uint32_t lastRebase_ = 0;
};

}  // namespace nw
