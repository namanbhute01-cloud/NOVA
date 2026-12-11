# Porting notes

This document records how the ESP8266 port is put together, what was changed
from NWatch 6.7.2, and which limitations are intentional. Read
`UPSTREAM_AUDIT.md` for the source-to-module mapping.

---

## 1. Runtime flow

`NWatchApp::begin()` starts the subsystems in this order:

1. Serial at 115200 and the version banner.
2. `StorageManager`: EEPROM settings and LittleFS mount.
3. Load the persisted `Settings` into the single `state()` object.
4. `DisplayManager`: `Wire.begin(D2, D1)`, 400 kHz, SSD1306 at `0x3C`.
5. `ClockManager`: software clock from the saved epoch; optional DS3231 probe.
6. `Apps`: seed games, reset states.
7. `UiController`: restore face/brightness/invert, install the screen state.
8. `WiFiManager`: AP first, then optional STA.
9. `WebServerManager`: register routes and begin listening on port 80.
10. `InputManager`: optional buttons (disabled by default).
11. Short OLED diagnostic splash, then the main loop.

`NWatchApp::loop()` services HTTP, Wi-Fi retries, the clock/RTC, input, the UI
tick (alarm/sleep/persistence), game physics and the render cadence. Nothing in
the loop calls `delay()` except the 600 ms boot splash; HTTP requests are
handled between frames.

The render target is a single `Graphics` instance owned by `NWatchApp`. The
last frame pointer is cached by `UiController` so a face change requested from
the dashboard can reuse the previous framebuffer for the original selector
animation.

---

## 2. Central UI state machine

Upstream `screen`, `cursor`, `Key`, `handle(Key)`, `listKey(...)` and
`goBack()` are represented by:

- `Screen` enum in `AppState.h` (same screens, plus additive `WALLPAPER`).
- `NavCommand` enum: `LEFT`, `SELECT`, `RIGHT`, `BACK`, `LONG_BACK`, `NONE`.
- `UiController::dispatch(NavCommand)` as the only navigation entry point.
- Per-screen handlers (`handleMenu`, `handleApps`, `handleSettings`, etc.).
- `UiController::enterScreen()` for cursor reset, menu intro timing and torch
  brightness restoration.

The dashboard's virtual pad calls `POST /api/navigation`, which validates the
command and calls the same `dispatch()`. `InputManager` uses the same function
for future wired buttons. There is no second copy of menu logic in the web
layer.

`BACK` follows the upstream `LONG_SELECT`/`goBack()` tree. `LONG_BACK` is an
extra dashboard HOME action that force-returns to the watch face. Both are
useful on a phone; the original on-device behavior remains available through
`BACK`.

The dashboard can also call `openScreenByName()` for direct launch of original
screens (apps/games/settings/diagnostics). Face selection uses
`setWatchFace()` and preserves the selector animation when the watch is already
visible.

---

## 3. Graphics and display adaptation

The upstream renderer is one bit per pixel, 128x64, page-major with the LSB at
the top of each page:

```text
buffer[x + (y >> 3) * 128] bit (y & 7)
```

Adafruit_SSD1306 uses exactly this layout in `getBuffer()`, so no bit shuffling
is required. `DisplayManager::present()` compares the new frame with the
Adafruit buffer, copies only when changed, and calls `display()`.

The upstream SH1106 `flush()` command sequence (including its two-column
offset) is **not** used. `DisplayManager` owns all Adafruit calls; everything
else draws into `Graphics`.

Original resources are included exactly once in `OriginalAssets.cpp`, which
wraps the global symbols from the copied headers in the `OriginalAssets`
namespace. Every other file consumes `const uint8_t*` accessors. This satisfies
the "one implementation unit" requirement and avoids duplicate asset tables.

The 5x8 font, `midFont`, `small2Font`, `colon`, menu icons, select bars,
brightness icons and the upstream bitmap routines are used directly. The
`CHARACTER_SET` from `original_english.h` supplies the original text glyphs.

Menus and the sleep selector retain the original curved carousel and arc
animation code, timed off `millis()` rather than a blocking frame loop.

---

## 4. Framebuffer and animation budget

Memory on the ESP8266 is much tighter than on the ESP32-C3:

- one 1,024-byte active `Graphics` framebuffer,
- two 1,024-byte face-selector snapshots (`oldFrame_`, `newFrame_`),
- one 1,024-byte wallpaper buffer in `UiController`,
- no extra full-screen buffers in the app/menu path.

The render cadence starts at **~12 FPS** (`RENDER_INTERVAL_MS = 83`). Game
physics run at **25 ms**. FPS is measured over one-second windows and exposed
in `/api/status`; the FPS overlay is the original setting toggle.

The port deliberately avoids dynamic allocation in the render loop. The HTTP
layer uses one fixed `json_[1800]` buffer. The dashboard HTML lives in
`PROGMEM`, is currently about 31 KB, and is sent with `send_P()`.

The measured build size is about 56% RAM, 37% flash and 93% of the IRAM
allowance (including the 32 KB instruction cache). The sketch is within the
NodeMCU 4 MB layout. If future features are added, watch IRAM first.

---

## 5. Persistence

`StorageManager` uses the ESP8266 EEPROM emulation, not NVS/Preferences.

Record format (256-byte EEPROM region):

```text
offset  size  value
0       4     magic 0x4E575431 ("NWT1" little-endian)
4       1     version 1
5       2     payload length 110
7       110   payload
117     2     CRC16-CCITT of the payload
```

Payload layout:

```text
0   face            1   brightness       2   sleepMode      3   flags
4   alarmHour       5   alarmMinute      6   savedEpoch (u32 LE)
10  tzOffset (i16)  12  staSsid[33]      45  staPass[65]
```

