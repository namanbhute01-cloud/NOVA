# Upstream source audit

**Reference source:** `reference/nwatch-esp32c3-stage6.7.2-source/`
(source archive supplied with the task; a byte-for-byte copy is kept in the
workspace for audit).

**Upstream:** NWatch 6.7.2, original NWatch by Zak Kemble, ESP32-C3 rebuild by
Huy Vector, GPLv3. The upstream README states the 6.7.2 source was built but not
hardware-uploaded or power-measured. Nothing in this port claims that upstream
or this port has passed hardware validation.

The upstream target is an ESP32-C3 Super Mini, SH1106 128x64 OLED, DS3231 RTC
and three active-low buttons. This port targets a NodeMCU ESP8266 with SSD1306,
does not require a RTC or buttons, and uses Wi-Fi instead of BLE.

---

## 1. Source files examined

| File | Purpose in upstream | Use in this port |
| --- | --- | --- |
| `src/main.cpp` (~63 KB) | All UI state, graphics, faces, menus, apps, RTC, persistence, BLE integration | Read and ported behavior-by-behavior |
| `src/original_resources.h` | Menu icons, face assets, bitmap fonts, colon, select bars, battery icons | Copied unchanged to `src/upstream/`; compiled once through `OriginalAssets.cpp` |
| `src/original_english.h` | Original text/font resources, `CHARACTER_SET` | Copied unchanged; used by `Graphics.cpp` and assets |
| `src/ble_phone.c/.h` | Native NimBLE + ANCS transport, pairing, notifications, battery/status | **Not built.** ESP8266 has no Bluetooth radio |
| `src/ancs_parser.h` | Apple Notification Center Service parser | **Not built.** Depends on ANCS/BLE |
| `src/ble_quiet_policy.h` | BLE notification quiet policy | **Not built.** Depends on BLE |
| `README.md` | Hardware and build notes | Read for hardware/behavior audit |
| `License.txt` | GPLv3 | Copied to project `LICENSE.txt` |

ESP32-only pieces excluded from the ESP8266 build: `Preferences.h`/NVS,
`esp_sleep.h`, `esp_system.h`, `driver/gpio.h`, ESP-IDF NimBLE, native
GAP/GATT/ANCS, FreeRTOS queues/tasks from `ble_phone.c`, ESP32-C3 pin numbers
and partition/bootloader configuration. No ESP32 header is included by any
compiled ESP8266 source.

---

## 2. Original watch faces

Exact upstream names and order are retained in `AppState.cpp`, `WatchFaces.cpp`
and the dashboard. The upstream `drawWatch()` dispatch is reproduced without
renaming or reordering:

| # | Face | Upstream renderer | ESP8266 module | Notes |
| --- | --- | --- | --- | --- |
| 1 | `NORMAL` | `drawOriginalWatch` with `midFont`, `small2Font`, rolling digits, date, BLE, sleep countdown | `WatchFaces::drawOriginalWatch` | Rolling digit animation preserved. BLE footer status replaced by honest Wi-Fi AP/STA status. Sleep countdown preserved. |
| 2 | `SCAN` | `drawScanFace` with minute-triggered scan lines | `WatchFaces::drawScanFace` | Original timing preserved. |
| 3 | `ANALOG` | inline analog dial, marks, hour/minute hands | `WatchFaces::draw` case 2 | Original layout preserved. |
| 4 | `PIXEL` | `drawPixelFace` scaled text | `WatchFaces::drawPixelFace` | Original scales/positions. |
| 5 | `MINIMAL` | `drawMidTime` plus seconds | `WatchFaces::drawMidTime` + case 4 | Original layout preserved. |
| 6 | `DATA` | hardware/status text with battery and sleep countdown | `WatchFaces::draw` case 5 | Text updated honestly for ESP8266/SSD1306/Wi-Fi. Battery icon is not fabricated; sleep countdown retained. This is an adapted face, not a replacement asset. |
| 7 | `RAIN` | procedural rain/static and large time | `WatchFaces::draw` case 6 | Same procedural pattern and seeds. |
| 8 | `MATRIX` | large digits + 10 falling character lanes | `WatchFaces::drawMatrixFace` | Original lane tables and timing. |
| 9 | `CLOCK` | `drawNumberedAnalog` (numbered dial with seconds hand) | `WatchFaces::drawNumberedAnalog` | Original layout and hands. |
| 10 | `BIGTIME` | `drawBigPixelTime` scaled `center(...)` | `WatchFaces::drawBigPixelTime` | Preserved. |
| 11 | `CUBE` | rotating wireframe cube + large hour/minute | `WatchFaces::drawCubeFace` | Preserved. |

