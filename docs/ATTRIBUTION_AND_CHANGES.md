# Attribution and changes notice

## Upstream project

This project is a port of **NWatch 6.7.2**.

- **Original NWatch:** Zak Kemble
- **ESP32-C3 rebuild:** Huy Vector
- **Upstream version:** 6.7.2 ("Back hold 400 ms")
- **Upstream license:** GNU General Public License v3
- **Upstream source used:** `reference/nwatch-esp32c3-stage6.7.2-source/`
  (a copy of the supplied source archive)

The upstream README states that the 6.7.2 source was built but was not
hardware-uploaded or power-measured. This port likewise distinguishes
compile-time verification from actual hardware testing.

The full GPLv3 text is retained in [`../LICENSE.txt`](../LICENSE.txt).

---

## What was copied unchanged

These files are byte-for-byte copies of the supplied upstream resources:

- `src/upstream/original_resources.h` — original menu icons, bitmap fonts,
  colon, select bars and related assets.
- `src/upstream/original_english.h` — original font/character resources.
- `LICENSE.txt` — upstream GPLv3 license.

They are compiled exactly once, through `src/OriginalAssets.cpp`, so their
assets are stored once in flash. The rest of the firmware uses read-only
accessors.

---

## What was changed

This is a source-level port to the **ESP8266 / NodeMCU ESP-12E** and
**SSD1306 128x64** display. Major changes:

1. **Platform:** removed all ESP32/ESP-IDF/BLE/NVS dependencies from the build.
   The firmware targets `esp8266:esp8266:nodemcuv2` with Arduino ESP8266 core
   3.x.
2. **Display transport:** replaced the upstream SH1106 low-level writer with
   `Adafruit_SSD1306` + `Adafruit_GFX`. The upstream one-bit page-major
   framebuffer layout is retained and copied into the Adafruit buffer.
3. **Input:** replaced the upstream `Key`/`handle(Key)` flow with a common
   `NavCommand` dispatcher. The phone dashboard, optional physical buttons and
   direct screen-opening API all use it.
4. **Persistence:** replaced ESP32 NVS/Preferences with a versioned,
   CRC-checked EEPROM record and LittleFS for optional wallpapers.
5. **Network:** removed BLE/ANCS and added `WIFI_AP_STA`: the existing AP
   `N-WATCH` / `watch1234` at `192.168.4.1` plus optional home Wi-Fi.
6. **Control surface:** added a self-hosted, dark-mode mobile dashboard in
   PROGMEM and a validated JSON API.
7. **Wallpaper:** added an optional phone-side 128x64 1-bit conversion and
   LittleFS upload, exposed only as an additive screen.
8. **Sleep:** replaced ESP32 deep/light sleep with an OLED-panel-off state so
   the AP, web server, clock and render loop remain alive.
9. **Honesty adaptations:** updated `DATA`, `DIAGNOSTICS`, `ABOUT` and
   `CONNECT` text for ESP8266/SSD1306/Wi-Fi. Battery, buzzer, external LED and
   BLE are explicitly unsupported and not faked. The DATA face no longer shows
   a battery icon; it keeps the sleep countdown and reports real Wi-Fi state.
10. **Boot:** replaced the long upstream boot terminal with a short diagnostic
    splash so the AP/dashboard start immediately.

The original watch-face names/order, menu order, fonts/icons, face-selector
animation, carousel behavior, apps/games logic, alarm configuration, sleep
options, brightness levels and inversion behavior are preserved as described in
`UPSTREAM_AUDIT.md` and `PORTING_NOTES.md`.

---

## What is new ESP8266-side functionality

- `Dashboard.cpp` — mobile page (not derived from upstream).
- `WebServerManager.cpp` — JSON API and route validation.
- `WiFiManager.cpp` — AP+STA lifecycle for the ESP8266.
- `InputManager.cpp` — optional physical-button adapter.
- EEPROM record format and LittleFS wallpaper storage.
- Additive `WALLPAPER` screen and wallpaper upload/delete endpoints.
- `docs/MOBILE_API.md` and the dashboard documents.

These additions are kept separate from the original face assets and do not
replace or erase upstream artwork. They are also licensed under GPLv3 as part
of this derived work.

---

## GPLv3 obligations (plain-language summary, not legal advice)

If you redistribute this firmware or a modified version:

- keep the copyright and license notices;
- keep the full GPLv3 license text;
- clearly mark your changes and their dates;
- provide the corresponding source code under GPLv3;
- do not add restrictions that prevent recipients from exercising GPLv3
  rights.

This project is distributed **without any warranty**, including without the
implied warranty of merchantability or fitness for a particular purpose. See
the GPLv3 text for the binding terms.

---

## Change date

ESP8266 port prepared: **2026-12-12**.

If you modify this port, add a short note here or in a separate changelog
stating what changed and when, so downstream recipients can trace the
modifications as GPLv3 expects.
