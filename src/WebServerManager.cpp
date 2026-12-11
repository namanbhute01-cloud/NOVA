#include "WebServerManager.h"

#include <stdio.h>
#include <string.h>

#include "AppState.h"
#include "ClockManager.h"
#include "Dashboard.h"
#include "StorageManager.h"
#include "UiController.h"
#include "WiFiManager.h"

namespace nw {

struct JsonValue {
  enum Type : uint8_t { STRING, NUMBER, BOOLEAN };
  Type type = STRING;
  char text[80] = {0};
  int64_t number = 0;
  bool boolean = false;
};

struct JsonObject {
  static constexpr uint8_t kMaxFields = 16;
  char keys[kMaxFields][24] = {{0}};
  JsonValue values[kMaxFields];
  uint8_t count = 0;

  void clear() { count = 0; }

  const JsonValue* find(const char* key) const {
    for (uint8_t i = 0; i < count; i++) {
      if (strcmp(keys[i], key) == 0) {
        return &values[i];
      }
    }
    return nullptr;
  }
};

namespace {

constexpr char kTokenHeader[] = "X-NWATCH-Token";

class FlatJsonParser {
 public:
  FlatJsonParser(const char* data, size_t length)
      : data_(data), length_(length) {}

  bool parse(JsonObject& object, const char** error) {
    object.clear();
    skipWhitespace();
    if (!expect('{')) {
      return fail(error, "expected object");
    }
    skipWhitespace();
    if (peek() == '}') {
      position_++;
      skipWhitespace();
      if (position_ != length_) {
        return fail(error, "trailing data");
      }
      return true;
    }

    for (;;) {
      if (object.count >= JsonObject::kMaxFields) {
        return fail(error, "too many fields");
      }
      char key[24];
      if (!parseString(key, sizeof(key))) {
        return fail(error, "invalid field name");
      }
      skipWhitespace();
      if (!expect(':')) {
        return fail(error, "expected ':'");
      }
      skipWhitespace();

      JsonValue value;
      if (!parseValue(value)) {
        return fail(error, "invalid field value");
      }
      for (uint8_t i = 0; i < object.count; i++) {
        if (strcmp(object.keys[i], key) == 0) {
          return fail(error, "duplicate field");
        }
      }
      strncpy(object.keys[object.count], key, sizeof(object.keys[0]) - 1);
      object.keys[object.count][sizeof(object.keys[0]) - 1] = 0;
      object.values[object.count] = value;
      object.count++;

      skipWhitespace();
      const char c = peek();
      if (c == ',') {
        position_++;
        skipWhitespace();
        continue;
      }
      if (c == '}') {
        position_++;
        break;
      }
      return fail(error, "expected ',' or '}'");
    }

    skipWhitespace();
    if (position_ != length_) {
      return fail(error, "trailing data");
    }
    return true;
  }

 private:
  void skipWhitespace() {
    while (position_ < length_) {
      const char c = data_[position_];
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
        position_++;
      } else {
        break;
      }
    }
  }

  char peek() const { return position_ < length_ ? data_[position_] : 0; }

  bool expect(char c) {
    if (peek() != c) {
      return false;
    }
    position_++;
    return true;
  }

  bool parseString(char* output, size_t capacity) {
    if (!expect('"') || capacity == 0) {
      return false;
    }
    size_t out = 0;
    while (position_ < length_) {
      char c = data_[position_++];
      if (c == '"') {
        output[out] = 0;
        return true;
      }
      if (c == '\\') {
        if (position_ >= length_) {
          return false;
        }
        const char escaped = data_[position_++];
        switch (escaped) {
          case '"':
          case '\\':
          case '/':
            c = escaped;
            break;
          case 'b':
            c = '\b';
            break;
          case 'f':
            c = '\f';
            break;
          case 'n':
            c = '\n';
            break;
          case 'r':
            c = '\r';
            break;
          case 't':
            c = '\t';
            break;
          default:
            return false;
        }
      } else if (static_cast<uint8_t>(c) < 0x20) {
        return false;
      }
      if (out + 1 >= capacity) {
        return false;
      }
      output[out++] = c;
    }
    return false;
  }