The face-selector transition (sliding old/new framebuffer, semicircular overlay,
spinning triangle, 900 ms timing) is in `WatchFaces::drawFaceSelector()` and is
triggered by both dashboard face picks and virtual/optional physical
LEFT/RIGHT.

---

## 3. Graphics and original resources

| Upstream concept | ESP8266 implementation |
| --- | --- |
| `fb`, `oldFb`, `newFb`; one bit per pixel, page-major | `Graphics::buffer` plus `WatchFaces::oldFrame_` / `newFrame_` |
| `clear`, `px`, `line`, `rect`, `circle`, `roundedBox` | `Graphics` methods |
| `text`, `textXY`, `center`, `xorText`, `xorTextScaled` | `Graphics` methods; 5x8 `smallFont` |
| `originalText`, `originalBitmap`, `originalCenter` | `Graphics` methods using `OriginalAssets` |
| `arcText`, `arcLine`, `arcTriangle` | `Graphics` methods; used by selector/sleep menus |
| `midFont`, `small2Font`, `colon`, menu icons, select bars, brightness icons | `OriginalAssets` accessors; headers compiled once |
| `drawFaceSelector`, `composeTransition` / `flush` | Face selector in `WatchFaces`; transitions composed inside `UiController`/`Graphics` render path |

The original resource headers are **not duplicated** across translation units.
Only `OriginalAssets.cpp` includes them; every other module asks for
`const uint8_t*` pointers. This keeps each asset in flash once.

**Display transport replaced.** Upstream `flush()` is a custom SH1106 page
writer with a two-column offset. This port does **not** use that sequence. It
copies the 1,024-byte page-major LSB-top framebuffer into
`Adafruit_SSD1306::getBuffer()` and calls `display()`. This layout was checked
against Adafruit's buffer format. `DisplayManager` is the only module that knows
about the Adafruit driver, so a future SH1106 adapter can be added without
touching faces/menus.

---

## 4. Menus, screens and input

Upstream uses `screen`, `cursor`, a `Key` enum and `handle(Key)`, with
`listKey(...)` and `goBack()`. This port keeps the same screen set and mapping
inside `UiController`, exposed as `dispatch(NavCommand)`.

| Upstream screen/function | ESP8266 mapping |
| --- | --- |
| `WATCH` + `drawWatch` | `Screen::WATCH`, `UiController::render` -> `WatchFaces::draw` |
| Main menu items: `SETTINGS`, `STOPWATCH`, `GAMES`, `ALARMS`, `CONNECT`, `APPS`, `EXIT` | Same order in `MenuRenderer::drawMain` and `UiController::handleMenu` |
| Apps: `STOPWATCH`, `CALCULATOR`, `TORCH` | Same order in `MenuRenderer::drawApps`; `Apps` handles each screen |
| Games: `BREAKOUT`, `CAR DODGE` | Same order; `Apps::update` / `drawBreakout` / `drawCarDodge` |
| Settings: `TIME & DATE`, `SLEEP`, `DIAGNOSTICS`, `DISPLAY`, `BACK` | Same order in `MenuRenderer::drawSettings` |
| Display: `BRIGHTNESS`, `INVERT`, `FPS`, `BACK` | Same order in `MenuRenderer::drawDisplay` |
| `listKey`, `handle`, `goBack` | `UiController::dispatch` + per-screen handlers + `goBack()` |
| `LONG_SELECT` back behavior | `NavCommand::BACK` follows the upstream `goBack()` tree; `LONG_BACK` is an extra dashboard HOME shortcut |
| Button debounce/long hold | `InputManager` (optional, disabled by default) and the same dispatcher used by HTTP |

The main menu `CONNECT` slot is retained, but its BLE pairing concept is not.
It opens a Wi-Fi/connection status screen, and its carousel icon is a Wi-Fi
icon. This is documented as an honest adaptation.

---

## 5. Applications and games

