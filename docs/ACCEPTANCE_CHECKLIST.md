# Acceptance checklist

Two kinds of status are tracked separately:

- **Compile/code:** verified in this workspace.
- **Hardware:** must be checked on the real NodeMCU after the manual upload.
  Nothing in this project claims a hardware pass.

| # | Acceptance criterion | Where implemented | Compile/code status | Hardware status |
| --- | --- | --- | --- | --- |
| 1 | Arduino IDE opens the sketch as a normal ESP8266 project | `N-WATCH-ESP8266.ino`, flat `src/` | Verified with `arduino-cli` | To check in Arduino IDE |
| 2 | Compile succeeds for NodeMCU ESP8266 | whole sketch | **Pass.** `esp8266:esp8266:nodemcuv2`, core 3.1.2, `--warnings all`, zero warnings | n/a |
| 3 | Existing wiring and OLED at `0x3C` work without changes | `AppConfig.h`, `DisplayManager` | D2/D1, `0x3C`, Adafruit SSD1306 | **Pending upload** |
| 4 | AP `N-WATCH` / `watch1234` and `192.168.4.1` work | `WiFiManager`, `AppConfig.h` | AP+STA, fixed credentials/IP | **Pending upload** |
| 5 | AP remains available with STA blank or router disconnected | `WiFiManager::applySta/tick` | AP is never torn down by STA failure; retries are non-blocking | **Pending upload** |
| 6 | Dashboard changes each of the 11 original faces on the OLED | `Dashboard`, `/api/watchface`, `UiController::setWatchFace`, `WatchFaces` | Exact order/names implemented | **Pending upload** |
| 7 | Main menu/settings/apps/games navigable with virtual controls | `UiController::dispatch`, dashboard Controls tab | Same dispatcher for HTTP, buttons and direct opens | **Pending upload** |
| 8 | Stopwatch, calculator, OLED torch, Breakout, Car Dodge work | `Apps` | Ported from upstream logic; compile clean | **Pending upload** |
| 9 | Time/date and alarm configuration work; alarm is visual only | `ClockManager`, `UiController` alarm flash | Software clock + optional DS3231; 30 s inversion flash, no sound | **Pending upload** |
| 10 | Brightness, invert, FPS, sleep work; sleep leaves Wi-Fi active | `UiController`, `DisplayManager` | 4 contrast levels, inversion, FPS overlay, OLED-panel-off sleep | **Pending upload** |
| 11 | Settings persist across reset without constant flash writes | `StorageManager` | Versioned EEPROM record, CRC, 2.2 s debounce, 30 min checkpoint | **Pending upload** |
| 12 | RTC is optional and absent hardware does not break boot | `ClockManager` | DS3231 probe at `0x68`, software-clock fallback | **Pending upload** |
| 13 | No ESP32 headers/APIs or NimBLE/ANCS in the build | source tree | Only ESP8266/Arduino/Adafruit/Wire/LittleFS/EEPROM APIs; BLE sources absent | Verified by compile |
| 14 | No fabricated battery percentage or BLE notification feature | `DATA`, `DIAGNOSTICS`, `CONNECT`, docs | Battery icon omitted; BLE marked unsupported; no fake notifications | Review on device |
| 15 | Original assets, credits and GPLv3 are preserved | `src/upstream/`, `OriginalAssets`, `LICENSE.txt`, attribution doc | Resource headers and license are byte-identical to the supplied source | n/a |
| 16 | No hardware was flashed automatically | build process | Compile only; no upload command was run | n/a |

## Compile evidence

```text
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 --warnings all main/N-WATCH-ESP8266
```

Last recorded result:

```text
RAM   45,596 / 80,192 bytes (56%)
IRAM  61,535 / 65,536 bytes (93%, includes 32 KB instruction cache)
Flash 392,048 / 1,048,576 bytes (37%)
warnings: 0
```

The toolchain itself prints two Python `SyntaxWarning`s from
`elf2bin.py`; they belong to the ESP8266 core packaging and are unrelated to
this sketch.

## How to complete the hardware side

Follow `MANUAL_TEST_PLAN.md` after uploading from Arduino IDE. Record the
Serial Monitor output, the `/api/status` JSON, and any failed checklist item in
the failure-report template at the end of that document.