  bool parseNumber(int64_t& output) {
    bool negative = false;
    if (peek() == '-') {
      negative = true;
      position_++;
    }
    if (peek() < '0' || peek() > '9') {
      return false;
    }
    int64_t value = 0;
    while (peek() >= '0' && peek() <= '9') {
      const int digit = data_[position_++] - '0';
      if (value > 9999999999LL / 10) {
        return false;
      }
      value = value * 10 + digit;
      if (value > 9999999999LL) {
        return false;
      }
    }
    output = negative ? -value : value;
    return true;
  }

  bool parseLiteral(const char* literal) {
    const size_t length = strlen(literal);
    if (position_ + length > length_ ||
        memcmp(data_ + position_, literal, length) != 0) {
      return false;
    }
    position_ += length;
    return true;
  }

  bool parseValue(JsonValue& value) {
    const char c = peek();
    if (c == '"') {
      value.type = JsonValue::STRING;
      return parseString(value.text, sizeof(value.text));
    }
    if (c == '-' || (c >= '0' && c <= '9')) {
      value.type = JsonValue::NUMBER;
      return parseNumber(value.number);
    }
    if (c == 't') {
      if (!parseLiteral("true")) {
        return false;
      }
      value.type = JsonValue::BOOLEAN;
      value.boolean = true;
      return true;
    }
    if (c == 'f') {
      if (!parseLiteral("false")) {
        return false;
      }
      value.type = JsonValue::BOOLEAN;
      value.boolean = false;
      return true;
    }
    return false;
  }

  static bool fail(const char** error, const char* message) {
    *error = message;
    return false;
  }

  const char* data_;
  size_t length_;
  size_t position_ = 0;
};

const JsonObject* parseFlatJson(const String& body, JsonObject& object,
                                const char** error) {
  if (body.length() == 0 || body.length() > MAX_JSON_BODY_BYTES) {
    *error = "body empty or too large";
    return nullptr;
  }
  FlatJsonParser parser(body.c_str(), body.length());
  if (!parser.parse(object, error)) {
    return nullptr;
  }
  return &object;
}

bool getBooleanField(const JsonObject& object, const char* key, bool& value,
                     bool& present) {
  const JsonValue* field = object.find(key);
  if (!field) {
    present = false;
    return true;
  }
  if (field->type != JsonValue::BOOLEAN) {
    return false;
  }
  present = true;
  value = field->boolean;
  return true;
}

bool getIntegerField(const JsonObject& object, const char* key, int64_t minimum,
                     int64_t maximum, int64_t& value, bool& present) {
  const JsonValue* field = object.find(key);
  if (!field) {
    present = false;
    return true;
  }
  if (field->type != JsonValue::NUMBER || field->number < minimum ||
      field->number > maximum) {
    return false;
  }
  present = true;
  value = field->number;
  return true;
}

bool keyAllowed(const JsonObject& object, const char* const* allowed,
                uint8_t allowedCount) {
  for (uint8_t i = 0; i < object.count; i++) {
    bool found = false;
    for (uint8_t j = 0; j < allowedCount; j++) {
      if (strcmp(object.keys[i], allowed[j]) == 0) {
        found = true;
        break;
      }
    }
    if (!found) {
      return false;
    }
  }
  return true;
}

bool containsControlCharacters(const char* text) {
  for (const unsigned char* p =
           reinterpret_cast<const unsigned char*>(text);
       *p; p++) {
    if (*p < 0x20 || *p == 0x7F) {
      return true;
    }
  }
  return false;
}

}  // namespace

void WebServerManager::begin(UiController& ui, WiFiManager& wifi,
                             StorageManager& storage, ClockManager& clock) {
  ui_ = &ui;
  wifi_ = &wifi;
  storage_ = &storage;
  clock_ = &clock;

  wallpaperAvailable_ = storage_->hasWallpaper();

  server_.collectHeaders(kTokenHeader);

  server_.on("/", HTTP_ANY, [this]() { handleRoot(); });
  server_.on("/index.html", HTTP_ANY, [this]() { handleRoot(); });
  server_.on("/favicon.ico", HTTP_ANY, [this]() { handleFavicon(); });
  server_.on("/api/status", HTTP_ANY, [this]() { handleStatus(); });
  server_.on("/api/navigation", HTTP_ANY, [this]() { handleNavigation(); });
  server_.on("/api/watchface", HTTP_ANY, [this]() { handleWatchFace(); });
  server_.on("/api/settings", HTTP_ANY, [this]() { handleSettings(); });
  server_.on("/api/time", HTTP_ANY, [this]() { handleTime(); });
  server_.on("/api/alarm", HTTP_ANY, [this]() { handleAlarm(); });
  server_.on("/api/stopwatch", HTTP_ANY, [this]() { handleStopwatch(); });
  server_.on("/api/wifi", HTTP_ANY, [this]() { handleWifi(); });
  server_.on("/api/open", HTTP_ANY, [this]() { handleOpen(); });
  server_.on("/api/wallpaper", HTTP_ANY, [this]() { handleWallpaper(); });
  server_.onNotFound([this]() { handleNotFound(); });

  server_.begin();
  Serial.printf("[WEB] dashboard listening at http://%s/\r\n",
                wifi_->apIP().toString().c_str());
  Serial.printf("[WEB] status heap=%u\r\n",
                static_cast<unsigned>(ESP.getFreeHeap()));
}

