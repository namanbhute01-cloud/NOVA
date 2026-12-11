# Hardware wiring

## Required: OLED

The board is a **NodeMCU ESP8266 (ESP-12E / 4 MB)**. Keep the existing proven
wiring; no change is required for this firmware.

| OLED pin | NodeMCU pin | ESP8266 GPIO | Notes |
| --- | --- | --- | --- |
| VCC | **3V3** | — | Use the 3.3 V rail. Do not use 5 V for the display logic. |
| GND | GND | — | Common ground |
| SDA | **D2** | GPIO4 | I2C data |
| SCL | **D1** | GPIO5 | I2C clock |
| — | — | — | Address **`0x3C`**, 128x64 SSD1306 |

The firmware initializes the bus explicitly:

```text
Wire.begin(D2, D1);
Wire.setClock(400000);
Adafruit_SSD1306 display(128, 64, &Wire, -1);
display.begin(SSD1306_SWITCHCAPVCC, 0x3C, true, false);
```

The final `false` tells Adafruit not to reinitialize `Wire` and override the
D2/D1 pins. If your OLED is `0x3D` instead of `0x3C`, change `OLED_ADDRESS` in
`src/AppConfig.h` after confirming with an I2C scanner.

Do **not** connect the OLED to 5 V unless the specific module has a regulator
and level shifters and you accept the risk. The common 4-pin modules are
3.3 V compatible.

---

## Optional: DS3231 RTC

No RTC is installed now. The firmware detects one without recompilation.

| DS3231 pin | NodeMCU pin | Notes |
| --- | --- | --- |
| VCC | 3V3 | Do not use 5 V logic |
| GND | GND | Common ground |
| SDA | D2 / GPIO4 | Same I2C bus as OLED |
| SCL | D1 / GPIO5 | Same I2C bus as OLED |
| — | — | Address **`0x68`** |

If present, the clock reads it at boot and periodically, and writes it when the
phone syncs time or the on-device editor changes the time. If absent or
failing, the software clock keeps running and boot is unaffected. Some DS3231
modules include pull-up resistors; the OLED module usually does too. If both
have strong pull-ups, the bus still normally works at 400 kHz, but you can
lower `Wire.setClock` to 100000 in `DisplayManager.cpp` if you see I2C errors.

A CR2032 in the DS3231 module is only for RTC backup, not for the ESP8266.

---

## Optional: three push buttons

Not wired or committed for this iteration. The phone dashboard is the input
method. If you later add buttons, they must be **active-low to GND** and use
the internal pull-ups:

| Function | Pin | ESP8266 GPIO | Behavior |
| --- | --- | --- | --- |
| LEFT | D5 | GPIO14 | previous item / previous face |
| SELECT | D6 | GPIO12 | enter / action |
| RIGHT | D7 | GPIO13 | next item / next face |

Hold **SELECT** for 400 ms to go back one level (the upstream `LONG_SELECT`
behavior). There is no dedicated BACK button.

To enable them:

1. Open `src/AppConfig.h`.
2. Change `ENABLE_PHYSICAL_BUTTONS` to `true`.
3. Recompile and upload.
4. Verify your board's D5/D6/D7 pins are free and not used by another shield.

`InputManager` debounces 18 ms and calls the same `UiController::dispatch()` as
the phone. Do not use the ESP8266 boot-strapping pins for buttons without
checking the board schematic; D5/D6/D7 are safe choices on a standard NodeMCU.

---

## Not connected / not supported

- **Battery sensor:** none. The firmware does not show a percentage.
- **Buzzer:** none. The alarm is a visual display flash only.
- **External LED torch:** none. The torch app uses the OLED white screen.
- **BLE/ANCS:** the ESP8266 has no Bluetooth radio. No BLE wiring exists.
- **Rotary encoder:** not used.

---

## Power and safety

- Power the NodeMCU from a stable USB port or a 5 V supply into `VIN` (not
  simultaneously in a conflicting way). The 3V3 pin powers the OLED.
- The ESP8266 peak current during Wi-Fi transmission can exceed a weak USB
  port's capability. If the board resets when Wi-Fi starts, try another USB
  cable/port or a supply with at least 500 mA.
- Do not connect 5 V signals to ESP8266 GPIOs. They are 3.3 V only.
- Disconnect USB before changing wiring.
- The OLED is fragile; avoid hot-plugging SDA/SCL while powered.

---

## Quick electrical checks

1. With the OLED connected and the board powered, the display should light
   (often with random pixels) before the sketch starts.
2. Run an I2C scanner if you have one; the OLED should appear at `0x3C`, and an
   optional DS3231 at `0x68`.
3. If the OLED is blank but the serial log says `[OLED] SSD1306 128x64 ready`,
   check contrast/brightness and the module's reset pin (some 7-pin modules
   need RST tied high).
4. If the log says `[OLED] SSD1306 init failed at 0x3C`, check power, SDA/SCL
   orientation and the address.