Flags: bit 0 invert, bit 1 FPS, bit 2 alarm enabled. The load path validates the
magic, version, length, CRC and every field range; an invalid record falls back
to defaults without overwriting flash.

Save policy:

- **not** every frame or every second;
- setting changes call `scheduleSave()` and commit after 2.2 s;
- a completed time edit commits immediately;
- a 30-minute checkpoint stores the current epoch so the software clock can
  resume after a reset;
- `save()` compares the encoded image with the last saved image and skips
  identical writes.

Optional wallpapers live in LittleFS at `/wallpaper.bin` and are written to a
temporary file then renamed. They are never merged into the upstream face
assets. If LittleFS is unavailable, the rest of the watch still boots; only
wallpaper upload/display is disabled.

---

## 6. Time and optional DS3231

No RTC is required. `ClockManager` keeps a UTC Unix epoch plus a timezone
offset in minutes east of UTC. `now()` derives local calendar fields; `millis()`
advances the clock between syncs. The browser sends a real Unix timestamp and
`tzOffsetMinutes = -Date.getTimezoneOffset()`.

If a DS3231 answers at `0x68`, the firmware reads it, writes it on time changes,
and polls it periodically. If reads fail, it falls back to the software clock
and retries later. RTC absence is logged once and is not fatal.

On-device time editing uses the original five fields (hour, minute, day, month,
year). The editor writes through `ClockManager`, then persists the record. The
dashboard can set local date/time or sync the phone clock.

---

## 7. Wi-Fi and the daily clock

`WiFiManager::begin()` calls `WiFi.persistent(false)`, sets `WIFI_AP_STA`,
disables modem sleep for the AP, configures `192.168.4.1/24`, and starts
`N-WATCH`/`watch1234`. `applySta()` copies optional credentials and calls
`WiFi.begin()` only when an SSID is present. `WiFi.disconnect(false, false)`
clears station state without changing the AP mode.

The AP is never torn down by a failed station connection. `tick()` retries STA
every 15 seconds without blocking. The dashboard and `/api/status` show AP and
STA separately.

`WebServerManager` listens on port 80. Every write route requires the header
`X-NWATCH-Token: watch1234`; this is the AP password used as a small
CSRF-style guard. It is **not** strong authentication. The page is served from
the same origin and no CORS headers are sent, so a cross-origin form cannot
silently perform writes. Do not expose the AP to an untrusted network.

Seconds-based status polling does not count as user interaction. The sleep
timer therefore expires while the dashboard is open, leaving the AP and HTTP
alive. Any navigation, face change, settings change, or app action wakes the
display.

---

## 8. Alarm, sleep and torch details

**Alarm:** `serviceAlarm()` checks the local hour/minute once per matching
minute. On a match it wakes the display and toggles the SSD1306 inversion every
450 ms for 30 seconds, then restores the configured inversion. It is visual
only. There is no buzzer and no sound is faked.

**Sleep:** `serviceSleep()` turns the OLED panel off (`0xAE`) and stops
rendering; Wi-Fi, HTTP and the clock continue. There is no ESP8266 deep sleep.
Any dispatcher action wakes the panel with the configured inversion restored.
Sleep values are the upstream six: 5 s, 10 s, 20 s, 5 min, 10 min, always on.

**Torch:** entering the app raises the SSD1306 contrast to a safe high value,
then restores the configured brightness when leaving via any route (including
`LONG_BACK`). The app is an OLED white screen/strobe, not an external LED.

---

## 9. Dashboard and wallpaper additions

The dashboard is a new ESP8266-side feature. It is not present in the supplied
NWatch source and is kept separate in `Dashboard.cpp`. It uses plain HTML/CSS/JS
with no external dependencies, six tabs, and `fetch` against the JSON API. It
must be served from the watch's own origin.

The wallpaper tab converts an image in the phone browser:

1. centre-crop to fill 128x64,
2. threshold luminance (or invert),
3. pack into 1,024 bytes with `x + (y >> 3) * 128` and LSB at the top of the
   page,
4. `POST /api/wallpaper` with `Content-Type: application/octet-stream`.

The watch validates the exact length, writes LittleFS and exposes the bitmap
only as an additive `WALLPAPER` screen. It never replaces the 11 built-in
faces or their assets. `DELETE /api/wallpaper` removes it.

Deviations from upstream that are visible by design:

- `DATA` face status text mentions ESP8266/SSD1306/Wi-Fi and keeps the sleep
  countdown; no battery icon is invented.
- `CONNECT` keeps its menu slot but is a Wi-Fi/connection status screen, not a
  BLE pairing screen. The carousel uses a Wi-Fi icon.
- `DIAGNOSTICS`, `ABOUT` and Serial output mention the actual ESP8266,
  SSD1306, Wi-Fi and optional RTC.
- The boot splash is short and non-blocking instead of the upstream terminal
  animation, so the AP/dashboard become available immediately.

---

## 10. Build and verification status

Compiled locally with Arduino ESP8266 core **3.1.2** using:

```text
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 --warnings all main/N-WATCH-ESP8266
```

Result: success, no compiler warnings. Approximate final sizes:

```text
RAM  45,596 / 80,192 bytes (56%)
IRAM 61,535 / 65,536 bytes (93%, includes 32 KB cache)
Flash 392,048 / 1,048,576 bytes (37%)
```

Library versions used for the build: Adafruit SSD1306 2.5.18, Adafruit GFX
2.0.0, Adafruit BusIO 1.17.4.

No board was flashed or runtime-tested in this environment. The checklist in
`MANUAL_TEST_PLAN.md` separates compile-time confidence from hardware facts.
