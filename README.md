# N-WATCH-ESP8266

A phone-controlled ESP8266 port of **NWatch 6.7.2**, preserving the original 11
watch faces, menus, applications, bitmap fonts/icons and GPLv3 attribution.

This is a firmware project for a **NodeMCU ESP8266 (ESP-12E)** with a
**128x64 I2C SSD1306 OLED**. The original upstream project targeted an
ESP32-C3 with SH1106, BLE and an ANCS phone link. This port uses Wi-Fi and a
self-hosted mobile dashboard instead, because the ESP8266 has no Bluetooth
radio.

**Status:** compiles successfully for `esp8266:esp8266:nodemcuv2`. It has not
been flashed or hardware-tested by the build environment; the user performs the
first upload manually from Arduino IDE.

---

## Hardware

| Item | Connection |
| --- | --- |
| OLED VCC | NodeMCU **3V3** (not 5V) |
| OLED GND | NodeMCU GND |
| OLED SDA | NodeMCU **D2 / GPIO4** |
| OLED SCL | NodeMCU **D1 / GPIO5** |
| OLED address | `0x3C` |

No wiring changes are required from the working setup. The existing SSD1306
driver (`Adafruit_SSD1306` + `Adafruit_GFX`) is used; the upstream SH1106
low-level writer is not sent to the panel.

Optional, not required: DS3231 RTC at `0x68` (SDA/SCL on the same bus). If no
RTC is present, the firmware runs a software clock and boots normally.

Not present and not faked: Bluetooth/ANCS, battery voltage sensing, buzzer,
external torch LED, rotary encoder.

---

## Network

| Setting | Value |
| --- | --- |
| AP SSID | `N-WATCH` |
| AP password | `watch1234` |
| AP address | `http://192.168.4.1` |
| Mode | `WIFI_AP_STA` |
| Optional home Wi-Fi | entered from the Settings tab |

The AP is raised before the dashboard starts and remains active if home Wi-Fi is
blank, wrong, or offline. The station link is additional.

Connect your phone to `N-WATCH`, then open `http://192.168.4.1`.

---

## Install in Arduino IDE (Linux Mint)

1. Install **Arduino IDE 2.x**.
2. Open **File → Preferences → Additional boards manager URLs** and add:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Open **Tools → Board → Boards Manager**, install **esp8266** by ESP8266
   Community (core 3.x).
4. In **Library Manager**, install:
   - **Adafruit SSD1306** (tested 2.5.18)
   - **Adafruit GFX Library** (tested 2.0.0)
   - **Adafruit BusIO** (dependency, installed automatically)
5. Open the sketch file:
   `main/N-WATCH-ESP8266/N-WATCH-ESP8266.ino`
   The folder and `.ino` names match, and all code is under `src/`.
6. Set **Tools → Board → NodeMCU 1.0 (ESP-12E Module)**.
7. Set:
   - **Upload Speed:** `115200`
   - **Flash Size:** `4MB (FS:2MB OTA:~1019KB)` (or another 4MB layout with a
     filesystem; LittleFS is used for optional wallpapers)
   - **Port:** the NodeMCU serial port (`/dev/ttyUSB0` is common on Linux Mint)
   - **Erase Flash:** `All Flash Contents` for the first install; afterwards
     `Only Sketch` is fine.
8. Click **Verify** first, then **Upload**.
9. Open **Serial Monitor** at **115200 baud**.

The build environment produced no compiler warnings with:

```text
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 --warnings all main/N-WATCH-ESP8266
```

Last local build:

- RAM: 45,596 / 80,192 bytes (56%)
- IRAM: 61,535 / 65,536 bytes (93%, including the 32 KB instruction cache)
- Flash: 392,048 / 1,048,576 bytes (37%)

If upload fails, hold the **FLASH** button while starting the upload, or check
that the USB cable is data-capable and the port permissions are correct
(`sudo usermod -aG dialout "$USER"`, then log out/in).

---

## First boot

Expected Serial Monitor lines (values vary):

```text
[FS] LittleFS mounted, ...
[STORE] settings record loaded
[STATE] face=NORMAL brightness=1 sleep=ALWAYS ON
[OLED] SSD1306 128x64 ready at 0x3C (SDA D2, SCL D1)
[RTC] no DS3231 at 0x68 - software clock in use
[WIFI] AP N-WATCH up at 192.168.4.1
[WEB] dashboard listening at http://192.168.4.1/
[BOOT] ready, heap=...
[STATUS] heap=... fps=... screen=WATCH face=NORMAL ap=1 clients=0 sta=IDLE
```

A short diagnostic splash appears on the OLED; Wi-Fi starts immediately without
a long boot animation. If the OLED stays blank, see
`docs/HARDWARE_WIRING.md` and report the Serial Monitor output.

---

## Using the dashboard

Open `http://192.168.4.1` while connected to the `N-WATCH` AP. Tabs:

- **Home** – live device time, face, screen, AP/STA state, heap, FPS, RTC,
  wallpaper and stopwatch status.
- **Watch Faces** – the 11 original faces in source order. Tapping one changes
  the real OLED and plays the original face-selector transition.
- **Controls** – LEFT / SELECT / RIGHT / BACK / HOME, shortcuts into the
  original menus, and a direct connection-status screen.
