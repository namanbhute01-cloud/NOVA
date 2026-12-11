# Mobile API

Base URL: **`http://192.168.4.1`**

Connect the phone to Wi-Fi SSID **`N-WATCH`** (password **`watch1234`**).
The dashboard is served from `/`. The API is same-origin; no CORS headers are
sent. There is no HTTPS.

All JSON responses contain `"ok": true` or `"ok": false`. Write routes require
this header:

```http
X-NWATCH-Token: watch1234
```

This token is the AP password used as a prototype CSRF guard. It is embedded in
the dashboard page. It is **not** strong authentication. Never expose the
device to the public internet.

Request JSON bodies are limited to **600 bytes**. Unknown fields are rejected
with `400`.

---

## Method / token matrix

| Route | Method | Token | Purpose |
| --- | --- | --- | --- |
| `/` and `/index.html` | GET | no | Dashboard HTML from PROGMEM |
| `/api/status` | GET | no | Full device/watch state |
| `/api/navigation` | POST | yes | LEFT / SELECT / RIGHT / BACK / LONG_BACK |
| `/api/watchface` | POST | yes | Select face 0..10 |
| `/api/settings` | POST | yes | Brightness, invert, FPS, sleep, alarm |
| `/api/time` | POST | yes | Phone epoch or local date/time |
| `/api/alarm` | POST | yes | Alarm enable/hour/minute |
| `/api/stopwatch` | POST | yes | Start / stop / reset / toggle |
| `/api/wifi` | POST | yes | Optional home STA credentials |
| `/api/open` | POST | yes | Open an original screen by name |
| `/api/wallpaper` | POST | yes | Raw 1,024-byte 128x64 bitmap |
| `/api/wallpaper` | DELETE | yes | Remove custom wallpaper |

GET on a POST-only route returns `405` with an `Allow` header. Unknown paths
return JSON `404`. Requests with the wrong method on a route return `405`.

---

## `GET /api/status`

No token. Example shape (values are illustrative):

```json
{
  "ok": true,
  "device": {
    "name": "N-WATCH-ESP8266",
    "version": "1.0.0",
    "heap": 41000,
    "maxBlock": 32000,
    "fragmentation": 12,
    "uptime": 1234,
    "fps": 12
  },
  "time": {
    "epoch": 1765555200,
    "tzOffsetMinutes": 330,
    "local": "2026-12-12 17:30:00"
  },
  "ui": {
    "screen": "WATCH",
    "face": 0,
    "faceName": "NORMAL",
    "brightness": 1,
    "invert": false,
    "fps": false,
    "sleepMode": 5,
    "sleepName": "ALWAYS ON",
    "asleep": false,
    "alarmFlashing": false
  },
  "alarm": {
    "enabled": false,
    "hour": 7,
    "minute": 0
  },
  "network": {
    "ap": {
      "ssid": "N-WATCH",
      "up": true,
      "ip": "192.168.4.1",
      "clients": 1
    },
    "sta": {
      "configured": false,
      "connected": false,
      "status": "IDLE",
      "ip": "0.0.0.0",
      "rssi": 0
    }
  },
  "rtc": {
    "present": false,
    "valid": false
  },
  "storage": {
    "wallpaper": false
  },
  "stopwatch": {
    "running": false,
    "elapsedMs": 0
  }
}
```

`time.local` is local wall-clock time derived from the software/RTC clock and
`tzOffsetMinutes` (minutes **east** of UTC). No SSID password, AP password, or
stored home password is ever returned.

`ui.screen` uses the state names from `AppState.cpp`, e.g. `WATCH`, `MENU`,
`SETTINGS`, `TIME & DATE`, `STOPWATCH`, `DIAGNOSTICS`, `CAR DODGE`.

---

## Compact state response

Many write routes return the UI subset:

```json
{
  "ok": true,
  "screen": "WATCH",
  "face": 0,
  "faceName": "NORMAL",
  "brightness": 1,
  "invert": false,
  "fps": false,
  "sleepMode": 5,
  "sleepName": "ALWAYS ON",
  "alarm": {
    "enabled": false,
    "hour": 7,
    "minute": 0
  },
  "time": {
    "local": "2026-12-12 17:30:00",
    "epoch": 1765555200,
    "tzOffsetMinutes": 330
  }
}
```

---

## `POST /api/navigation`

```json
{ "command": "LEFT" }
```

Allowed: `LEFT`, `SELECT`, `RIGHT`, `BACK`, `LONG_BACK`.

- `BACK` follows the original `goBack()` tree.
- `LONG_BACK` returns to the watch face from any screen.
- Any navigation wakes a sleeping display.

Returns the compact state response.

---

## `POST /api/watchface`

```json
{ "index": 3 }
```

`index` must be **0..10**:

```text
0 NORMAL   1 SCAN    2 ANALOG   3 PIXEL    4 MINIMAL
5 DATA     6 RAIN    7 MATRIX   8 CLOCK     9 BIGTIME  10 CUBE
```

Changes the real OLED. If the watch face is already visible, the original
900 ms selector transition is played using the previous frame. If another
screen is open, the watch screen is entered immediately. Returns compact state.

---

## `POST /api/settings`

All fields are optional, but at least one useful value should be present.
Unknown fields are rejected.

```json
{
  "brightness": 2,
  "invert": false,
  "fps": true,
  "sleepMode": 3,
  "alarmEnabled": true,
  "alarmHour": 6,
  "alarmMinute": 45
}
```

| Field | Type | Range / note |
| --- | --- | --- |
| `brightness` | integer | 0..3 (dim, low, medium, high) |
| `invert` | boolean | hardware display inversion |
| `fps` | boolean | original FPS overlay |
| `sleepMode` | integer | 0=5 s, 1=10 s, 2=20 s, 3=5 min, 4=10 min, 5=always on |
| `alarmEnabled` | boolean | visual alarm only |
| `alarmHour` | integer | 0..23 |
| `alarmMinute` | integer | 0..59 |

Settings are persisted after a debounce; a time edit saves immediately. The
chosen brightness/sleep/invert values affect the real panel immediately.
Returns compact state.

---

## `POST /api/time`

### Phone time sync (preferred)

```json
{
  "epoch": 1765555200,
  "tzOffsetMinutes": 330
}
```

- `epoch`: Unix seconds in **2024-01-01 through 2099-12-31**.
- `tzOffsetMinutes`: optional, **-720..840**, minutes east of UTC. Use
  `-new Date().getTimezoneOffset()` in JavaScript. If omitted, the current
  offset is kept.

The browser must send a real timestamp. The watch keeps a `millis()`-based
software clock between syncs and writes an optional DS3231 if fitted.

### Local date/time

```json
{
  "year": 2026,
  "month": 12,
  "day": 12,
  "hour": 17,
  "minute": 30,
  "second": 0
}
```

`year` 2024..2099, `month` 1..12, `day` validated against the month/leap year,
`hour` 0..23, `minute`/`second` 0..59. `year`, `month`, `day`, `hour`, `minute`
are required; `second` defaults to 0. Do not combine local fields with
`tzOffsetMinutes`; use the epoch form for a timezone change.

Returns compact state.

---

## `POST /api/alarm`

At least one field is required. This is a convenience variant of the alarm
fields in `/api/settings`.

```json
{ "enabled": true, "hour": 6, "minute": 45 }
```

The alarm is visual only: the OLED inverts/flashes for about 30 seconds at the
matching minute. There is no buzzer. Returns compact state.

---

## `POST /api/stopwatch`

```json
{ "action": "start" }
```

Allowed: `start`, `stop`, `reset`, `toggle`. The stopwatch runs in real time
whether the stopwatch screen is open or not. Response:

```json
{ "ok": true, "running": true, "elapsedMs": 12340 }
```

---

## `POST /api/wifi`