void WebServerManager::tick() { server_.handleClient(); }

bool WebServerManager::requireMethod(HTTPMethod method) {
  if (server_.method() == method) {
    return true;
  }
  const char* allow = method == HTTP_GET    ? "GET"
                      : method == HTTP_POST ? "POST"
                      : method == HTTP_DELETE ? "DELETE"
                                              : "GET";
  sendMethodNotAllowed(allow);
  return false;
}

void WebServerManager::sendMethodNotAllowed(const char* allow) {
  server_.sendHeader(F("Allow"), allow);
  sendError(405, "method not allowed");
}

bool WebServerManager::requireToken() {
  if (!server_.hasHeader(kTokenHeader)) {
    sendError(401, "missing write token");
    return false;
  }
  if (server_.header(kTokenHeader) != AP_PASSWORD) {
    sendError(403, "invalid write token");
    return false;
  }
  return true;
}

void WebServerManager::sendJson(int code, const char* body) {
  server_.sendHeader(F("Cache-Control"), F("no-store"));
  server_.send(code, "application/json", body);
}

void WebServerManager::sendError(int code, const char* message) {
  char response[160];
  snprintf(response, sizeof(response), "{\"ok\":false,\"error\":\"%s\"}",
           message ? message : "error");
  sendJson(code, response);
}

const JsonObject* WebServerManager::parseBody() {
  static JsonObject object;
  const String& body = server_.arg("plain");
  const char* error = "malformed JSON";
  if (!parseFlatJson(body, object, &error)) {
    sendError(400, error);
    return nullptr;
  }
  return &object;
}

void WebServerManager::handleRoot() {
  if (!requireMethod(HTTP_GET)) {
    return;
  }
  server_.sendHeader(F("Cache-Control"), F("no-store"));
  server_.sendHeader(F("X-Content-Type-Options"), F("nosniff"));
  server_.send_P(200, PSTR("text/html; charset=utf-8"), DASHBOARD_HTML,
                 DASHBOARD_HTML_LEN);
}

void WebServerManager::handleFavicon() {
  if (!requireMethod(HTTP_GET)) {
    return;
  }
  server_.send(204, "text/plain", "");
}

void WebServerManager::handleNotFound() {
  sendError(404, "not found");
}

void WebServerManager::sendUiState() {
  const Settings& settings = state().settings;
  const ClockTime t = clock_->now();
  char local[32];
  snprintf(local, sizeof(local), "%04u-%02u-%02u %02u:%02u:%02u",
           static_cast<unsigned>(t.year), static_cast<unsigned>(t.month),
           static_cast<unsigned>(t.day), static_cast<unsigned>(t.hour),
           static_cast<unsigned>(t.minute), static_cast<unsigned>(t.second));

  snprintf(
      json_, sizeof(json_),
      "{\"ok\":true,\"screen\":\"%s\",\"face\":%u,\"faceName\":\"%s\","
      "\"brightness\":%u,\"invert\":%s,\"fps\":%s,\"sleepMode\":%u,"
      "\"sleepName\":\"%s\",\"alarm\":{\"enabled\":%s,\"hour\":%u,"
      "\"minute\":%u},\"time\":{\"local\":\"%s\",\"epoch\":%lu,"
      "\"tzOffsetMinutes\":%d}}",
      screenName(ui_->screen()), static_cast<unsigned>(settings.face),
      faceName(settings.face), static_cast<unsigned>(settings.brightness),
      settings.invert ? "true" : "false", settings.showFps ? "true" : "false",
      static_cast<unsigned>(settings.sleepMode),
      sleepModeName(settings.sleepMode),
      settings.alarmEnabled ? "true" : "false",
      static_cast<unsigned>(settings.alarmHour),
      static_cast<unsigned>(settings.alarmMinute), local,
      static_cast<unsigned long>(clock_->epochNow()),
      static_cast<int>(settings.tzOffsetMinutes));
  sendJson(200, json_);
}