- **Settings** – phone time sync, manual local time, brightness, invert, FPS,
  sleep timeout, alarm enable/time, and optional home Wi-Fi credentials.
- **Apps** – stopwatch, calculator, OLED torch/strobe, Breakout, Car Dodge and
  alarm screen.
- **Wallpapers** – optional client-side conversion of a phone image to a
  128x64 1-bit bitmap, stored in LittleFS. This never overwrites built-in
  faces/assets.

The dashboard is self-contained: no CDN, no internet connection, and no
external fonts.

**Security note:** write requests require an `X-NWATCH-Token` header equal to
the AP password. This is a small CSRF-style guard for a local prototype, not
strong authentication. The AP password is stored in the sketch as required by
the existing device contract. Do not expose this device to the public internet.

---

## Project layout

```text
N-WATCH-ESP8266/
├── N-WATCH-ESP8266.ino       Arduino entry point
├── LICENSE.txt               upstream GPLv3 license
├── README.md
├── docs/
│   ├── UPSTREAM_AUDIT.md
│   ├── PORTING_NOTES.md
│   ├── MOBILE_API.md
│   ├── HARDWARE_WIRING.md
│   ├── MANUAL_TEST_PLAN.md
│   ├── ACCEPTANCE_CHECKLIST.md
│   └── ATTRIBUTION_AND_CHANGES.md
└── src/
    ├── AppConfig.h           pins, AP contract, timing, limits
    ├── AppState.h/.cpp       screens, settings, runtime state
    ├── ClockManager.h/.cpp   software clock + optional DS3231
    ├── StorageManager.h/.cpp EEPROM record + LittleFS wallpaper
    ├── DisplayManager.h/.cpp Adafruit SSD1306 adapter
    ├── Graphics.h/.cpp       original 1-bit framebuffer primitives
    ├── OriginalAssets.*      one-unit PROGMEM asset accessors
    ├── WatchFaces.*          all 11 original faces
    ├── MenuRenderer.*        original icon carousels and lists
    ├── Apps.*                stopwatch/calculator/torch/games
    ├── InputManager.*        optional physical buttons + dispatcher
    ├── UiController.*        central screen state machine
    ├── WiFiManager.*         AP+STA lifecycle
    ├── Dashboard.*           mobile HTML/CSS/JS in PROGMEM
    ├── WebServerManager.*    HTTP routes and validation
    ├── NWatchApp.*           setup/loop orchestration
    └── upstream/             original NWatch resources, unchanged
```

---

## Supported and unsupported

Preserved/ported:

- 11 faces in exact order: `NORMAL`, `SCAN`, `ANALOG`, `PIXEL`, `MINIMAL`,
  `DATA`, `RAIN`, `MATRIX`, `CLOCK`, `BIGTIME`, `CUBE`.
- Main menu, app menu, games, settings, time/date editor, sleep selector,
  diagnostics, about, alarm, display settings, FPS overlay.
- Stopwatch, calculator, OLED torch/strobe, Breakout, Car Dodge.
- Original fonts, icons, bitmaps and carousel/selector animations.
- 4 brightness levels, inversion, sleep timeout, visual alarm flash.
- Versioned EEPROM persistence with CRC and debounced writes.
- Optional DS3231 detection; absence is non-fatal.
- AP+STA Wi-Fi, dashboard, wallpaper upload.

Explicitly unsupported on this hardware:

- Bluetooth, BLE, ANCS notification forwarding.
- Battery voltage/percentage display.
- Audible alarm / buzzer.
- External flashlight LED (the torch is the OLED itself).
- ESP32 deep-sleep behavior (the ESP8266 keeps the AP/web server alive and only
  turns the OLED panel off).
- Physical buttons are disabled by default (`ENABLE_PHYSICAL_BUTTONS = false`);
  the phone is the committed input device. The input abstraction is ready for
  later wiring.

---

## Troubleshooting first

- **Blank OLED:** confirm 3V3, GND, SDA=D2, SCL=D1, and address `0x3C`. Look for
  `[OLED] SSD1306 init failed` in Serial Monitor.
- **No AP:** look for `[WIFI] AP ... FAILED`; try a full power cycle and the
  `All Flash Contents` erase option.
- **Dashboard loads but buttons fail:** confirm you are on `192.168.4.1` (not a
  cached old address) and that the browser is connected to `N-WATCH`.
- **Home Wi-Fi does not connect:** the AP must still work. Check the STA status
  on the Connection screen or the Settings tab. Use only 2.4 GHz networks.
- **Upload port problems:** install `dmesg | tail`, check
  `/dev/ttyUSB*`/`/dev/ttyACM*`, and add the user to the `dialout` group.

See `docs/MANUAL_TEST_PLAN.md` for the full first-run checklist.

---

## License and credits

- Original **NWatch** by **Zak Kemble**.
- ESP32-C3 rebuild for **Huy Vector**, NWatch 6.7.2.
- This ESP8266 port is licensed under **GPLv3**. See `LICENSE.txt` and
  `docs/ATTRIBUTION_AND_CHANGES.md`.
- The original resource headers in `src/upstream/` are included unchanged.
  The mobile dashboard and wallpaper feature are new ESP8266-side additions and
  are clearly separated from upstream behavior.
# NOVA