```json
{ "ssid": "MyHome2G", "password": "home-password" }
```

Or send both blank to forget the home network:

```json
{ "ssid": "", "password": "" }
```

Validation:

- `ssid` max 32 characters, `password` max 64.
- ASCII control characters are rejected.
- If a password is supplied with an SSID, it must be 8..64 characters (WPA).
- Password without SSID is rejected.
- Blank SSID clears credentials; the AP remains active.

Passwords are stored in EEPROM, never returned in status JSON and never
printed to Serial. Response:

```json
{
  "ok": true,
  "sta": { "configured": true, "connected": false, "status": "NO_SSID" },
  "ap": { "up": true }
}
```

The AP `N-WATCH` stays available regardless of STA state. Reconnection retries
are non-blocking every 15 seconds.

---

## `POST /api/open`

Opens an original screen through the same state machine. `WALLPAPER` requires a
stored wallpaper.

```json
{ "screen": "STOPWATCH" }
```

Accepted names (case-sensitive):

```text
WATCH, MENU, APPS, GAMES, ALARMS, SETTINGS, DIAG, DIAGNOSTICS,
STOPWATCH, CALC, CALCULATOR, TORCH, BREAKOUT, CARDODGE, "CAR DODGE",
SETTIME, "TIME & DATE", SLEEPSET, SLEEP, DISPSET, DISPLAY,
ABOUT, CONNECTION, CONNECT, WALLPAPER
```

`CONNECT`/`CONNECTION` is the Wi-Fi/connection status screen (not BLE).
Returns compact state.

---

## `POST /api/wallpaper`

Raw binary body, **exactly 1,024 bytes**, content type
`application/octet-stream` (the firmware does not depend on the content type;
it checks the body length).

Format:

```text
one bit per pixel, 128x64, page-major
byte index = x + (y >> 3) * 128
bit = y & 7 (LSB is the top pixel of the page)
1 = white pixel, 0 = black
```

The dashboard performs the image-to-bitmap conversion in the browser
(centre-cropped to fill, threshold luminance, optional invert). The watch writes the file
to LittleFS and makes it available as an additive `WALLPAPER` screen. It never
replaces built-in face assets. A LittleFS failure returns `503`; a wrong body
size returns `400`.

Success:

```json
{ "ok": true, "bytes": 1024, "wallpaper": true }
```

## `DELETE /api/wallpaper`

Removes `/wallpaper.bin` and leaves any open wallpaper screen. Response:

```json
{ "ok": true, "wallpaper": false }
```

---

## Error responses

```json
{ "ok": false, "error": "message" }
```

| Status | Meaning |
| --- | --- |
| `400` | Malformed JSON, unknown field, out-of-range value, wrong upload size |
| `401` | Missing `X-NWATCH-Token` |
| `403` | Wrong token |
| `404` | Unknown path |
| `405` | Wrong method; `Allow` header is present |
| `409` | `WALLPAPER` requested but none stored |
| `500` | Internal save/encode failure |
| `503` | LittleFS unavailable for wallpaper upload |

Examples with curl from a phone or Linux machine connected to the AP:

```bash
curl http://192.168.4.1/api/status

curl -X POST http://192.168.4.1/api/navigation \
  -H 'Content-Type: application/json' \
  -H 'X-NWATCH-Token: watch1234' \
  -d '{"command":"SELECT"}'

curl -X POST http://192.168.4.1/api/watchface \
  -H 'Content-Type: application/json' \
  -H 'X-NWATCH-Token: watch1234' \
  -d '{"index":9}'

curl -X POST http://192.168.4.1/api/time \
  -H 'Content-Type: application/json' \
  -H 'X-NWATCH-Token: watch1234' \
  -d "{\"epoch\":$(date +%s),\"tzOffsetMinutes\":0}"
```

The firmware rejects arbitrary filesystem paths; the only writable file path is
the fixed `/wallpaper.bin`. There is no generic file browser or upload route.
