# Manual test plan

This checklist is for the **first hardware run**. The build environment could
compile the sketch, but it did not flash or electrically test a NodeMCU. Tick
each item on the actual watch and record failures with Serial Monitor output.

---

## A. Before upload

- [ ] OLED wired to **3V3, GND, D2 (SDA), D1 (SCL)**, address `0x3C`.
- [ ] No 5 V signal is connected to an ESP8266 GPIO.
- [ ] Arduino IDE has the **esp8266** board core installed.
- [ ] **Adafruit SSD1306**, **Adafruit GFX Library** and **Adafruit BusIO** are
      installed.
- [ ] Board is **NodeMCU 1.0 (ESP-12E Module)**.
- [ ] Upload speed is **115200**.
- [ ] Flash size is a 4 MB layout with a filesystem, e.g.
      **4MB (FS:2MB OTA:~1019KB)**.
- [ ] First upload uses **Erase Flash: All Flash Contents**.
- [ ] Serial Monitor is closed during upload (it can hold the port).

**Compile check:** the sketch verifies without errors and without warnings. The
known local build used ESP8266 core 3.1.2 and required about 56% RAM / 37%
flash.

---

## B. Upload and boot

- [ ] Upload completes and the board resets.
- [ ] Serial Monitor at **115200** shows a banner and then, in some order:
  - [ ] `[FS] LittleFS mounted ...`
  - [ ] `[STORE] settings record loaded` (or defaults on a clean flash)
  - [ ] `[STATE] face=...`
  - [ ] `[OLED] SSD1306 128x64 ready at 0x3C (SDA D2, SCL D1)`
  - [ ] `[RTC] no DS3231 at 0x68 - software clock in use` (if no RTC)
  - [ ] `[WIFI] AP N-WATCH up at 192.168.4.1`
  - [ ] `[WEB] dashboard listening at http://192.168.4.1/`
  - [ ] `[BOOT] ready, heap=...`
- [ ] No password appears anywhere in the serial log.
- [ ] The OLED shows the short boot splash, then the watch face.
- [ ] Every ~10 s a `[STATUS] heap=... fps=... screen=... face=... ap=...
      clients=... sta=...` line appears.
- [ ] Free heap is reported and is plausibly above ~20 KB during normal use
      (record the exact value).

If the OLED init fails, stop here and capture the full serial log. Do not change
wiring until the failure reason is known.

---

## C. AP and dashboard

- [ ] On a phone, the Wi-Fi list shows **`N-WATCH`**.
- [ ] Password **`watch1234`** joins successfully.
- [ ] Opening **`http://192.168.4.1`** loads the dashboard with no internet.
- [ ] The Home tab eventually shows the watch time, date, face and screen.
- [ ] Home shows AP `N-WATCH up`, `192.168.4.1`, client count ≥ 1.
- [ ] Home shows free heap and an FPS value (target 8–12 FPS with Wi-Fi on).
- [ ] Home shows RTC `Not fitted` when no DS3231 is connected.
- [ ] Tabs switch: Home, Watch Faces, Controls, Settings, Apps, Wallpapers.
- [ ] Browser refresh and status polling do **not** crash or reset the watch.

Record the first `[STATUS]` line after opening the dashboard.

---

## D. All 11 watch faces

On the **Watch Faces** tab, tap each face and confirm the physical OLED. The
order must be exactly:

| # | Name | Expected appearance | Pass |
| --- | --- | --- | --- |
| 1 | `NORMAL` | date at top, large bitmap time, smaller seconds, `NET AP/STA` and `SLP...` footer, rolling digits each second | [ ] |
| 2 | `SCAN` | large time with a moving scan-line rack at the bottom; seconds in corner | [ ] |
| 3 | `ANALOG` | small round analog dial on the left, digital time and `SEC` on the right | [ ] |
| 4 | `PIXEL` | large hour digits on the left, minute and second digits on the right, different vertical scales | [ ] |
| 5 | `MINIMAL` | large four-digit time, seconds bottom-right | [ ] |
| 6 | `DATA` | `ESP8266`, `TIME`, `DATE`, `WIFI AP+STA`, `SLEEP` status lines (no fake battery) | [ ] |
| 7 | `RAIN` | procedural falling rain/static and a large time | [ ] |
| 8 | `MATRIX` | large time digits plus ten lanes of falling characters | [ ] |
| 9 | `CLOCK` | numbered analog dial (12/3/6/9), hour/minute/second hands | [ ] |
| 10 | `BIGTIME` | very large centered `HH:MM` | [ ] |
| 11 | `CUBE` | rotating wireframe cube with large hour and minute numbers | [ ] |

Also check:

- [ ] Tapping a face while `WATCH` is visible plays the original circular
      face-selector animation.