void WebServerManager::handleStatus() {
  if (!requireMethod(HTTP_GET)) {
    return;
  }

  const Settings& settings = state().settings;
  const ClockTime t = clock_->now();
  char local[32];
  snprintf(local, sizeof(local), "%04u-%02u-%02u %02u:%02u:%02u",
           static_cast<unsigned>(t.year), static_cast<unsigned>(t.month),
           static_cast<unsigned>(t.day), static_cast<unsigned>(t.hour),
           static_cast<unsigned>(t.minute), static_cast<unsigned>(t.second));

  char apIp[16];
  snprintf(apIp, sizeof(apIp), "%s", wifi_->apIP().toString().c_str());
  char staIp[16];
  snprintf(staIp, sizeof(staIp), "%s", wifi_->staIP().toString().c_str());

  snprintf(
      json_, sizeof(json_),
      "{\"ok\":true,"
      "\"device\":{\"name\":\"N-WATCH-ESP8266\",\"version\":\"%s\","
      "\"heap\":%lu,\"maxBlock\":%lu,\"fragmentation\":%d,\"uptime\":%lu,"
      "\"fps\":%u},"
      "\"time\":{\"epoch\":%lu,\"tzOffsetMinutes\":%d,\"local\":\"%s\"},"
      "\"ui\":{\"screen\":\"%s\",\"face\":%u,\"faceName\":\"%s\","
      "\"brightness\":%u,\"invert\":%s,\"fps\":%s,\"sleepMode\":%u,"
      "\"sleepName\":\"%s\",\"asleep\":%s,\"alarmFlashing\":%s},"
      "\"alarm\":{\"enabled\":%s,\"hour\":%u,\"minute\":%u},"
      "\"network\":{\"ap\":{\"ssid\":\"%s\",\"up\":%s,\"ip\":\"%s\","
      "\"clients\":%u},\"sta\":{\"configured\":%s,\"connected\":%s,"
      "\"status\":\"%s\",\"ip\":\"%s\",\"rssi\":%ld}},"
      "\"rtc\":{\"present\":%s,\"valid\":%s},"
      "\"storage\":{\"wallpaper\":%s},"
      "\"stopwatch\":{\"running\":%s,\"elapsedMs\":%lu}}",
      FW_SHORT_VERSION,
      static_cast<unsigned long>(ESP.getFreeHeap()),
      static_cast<unsigned long>(ESP.getMaxFreeBlockSize()),
      ESP.getHeapFragmentation(),
      static_cast<unsigned long>(millis() / 1000UL), ui_->measuredFps(),
      static_cast<unsigned long>(clock_->epochNow()),
      static_cast<int>(settings.tzOffsetMinutes), local, screenName(ui_->screen()),
      static_cast<unsigned>(settings.face), faceName(settings.face),
      static_cast<unsigned>(settings.brightness),
      settings.invert ? "true" : "false", settings.showFps ? "true" : "false",
      static_cast<unsigned>(settings.sleepMode),
      sleepModeName(settings.sleepMode),
      state().runtime.displayAsleep ? "true" : "false",
      ui_->alarmFlashing() ? "true" : "false",
      settings.alarmEnabled ? "true" : "false",
      static_cast<unsigned>(settings.alarmHour),
      static_cast<unsigned>(settings.alarmMinute), AP_SSID,
      wifi_->apActive() ? "true" : "false", apIp,
      static_cast<unsigned>(wifi_->apClients()),
      wifi_->staConfigured() ? "true" : "false",
      wifi_->staConnected() ? "true" : "false", wifi_->staStatusText(), staIp,
      static_cast<long>(wifi_->staConfigured() ? wifi_->staRssi() : 0),
      clock_->rtcPresent() ? "true" : "false",
      clock_->rtcTimeValid() ? "true" : "false",
      wallpaperAvailable_ ? "true" : "false",
      ui_->stopwatchRunning() ? "true" : "false",
      static_cast<unsigned long>(ui_->stopwatchElapsedMs()));

  sendJson(200, json_);
}

