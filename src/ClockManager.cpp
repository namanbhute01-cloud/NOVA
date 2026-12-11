#include "ClockManager.h"

#include <Wire.h>

#include "AppConfig.h"

namespace nw {
namespace {

constexpr uint32_t kMinValidEpoch = 1704067200UL;  // 2024-01-01T00:00:00Z
constexpr uint32_t kMaxValidEpoch = 4102444799UL;  // 2099-12-31T23:59:59Z
constexpr uint32_t kDefaultEpoch = 1727784000UL;   // 2024-10-01T12:00:00Z

int64_t daysFromCivil(int year, unsigned month, unsigned day) {
  int y = year;
  y -= month <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

void civilFromDays(int64_t z, int& year, unsigned& month, unsigned& day) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  day = doy - (153 * mp + 2) / 5 + 1;
  month = mp + (mp < 10 ? 3 : -9);
  year = y + (month <= 2);
}

uint8_t fromBcd(uint8_t value) { return ((value >> 4) * 10) + (value & 0x0F); }
uint8_t toBcd(uint8_t value) { return ((value / 10) << 4) | (value % 10); }

}  // namespace

void ClockManager::begin(const Settings& settings) {
  tzOffsetMinutes_ = constrain(settings.tzOffsetMinutes, -720, 840);
  if (settings.savedEpoch >= kMinValidEpoch &&
      settings.savedEpoch <= kMaxValidEpoch) {
    baseEpoch_ = settings.savedEpoch;
  } else {
    baseEpoch_ = kDefaultEpoch - static_cast<int32_t>(tzOffsetMinutes_) * 60;
  }
  baseMillis_ = millis();
  lastRebase_ = baseMillis_;
  lastRtcPoll_ = 0;
  lastRtcDetect_ = 0;
  rtcPresent_ = false;
  rtcTimeValid_ = false;

  detectRtc();
  if (rtcPresent_) {
    ClockTime rtcTime;
    if (rtcReadTime(rtcTime)) {
      baseEpoch_ = localEpoch(rtcTime.year, rtcTime.month, rtcTime.day, rtcTime.hour,
                              rtcTime.minute, rtcTime.second);
      baseMillis_ = millis();
      lastRebase_ = baseMillis_;
      rtcTimeValid_ = true;
      Serial.printf("[RTC] DS3231 present at 0x%02X\r\n", RTC_ADDRESS);
    } else {
      rtcTimeValid_ = false;
      Serial.println("[RTC] DS3231 present but time invalid; writing software clock");
      rtcWriteTime(now());
    }
  } else {
    Serial.println("[RTC] no DS3231 at 0x68 - software clock in use");
  }
}

void ClockManager::rebase() {
  const uint32_t nowMillis = millis();
  baseEpoch_ += (nowMillis - baseMillis_) / 1000UL;
  baseMillis_ = nowMillis;
  lastRebase_ = nowMillis;
}

ClockTime ClockManager::now() const {
  uint32_t seconds = baseEpoch_ + (millis() - baseMillis_) / 1000UL;
  return fromEpoch(seconds);
}

uint32_t ClockManager::epochNow() const {
  return baseEpoch_ + (millis() - baseMillis_) / 1000UL;
}

uint32_t ClockManager::localEpoch(uint16_t year, uint8_t month, uint8_t day,
                                  uint8_t hour, uint8_t minute,
                                  uint8_t second) const {
  const int64_t days = daysFromCivil(year, month, day);
  int64_t seconds = days * 86400LL + hour * 3600LL + minute * 60LL + second;
  seconds -= static_cast<int64_t>(tzOffsetMinutes_) * 60LL;
  if (seconds < 0) {
    return kMinValidEpoch;
  }
  return static_cast<uint32_t>(seconds);
}

ClockTime ClockManager::fromEpoch(uint32_t epoch) const {
  int64_t local = static_cast<int64_t>(epoch) +
                  static_cast<int64_t>(tzOffsetMinutes_) * 60LL;
  int64_t days = local / 86400LL;
  int32_t secondsOfDay = static_cast<int32_t>(local % 86400LL);
  if (secondsOfDay < 0) {
    secondsOfDay += 86400;
    days--;
  }

  int year = 1970;
  unsigned month = 1, day = 1;
  civilFromDays(days, year, month, day);

  ClockTime result;
  result.year = static_cast<uint16_t>(year);
  result.month = static_cast<uint8_t>(month);
  result.day = static_cast<uint8_t>(day);
  result.hour = static_cast<uint8_t>(secondsOfDay / 3600);
  result.minute = static_cast<uint8_t>((secondsOfDay / 60) % 60);
  result.second = static_cast<uint8_t>(secondsOfDay % 60);
  const int weekdaySun = static_cast<int>((days + 4) % 7);
  result.dayOfWeekSun = static_cast<uint8_t>(weekdaySun < 0 ? weekdaySun + 7 : weekdaySun);
  result.dayOfWeekMon = static_cast<uint8_t>((result.dayOfWeekSun + 6) % 7);
  return result;
}

bool ClockManager::setFromEpoch(uint32_t epoch, int16_t tzOffsetMinutes) {
  if (epoch < kMinValidEpoch || epoch > kMaxValidEpoch ||
      tzOffsetMinutes < -720 || tzOffsetMinutes > 840) {
    return false;
  }
  tzOffsetMinutes_ = tzOffsetMinutes;
  baseEpoch_ = epoch;
  baseMillis_ = millis();
  lastRebase_ = baseMillis_;
  rtcWriteTime(now());
  return true;
}

bool ClockManager::setFromLocal(uint16_t year, uint8_t month, uint8_t day,
                                uint8_t hour, uint8_t minute, uint8_t second) {
  if (!dateTimeValid(year, month, day, hour, minute, second)) {
    return false;
  }
  baseEpoch_ = localEpoch(year, month, day, hour, minute, second);
  baseMillis_ = millis();
  lastRebase_ = baseMillis_;
  rtcWriteTime(now());
  return true;
}

bool ClockManager::dateTimeValid(uint16_t year, uint8_t month, uint8_t day,
                                 uint8_t hour, uint8_t minute, uint8_t second) {
  if (year < 2024 || year > 2099 || month < 1 || month > 12 || day < 1 ||
      hour > 23 || minute > 59 || second > 59) {
    return false;
  }
  return day <= daysInMonth(year, month);
}

uint8_t ClockManager::daysInMonth(uint16_t year, uint8_t month) {
  static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) {
    return 31;
  }
  uint8_t result = days[month - 1];
  if (month == 2) {
    const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (leap) {
      result = 29;
    }
  }
  return result;
}