- [ ] Tapping a face while another screen is open returns to the watch face.
- [ ] No built-in face artwork was replaced by a wallpaper.
- [ ] Face selection persists after a reset (see section J).

---

## E. Virtual controls and original menus

On the **Controls** tab and/or with the future buttons:

- [ ] `LEFT` / `RIGHT` move the main menu cursor.
- [ ] `SELECT` enters the highlighted item.
- [ ] `BACK` goes up one level (same tree as upstream `LONG_SELECT`).
- [ ] `HOME`/`LONG_BACK` returns directly to the watch face.
- [ ] Main menu order and icons: `SETTINGS`, `STOPWATCH`, `GAMES`, `ALARMS`,
      `CONNECT`, `APPS`, `EXIT`.
- [ ] `CONNECT` opens a **Wi-Fi** connection screen (not a fake BLE pairing
      screen).
- [ ] The icon carousel introductions animate; they do not block HTTP.
- [ ] The watch face's LEFT/RIGHT selector animation works.
- [ ] The original `SLEEP` arc selector spins and slides.

---

## F. Apps and games

### Stopwatch

- [ ] Open `STOPWATCH`; display shows `00:00.00` (or the original style).
- [ ] `SELECT` starts it; digits advance.
- [ ] `SELECT` again stops it.
- [ ] `LEFT` resets it.
- [ ] Dashboard Start/Stop/Reset also work and agree with the OLED.

### Calculator

- [ ] `LEFT` decrements the current step; `RIGHT` increments.
- [ ] `SELECT` advances through the original 7 steps (1, 2, 4, ...).
- [ ] Value clamps at ±999999; no crash.

### Torch

- [ ] Open `TORCH`; the OLED becomes fully white.
- [ ] `SELECT` cycles the original strobe timing.
- [ ] Leaving by `BACK` or `HOME` restores normal contrast and the menu.
- [ ] There is no claim of an external LED.

### Breakout

- [ ] `LEFT`/`RIGHT` move the paddle.
- [ ] Ball bounces, bricks disappear, score/hearts are drawn.
- [ ] `SELECT` or `BACK` leaves the game.

### Car Dodge

- [ ] `LEFT`/`RIGHT` move the car.
- [ ] Enemy moves down, score increments, collision resets the score.
- [ ] `SELECT` or `BACK` leaves the game.

### Alarm screen

- [ ] `ALARMS` shows enable state, hour and minute.
- [ ] `LEFT` changes hour, `RIGHT` changes minute.
- [ ] `SELECT` toggles the alarm.
- [ ] The screen states **visual flash only** (no sound).

---

## G. Time, alarm and sleep

### Time/date

- [ ] Settings → **Sync phone time now** updates the OLED and dashboard.
- [ ] Manual `datetime-local` entry sets the expected local time.
- [ ] Timezone-only sync changes the displayed local hour.
- [ ] On-device `TIME & DATE`: `SELECT` moves through HOUR, MINUTE, DAY,
      MONTH, YEAR; `LEFT`/`RIGHT` adjust; completing the fifth field saves.
- [ ] After a reset, the clock resumes near the last saved time (software clock
      drift is expected without an RTC).

### Alarm

- [ ] Set the alarm 1–2 minutes ahead, enable it, and leave the watch on.
- [ ] At the matching minute, the OLED wakes (if asleep) and visibly
      inverts/flashes for about 30 seconds.
- [ ] The display returns to the configured inversion afterward.
- [ ] No sound is produced and the UI does not claim one.
- [ ] Disable the alarm; it does not trigger again.

### Sleep

- [ ] Set `SLEEP` to `5S` and stop touching the watch.
- [ ] After ~5 s the OLED panel turns off, but the dashboard still loads and
      `/api/status` keeps responding.
- [ ] Sending `LEFT`, a face change, or a settings action wakes the panel.
- [ ] `ALWAYS ON` prevents sleep.
- [ ] Opening the dashboard alone (status polling) does not keep the display
      awake forever.

---

## H. Display settings

- [ ] Brightness cycles through all 4 levels with visibly different contrast.
- [ ] Invert flips black/white; it persists after reset.
- [ ] FPS overlay toggles and shows a plausible 8–12 FPS (the number can vary).
- [ ] Torch brightness is restored after leaving the torch app.
- [ ] No flicker or I2C lock-up during rapid face changes.

---

## I. Wi-Fi AP + STA behavior

1. **Blank STA** (default):
   - [ ] AP `N-WATCH` is up.
   - [ ] Dashboard loads.
   - [ ] Settings → STA status says not configured.
   - [ ] No reset or AP dropout.