void WebServerManager::handleNavigation() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {"command"};
  if (!keyAllowed(*object, allowed, 1)) {
    sendError(400, "unknown navigation field");
    return;
  }
  const JsonValue* commandField = object->find("command");
  if (!commandField || commandField->type != JsonValue::STRING) {
    sendError(400, "command must be a string");
    return;
  }
  NavCommand command;
  if (!isKnownNavCommand(commandField->text, command)) {
    sendError(400, "unknown navigation command");
    return;
  }
  ui_->dispatch(command);
  sendUiState();
}

void WebServerManager::handleWatchFace() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {"index"};
  if (!keyAllowed(*object, allowed, 1)) {
    sendError(400, "unknown watchface field");
    return;
  }
  const JsonValue* indexField = object->find("index");
  if (!indexField || indexField->type != JsonValue::NUMBER ||
      indexField->number < 0 || indexField->number >= FACE_COUNT) {
    sendError(400, "index must be 0..10");
    return;
  }
  if (!ui_->setWatchFace(static_cast<uint8_t>(indexField->number))) {
    sendError(400, "invalid watch face");
    return;
  }
  sendUiState();
}

void WebServerManager::handleSettings() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {
      "brightness", "invert", "fps", "sleepMode",
      "alarmEnabled", "alarmHour", "alarmMinute"};
  if (!keyAllowed(*object, allowed, sizeof(allowed) / sizeof(allowed[0]))) {
    sendError(400, "unknown settings field");
    return;
  }

  bool hasBrightness = false, hasInvert = false, hasFps = false;
  bool hasSleep = false, hasAlarmEnabled = false;
  bool hasAlarmHour = false, hasAlarmMinute = false;
  int64_t brightness = 0, sleepMode = 0, alarmHour = 0, alarmMinute = 0;
  bool invert = false, fps = false, alarmEnabled = false;

  if (!getIntegerField(*object, "brightness", 0, 3, brightness,
                       hasBrightness) ||
      !getBooleanField(*object, "invert", invert, hasInvert) ||
      !getBooleanField(*object, "fps", fps, hasFps) ||
      !getIntegerField(*object, "sleepMode", 0, 5, sleepMode, hasSleep) ||
      !getBooleanField(*object, "alarmEnabled", alarmEnabled,
                       hasAlarmEnabled) ||
      !getIntegerField(*object, "alarmHour", 0, 23, alarmHour, hasAlarmHour) ||
      !getIntegerField(*object, "alarmMinute", 0, 59, alarmMinute,
                       hasAlarmMinute)) {
    sendError(400, "invalid settings value");
    return;
  }

  const Settings& current = state().settings;
  const bool nextAlarmEnabled =
      hasAlarmEnabled ? alarmEnabled : current.alarmEnabled;
  const uint8_t nextAlarmHour =
      hasAlarmHour ? static_cast<uint8_t>(alarmHour) : current.alarmHour;
  const uint8_t nextAlarmMinute =
      hasAlarmMinute ? static_cast<uint8_t>(alarmMinute) : current.alarmMinute;

  if (hasBrightness) {
    ui_->setBrightness(static_cast<uint8_t>(brightness));
  }
  if (hasInvert) {
    ui_->setInvert(invert);
  }
  if (hasFps) {
    ui_->setShowFps(fps);
  }
  if (hasSleep) {
    ui_->setSleepMode(static_cast<uint8_t>(sleepMode));
  }
  if (hasAlarmEnabled || hasAlarmHour || hasAlarmMinute) {
    ui_->setAlarm(nextAlarmEnabled, nextAlarmHour, nextAlarmMinute);
  }
  sendUiState();
}