bool ClockManager::adjustLocalField(uint8_t field, int8_t delta) {
  ClockTime t = now();
  switch (field) {
    case 0:  // hour
      t.hour = static_cast<uint8_t>((static_cast<int>(t.hour) + 24 + delta) % 24);
      break;
    case 1:  // minute
      t.minute = static_cast<uint8_t>((static_cast<int>(t.minute) + 60 + delta) % 60);
      break;
    case 2: {  // day, wraps within the current month
      const uint8_t maxDay = daysInMonth(t.year, t.month);
      t.day = static_cast<uint8_t>((static_cast<int>(t.day) - 1 + maxDay + delta) % maxDay + 1);
      break;
    }
    case 3:  // month
      t.month = static_cast<uint8_t>((static_cast<int>(t.month) - 1 + 12 + delta) % 12 + 1);
      if (t.day > daysInMonth(t.year, t.month)) {
        t.day = daysInMonth(t.year, t.month);
      }
      break;
    case 4:  // year
      t.year = static_cast<uint16_t>(constrain(static_cast<int>(t.year) + delta, 2024, 2099));
      if (t.day > daysInMonth(t.year, t.month)) {
        t.day = daysInMonth(t.year, t.month);
      }
      break;
    default:
      return false;
  }
  return setFromLocal(t.year, t.month, t.day, t.hour, t.minute, t.second);
}

