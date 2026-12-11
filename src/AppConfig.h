/*
 * N-WATCH-ESP8266 - pin, network and timing configuration.
 *
 * Derived from NWatch 6.7.2 by Zak Kemble / ESP32-C3 rebuild by Huy Vector.
 * This ESP8266 port is licensed under GPLv3. See ../LICENSE.txt.
 */
#pragma once

#include <Arduino.h>

namespace nw {

// The user's proven OLED wiring. Do not change these for the first port.
constexpr uint8_t PIN_OLED_SDA = D2;  // GPIO4
constexpr uint8_t PIN_OLED_SCL = D1;  // GPIO5
constexpr uint8_t OLED_ADDRESS = 0x3C;
// I2C address of the optional DS3231. Nothing is required to be connected.
constexpr uint8_t RTC_ADDRESS = 0x68;

constexpr uint16_t DISPLAY_WIDTH = 128;
constexpr uint16_t DISPLAY_HEIGHT = 64;
constexpr uint16_t FRAMEBUFFER_BYTES = DISPLAY_WIDTH * DISPLAY_HEIGHT / 8;
constexpr uint8_t FACE_COUNT = 11;

// Existing AP contract: N-WATCH / watch1234 / 192.168.4.1.
// AP_PASSWORD is also the prototype write token in Dashboard.cpp and the
// X-NWATCH-Token check in WebServerManager.cpp. Update all three together if
// this value is ever changed.
constexpr char AP_SSID[] = "N-WATCH";
constexpr char AP_PASSWORD[] = "watch1234";
constexpr uint8_t AP_CHANNEL = 1;
constexpr uint8_t AP_MAX_CLIENTS = 4;
constexpr uint8_t AP_IP_1 = 192;
constexpr uint8_t AP_IP_2 = 168;
constexpr uint8_t AP_IP_3 = 4;
constexpr uint8_t AP_IP_4 = 1;

constexpr char FW_VERSION[] = "N-WATCH-ESP8266 1.0.0";
constexpr char FW_SHORT_VERSION[] = "1.0.0";

// The original firmware targeted about 24 FPS on an ESP32-C3. Start the
// ESP8266 port at a deliberately safer cadence with Wi-Fi active.
constexpr uint32_t RENDER_INTERVAL_MS = 83;      // ~12 FPS target
constexpr uint32_t PHYSICS_INTERVAL_MS = 25;
constexpr uint32_t SETTINGS_SAVE_DEBOUNCE_MS = 2200;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 15000;
constexpr uint32_t RTC_POLL_INTERVAL_MS = 5000;

// Optional physical controls. The phone is the committed input device for
// this iteration; leave this disabled until buttons are actually wired.
constexpr bool ENABLE_PHYSICAL_BUTTONS = false;
constexpr uint8_t PIN_BTN_LEFT = D5;    // GPIO14, active low
constexpr uint8_t PIN_BTN_SELECT = D6;  // GPIO12, active low
constexpr uint8_t PIN_BTN_RIGHT = D7;   // GPIO13, active low

constexpr size_t WALLPAPER_BYTES = FRAMEBUFFER_BYTES;  // 128 * 64 / 8
constexpr char WALLPAPER_PATH[] = "/wallpaper.bin";

// Don't let a malformed or abusive request consume more RAM than this. Raw
// wallpaper uploads are exactly 1024 bytes; JSON requests are much smaller.
constexpr size_t MAX_JSON_BODY_BYTES = 600;

}  // namespace nw