void WebServerManager::handleTime() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {"epoch",    "tzOffsetMinutes",
                                        "year",     "month",
                                        "day",      "hour",
                                        "minute",   "second"};
  if (!keyAllowed(*object, allowed, sizeof(allowed) / sizeof(allowed[0]))) {
    sendError(400, "unknown time field");
    return;
  }

  const JsonValue* epoch = object->find("epoch");
  if (epoch) {
    if (epoch->type != JsonValue::NUMBER || epoch->number < 1704067200LL ||
        epoch->number > 4102444799LL) {
      sendError(400, "epoch must be Unix seconds in 2024..2099");
      return;
    }
    int64_t tz = clock_->tzOffsetMinutes();
    if (const JsonValue* tzField = object->find("tzOffsetMinutes")) {
      if (tzField->type != JsonValue::NUMBER || tzField->number < -720 ||
          tzField->number > 840) {
        sendError(400, "tzOffsetMinutes must be -720..840");
        return;
      }
      tz = tzField->number;
    }
    if (!ui_->applyTimeFromEpoch(static_cast<uint32_t>(epoch->number),
                                 static_cast<int16_t>(tz))) {
      sendError(400, "time rejected");
      return;
    }
    sendUiState();
    return;
  }

  if (object->find("tzOffsetMinutes")) {
    sendError(400, "tzOffsetMinutes requires epoch");
    return;
  }

  bool hasYear = false, hasMonth = false, hasDay = false;
  bool hasHour = false, hasMinute = false, hasSecond = false;
  int64_t year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
  if (!getIntegerField(*object, "year", 2024, 2099, year, hasYear) ||
      !getIntegerField(*object, "month", 1, 12, month, hasMonth) ||
      !getIntegerField(*object, "day", 1, 31, day, hasDay) ||
      !getIntegerField(*object, "hour", 0, 23, hour, hasHour) ||
      !getIntegerField(*object, "minute", 0, 59, minute, hasMinute) ||
      !getIntegerField(*object, "second", 0, 59, second, hasSecond)) {
    sendError(400, "invalid date/time field");
    return;
  }
  if (!hasYear || !hasMonth || !hasDay || !hasHour || !hasMinute) {
    sendError(400, "year/month/day/hour/minute are required");
    return;
  }
  if (!ClockManager::dateTimeValid(
          static_cast<uint16_t>(year), static_cast<uint8_t>(month),
          static_cast<uint8_t>(day), static_cast<uint8_t>(hour),
          static_cast<uint8_t>(minute),
          static_cast<uint8_t>(hasSecond ? second : 0))) {
    sendError(400, "date/time out of range");
    return;
  }
  if (!ui_->applyLocalTime(static_cast<uint16_t>(year),
                           static_cast<uint8_t>(month),
                           static_cast<uint8_t>(day),
                           static_cast<uint8_t>(hour),
                           static_cast<uint8_t>(minute),
                           static_cast<uint8_t>(hasSecond ? second : 0))) {
    sendError(400, "time rejected");
    return;
  }
  sendUiState();
}

void WebServerManager::handleAlarm() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {"enabled", "hour", "minute"};
  if (!keyAllowed(*object, allowed, sizeof(allowed) / sizeof(allowed[0]))) {
    sendError(400, "unknown alarm field");
    return;
  }

  bool hasEnabled = false, hasHour = false, hasMinute = false;
  bool enabled = false;
  int64_t hour = 0, minute = 0;
  if (!getBooleanField(*object, "enabled", enabled, hasEnabled) ||
      !getIntegerField(*object, "hour", 0, 23, hour, hasHour) ||
      !getIntegerField(*object, "minute", 0, 59, minute, hasMinute)) {
    sendError(400, "invalid alarm value");
    return;
  }
  if (!hasEnabled && !hasHour && !hasMinute) {
    sendError(400, "no alarm fields");
    return;
  }
  const Settings& current = state().settings;
  if (!ui_->setAlarm(hasEnabled ? enabled : current.alarmEnabled,
                     static_cast<uint8_t>(hasHour ? hour : current.alarmHour),
                     static_cast<uint8_t>(hasMinute ? minute
                                                    : current.alarmMinute))) {
    sendError(400, "alarm rejected");
    return;
  }
  sendUiState();
}

void WebServerManager::handleStopwatch() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {"action"};
  if (!keyAllowed(*object, allowed, 1)) {
    sendError(400, "unknown stopwatch field");
    return;
  }
  const JsonValue* action = object->find("action");
  if (!action || action->type != JsonValue::STRING) {
    sendError(400, "action must be a string");
    return;
  }
  if (!ui_->stopwatchAction(action->text)) {
    sendError(400, "action must be start, stop, reset or toggle");
    return;
  }
  snprintf(json_, sizeof(json_),
           "{\"ok\":true,\"running\":%s,\"elapsedMs\":%lu}",
           ui_->stopwatchRunning() ? "true" : "false",
           static_cast<unsigned long>(ui_->stopwatchElapsedMs()));
  sendJson(200, json_);
}