void ClockManager::tick() {
  const uint32_t nowMillis = millis();
  if (nowMillis - lastRebase_ >= 30UL * 60UL * 1000UL) {
    rebase();
  }
  if (rtcPresent_) {
    if (nowMillis - lastRtcPoll_ >= 5000UL) {
      lastRtcPoll_ = nowMillis;
      serviceRtc();
    }
  } else if (nowMillis - lastRtcDetect_ >= 60000UL) {
    // A DS3231 can be fitted later without reflashing. A failed address probe is
    // inexpensive and does not block if the bus is idle.
    lastRtcDetect_ = nowMillis;
    detectRtc();
    if (rtcPresent_) {
      ClockTime rtcTime;
      if (rtcReadTime(rtcTime)) {
        baseEpoch_ = localEpoch(rtcTime.year, rtcTime.month, rtcTime.day, rtcTime.hour,
                                rtcTime.minute, rtcTime.second);
        baseMillis_ = millis();
        lastRebase_ = baseMillis_;
        rtcTimeValid_ = true;
      }
    }
  }
}

void ClockManager::detectRtc() {
  Wire.beginTransmission(RTC_ADDRESS);
  rtcPresent_ = Wire.endTransmission() == 0;
  lastRtcDetect_ = millis();
}

void ClockManager::serviceRtc() {
  if (!rtcPresent_) {
    return;
  }
  ClockTime t;
  if (!rtcReadTime(t)) {
    rtcPresent_ = false;
    rtcTimeValid_ = false;
    Serial.println("[RTC] DS3231 read failed; falling back to software clock");
    return;
  }
  baseEpoch_ = localEpoch(t.year, t.month, t.day, t.hour, t.minute, t.second);
  baseMillis_ = millis();
  lastRebase_ = baseMillis_;
  rtcTimeValid_ = true;
}

bool ClockManager::rtcReadBytes(uint8_t reg, uint8_t* data, uint8_t length) {
  Wire.beginTransmission(RTC_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom(static_cast<uint8_t>(RTC_ADDRESS), length) != length) {
    return false;
  }
  for (uint8_t i = 0; i < length; i++) {
    data[i] = Wire.read();
  }
  return true;
}

bool ClockManager::rtcWriteByte(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(RTC_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool ClockManager::rtcReadTime(ClockTime& out) {
  uint8_t data[7];
  uint8_t status = 0;
  if (!rtcReadBytes(0x00, data, sizeof(data)) || !rtcReadBytes(0x0F, &status, 1)) {
    return false;
  }
  out.second = fromBcd(data[0] & 0x7F);
  out.minute = fromBcd(data[1] & 0x7F);
  if (data[2] & 0x40) {
    out.hour = fromBcd(data[2] & 0x1F) % 12;
    if (data[2] & 0x20) {
      out.hour += 12;
    }
  } else {
    out.hour = fromBcd(data[2] & 0x3F);
  }
  out.day = fromBcd(data[4] & 0x3F);
  out.month = fromBcd(data[5] & 0x1F);
  out.year = 2000 + fromBcd(data[6]) + ((data[5] & 0x80) ? 100 : 0);
  const int weekdaySun = data[3] & 0x07;
  out.dayOfWeekSun = weekdaySun > 0 ? weekdaySun - 1 : 0;
  out.dayOfWeekMon = static_cast<uint8_t>((out.dayOfWeekSun + 6) % 7);

  rtcTimeValid_ = !(status & 0x80) &&
                  dateTimeValid(out.year, out.month, out.day, out.hour, out.minute,
                                out.second);
  return rtcTimeValid_;
}

bool ClockManager::rtcWriteTime(const ClockTime& value) {
  if (!rtcPresent_) {
    return false;
  }
  uint8_t control = 0;
  if (rtcReadBytes(0x0E, &control, 1)) {
    rtcWriteByte(0x0E, control & 0x7F);
  }
  Wire.beginTransmission(RTC_ADDRESS);
  Wire.write(static_cast<uint8_t>(0x00));
  Wire.write(toBcd(value.second));
  Wire.write(toBcd(value.minute));
  Wire.write(toBcd(value.hour));
  Wire.write(static_cast<uint8_t>(value.dayOfWeekMon + 1));
  Wire.write(toBcd(value.day));
  Wire.write(toBcd(value.month));
  Wire.write(toBcd(value.year % 100));
  if (Wire.endTransmission() != 0) {
    rtcPresent_ = false;
    rtcTimeValid_ = false;
    return false;
  }
  uint8_t status = 0;
  if (rtcReadBytes(0x0F, &status, 1)) {
    rtcWriteByte(0x0F, status & 0x7F);
  }
  rtcTimeValid_ = true;
  return true;
}

}  // namespace nw