2. **Wrong STA password**:
   - [ ] Save a 2.4 GHz SSID with a wrong password.
   - [ ] The AP remains available; station status shows a failure/disconnect.
   - [ ] Correcting the password (or clearing it) works without losing the AP.

3. **Correct 2.4 GHz home Wi-Fi**:
   - [ ] STA connects; dashboard shows the STA IP and RSSI.
   - [ ] AP remains up with its own `192.168.4.1` address.
   - [ ] Watch time continues; no reboot loop.

4. **Router powered off**:
   - [ ] AP remains reachable after the STA link drops.
   - [ ] Retries do not block the UI.

The ESP8266 is 2.4 GHz only; a 5 GHz-only SSID will not connect.

---

## J. Persistence

- [ ] Change face to `BIGTIME`, brightness to High, invert on, FPS on, sleep to
      `5M`, alarm to a known time and enable it.
- [ ] Let the dashboard show the settings applied.
- [ ] Wait at least ~3 seconds for the debounced EEPROM save, then power-cycle
      the board (unplug USB, wait, reconnect).
- [ ] After boot, the same face/brightness/invert/FPS/sleep/alarm values return.
- [ ] The time is close to the last saved epoch (software drift expected).
- [ ] Serial shows no repeated `[STORE] settings saved` lines when nothing is
      changing (no per-second flash writes).
- [ ] Settings survive a sketch-only re-upload.

If you use **Erase Flash: All Flash Contents**, settings are intentionally
reset.

---

## K. Optional RTC

- [ ] With no DS3231: boot succeeds, diagnostics shows RTC `MISS`, no hang.
- [ ] With a DS3231 fitted later at `0x68`: reboot, Serial shows RTC present,
      diagnostics shows `OK`, time changes survive a power cycle.
- [ ] Phone sync writes the RTC time.
- [ ] Removing the RTC returns to the software clock without breaking boot.

Do not wire the RTC just to test if you do not have one; absence is the
expected current setup.

---

## L. Wallpaper (additive feature)

- [ ] Open **Wallpapers**, choose a photo.
- [ ] Preview is centre-cropped to 128x64, black/white, with a working threshold
      and invert checkbox.
- [ ] **Upload 1024-byte bitmap** succeeds.
- [ ] **Show on watch** displays the bitmap on the OLED.
- [ ] Built-in faces are still intact; selecting a face leaves wallpaper mode.
- [ ] **Remove wallpaper** deletes it; attempting to show it again returns a
      clear “no wallpaper stored” error.
- [ ] Uploading a non-image or cancelling the file picker does not crash.
- [ ] A 1,023-byte or 1,025-byte raw POST is rejected.

The wallpaper is optional and is not part of NWatch 6.7.2.

---

## M. API validation and security

From a device connected to the AP:

- [ ] `GET /api/status` returns JSON and contains **no** passwords.
- [ ] `POST /api/navigation` without `X-NWATCH-Token` returns `401`.
- [ ] Wrong token returns `403`.
- [ ] `{"command":"NOPE"}` returns `400`.
- [ ] `{"index":11}` returns `400`.
- [ ] `{"brightness":99}` returns `400`.
- [ ] Invalid JSON returns `400`.
- [ ] `GET /api/settings` returns `405` with `Allow: POST`.
- [ ] Unknown route returns `404`.
- [ ] `POST /api/wifi` with a 1-character password returns `400`.
- [ ] `POST /api/wallpaper` with the wrong body size returns `400`.
- [ ] No route accepts a filesystem path.

Remember that the write token is embedded in the served page; this is a
prototype guard, not real authentication. Do not port-forward the watch.

---

## N. Unsupported features / honesty checks

- [ ] `DIAGNOSTICS` and `ABOUT` name **ESP8266**, **SSD1306**, Wi-Fi and RTC,
      not ESP32-C3/SH1106/BLE.
- [ ] No battery icon or battery percentage is presented as real.
- [ ] No BLE pairing or notification claim is presented as working.
- [ ] Alarm is visual only.
- [ ] Torch is the OLED, not an external LED.
- [ ] The serial log and dashboard do not print Wi-Fi passwords.
- [ ] Physical buttons can remain unwired; the phone is sufficient.

---

## O. Failure report template

If something fails, send:

```text
Board: NodeMCU ESP8266 4MB
Arduino IDE / core version:
Flash size setting:
Upload speed:
Wiring: VCC=3V3 GND=GND SDA=D2 SCL=D1 (yes/no)
OLED address found by scanner:
What you did:
What you expected:
What happened:
Full Serial Monitor log from reset:
Dashboard /api/status JSON (if reachable):
```

Attach a photo of the OLED if the issue is visual. Do not repeatedly re-upload
while changing multiple things at once; change one variable per test.