void WebServerManager::handleWifi() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {"ssid", "password"};
  if (!keyAllowed(*object, allowed, sizeof(allowed) / sizeof(allowed[0]))) {
    sendError(400, "unknown Wi-Fi field");
    return;
  }
  const JsonValue* ssidField = object->find("ssid");
  if (!ssidField || ssidField->type != JsonValue::STRING) {
    sendError(400, "ssid must be a string");
    return;
  }
  const JsonValue* passwordField = object->find("password");
  if (passwordField && passwordField->type != JsonValue::STRING) {
    sendError(400, "password must be a string");
    return;
  }

  const size_t ssidLength = strlen(ssidField->text);
  const size_t passwordLength =
      passwordField ? strlen(passwordField->text) : 0;
  if (ssidLength > 32 || passwordLength > 64) {
    sendError(400, "SSID max 32 chars, password max 64");
    return;
  }
  if (containsControlCharacters(ssidField->text) ||
      (passwordField && containsControlCharacters(passwordField->text))) {
    sendError(400, "control characters are not allowed");
    return;
  }
  if (ssidLength == 0 && passwordLength != 0) {
    sendError(400, "password without SSID");
    return;
  }
  if (ssidLength > 0 && passwordLength > 0 && passwordLength < 8) {
    sendError(400, "WPA password must be 8..64 characters");
    return;
  }

  memset(state().settings.staSsid, 0, sizeof(state().settings.staSsid));
  memset(state().settings.staPass, 0, sizeof(state().settings.staPass));
  if (ssidLength) {
    strncpy(state().settings.staSsid, ssidField->text,
            sizeof(state().settings.staSsid) - 1);
    strncpy(state().settings.staPass,
            passwordField ? passwordField->text : "",
            sizeof(state().settings.staPass) - 1);
  }
  wifi_->applySta(state().settings);
  ui_->noteExternalSettingsChange();

  snprintf(json_, sizeof(json_),
           "{\"ok\":true,\"sta\":{\"configured\":%s,\"connected\":%s,"
           "\"status\":\"%s\"},\"ap\":{\"up\":%s}}",
           wifi_->staConfigured() ? "true" : "false",
           wifi_->staConnected() ? "true" : "false",
           wifi_->staStatusText(), wifi_->apActive() ? "true" : "false");
  sendJson(200, json_);
}

void WebServerManager::handleOpen() {
  if (!requireMethod(HTTP_POST) || !requireToken()) {
    return;
  }
  const JsonObject* object = parseBody();
  if (!object) {
    return;
  }
  static const char* const allowed[] = {"screen"};
  if (!keyAllowed(*object, allowed, 1)) {
    sendError(400, "unknown open field");
    return;
  }
  const JsonValue* screen = object->find("screen");
  if (!screen || screen->type != JsonValue::STRING) {
    sendError(400, "screen must be a string");
    return;
  }
  if (strcmp(screen->text, "WALLPAPER") == 0 && !wallpaperAvailable_) {
    sendError(409, "no wallpaper stored");
    return;
  }
  if (!ui_->openScreenByName(screen->text)) {
    sendError(400, "unknown screen");
    return;
  }
  sendUiState();
}

void WebServerManager::handleWallpaper() {
  if (server_.method() != HTTP_POST && server_.method() != HTTP_DELETE) {
    sendMethodNotAllowed("POST, DELETE");
    return;
  }
  if (!requireToken()) {
    return;
  }

  if (server_.method() == HTTP_DELETE) {
    ui_->clearWallpaper();
    wallpaperAvailable_ = false;
    sendJson(200, "{\"ok\":true,\"wallpaper\":false}");
    return;
  }

  if (!storage_->filesystemMounted()) {
    sendError(503, "LittleFS unavailable; wallpaper upload disabled");
    return;
  }
  const String& body = server_.arg("plain");
  if (body.length() != WALLPAPER_BYTES) {
    sendError(400, "wallpaper body must be exactly 1024 bytes");
    return;
  }
  if (!storage_->saveWallpaper(
          reinterpret_cast<const uint8_t*>(body.c_str()), body.length())) {
    sendError(500, "could not save wallpaper");
    return;
  }
  wallpaperAvailable_ = true;
  snprintf(json_, sizeof(json_),
           "{\"ok\":true,\"bytes\":%u,\"wallpaper\":true}",
           static_cast<unsigned>(WALLPAPER_BYTES));
  sendJson(200, json_);
}

}  // namespace nw