| Upstream app | ESP8266 state | Fidelity |
| --- | --- | --- |
| Stopwatch | `Apps` stopwatch fields, `drawStopwatch` | Original fonts/positions; start/stop/reset/toggle, 359,999,999 ms cap |
| Calculator | `Apps` value/step, `drawCalculator` | Original stepped binary increments and 7 steps, ±999999 clamp |
| Torch/strobe | `Apps` torch state, `drawTorch` | OLED full-white/strobe only; no external LED; contrast boosted while open and restored on exit |
| Breakout | `Apps` ball/paddle/bricks, `drawBreakout` | Original paddle/brick layout and physics intent; 25 ms update |
| Car Dodge | `Apps` car/enemy/score, `drawCarDodge` | Original road, score and collision intent; 25 ms update |
| Alarm | `UiController::setAlarm`, `handleAlarms`, `serviceAlarm` | Enable/hour/minute, visual inversion flash for ~30 s at the matching minute; no sound |
| Time/date editor | `UiController::handleTimeSet` + `ClockManager::adjustLocalField` | 5 fields (hour, minute, day, month, year) and SELECT advance/save |
| Sleep selector | `UiController::handleSleepSet` + `drawSleepSelector` | 6 original values: 5S, 10S, 20S, 5M, 10M, ALWAYS ON; original arc selector appearance |

---

## 6. Persistence, time and sleep

| Upstream | ESP8266 replacement |
| --- | --- |
| ESP32 `Preferences` / NVS | 256-byte EEPROM emulation record with magic `0x4E575431`, version 1, payload length 110, CRC16-CCITT; validated on load; writes debounced 2.2 s and coalesced |
| Saved settings | face, brightness, sleep mode, invert, FPS, alarm enable/hour/minute, last UTC epoch, timezone offset, optional STA SSID/password |
| Wallpaper storage | LittleFS `/wallpaper.bin`, exactly 1,024 bytes; never stored with face assets |
| `getTime` / `setTime`, RTC reads/writes | `ClockManager` software clock using `millis()` plus Unix epoch; optional DS3231 at `0x68`; absence detection is non-fatal and re-probed |
| ESP32 light sleep with GPIO wake | OLED panel `0xAE` sleep only; AP, web server, clock and render loop keep running |
| 24 FPS cap | Default 12 FPS render cadence (`RENDER_INTERVAL_MS = 83`) with 25 ms game physics, tunable |

The EEPROM image is written only after a setting change (debounced), after a
completed time edit, or at the 30-minute clock checkpoint. Writes are compared
against the last saved image, so an unchanged record does not consume flash.

---

## 7. Explicitly unsupported upstream features

| Upstream feature | Reason | Port behavior |
| --- | --- | --- |
| Native NimBLE / BLE phone link | ESP8266 has no Bluetooth radio | Not compiled; no fake connection state. `CONNECT` shows Wi-Fi status. |
| Apple ANCS notifications/calls | Requires BLE + ANCS | Not compiled; no fake notification UI. |
| Battery icon/percentage | No voltage sensor installed | Not shown; DATA face uses Wi-Fi + sleep instead. |
| Buzzer/audible alarm | No buzzer installed | Alarm is visual inversion/flash only. |
| External torch LED | None installed | Torch is the OLED screen only. |
| ESP32 deep sleep | Would kill the AP | Display-only sleep, network stays alive. |
| Three ESP32-C3 buttons | Not wired/committed | Optional `InputManager` code is present but disabled by default; dashboard is the input path. |

---

## 8. Acceptance mapping

| Acceptance item | Where implemented |
| --- | --- |
| Arduino IDE sketch opens | `N-WATCH-ESP8266/N-WATCH-ESP8266.ino` + flat `src/` |
| ESP8266 compile | Verified with `esp8266:esp8266:nodemcuv2`, core 3.1.2 |
| OLED wiring/driver | `DisplayManager` with D2/D1, `0x3C`, `Adafruit_SSD1306` |
| AP credentials/IP | `AppConfig.h`, `WiFiManager` |
| AP with blank/bad STA | `WiFiManager::applySta` + `AP_STA`, retries only |
| 11 faces | `WatchFaces` + dashboard |
| Menus with virtual controls | `UiController` + `InputManager` + dashboard |
| Apps/games | `Apps` |
| Time/alarm | `ClockManager`, `UiController` |
| Brightness/invert/FPS/sleep | `UiController`, `DisplayManager` |
| Persistence | `StorageManager` |
| Optional RTC | `ClockManager` |
| No ESP32/BLE code | Compile tree has no ESP32 headers or BLE sources |
| No fabricated battery/BLE | DATA/DIAG/CONNECT strings and docs say unsupported |
| Assets/credits/license | `src/upstream/`, `OriginalAssets`, `LICENSE.txt`, attribution doc |
