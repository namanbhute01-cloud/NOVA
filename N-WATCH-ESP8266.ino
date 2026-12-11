/*
 * N-WATCH-ESP8266
 *
 * Arduino IDE sketch entry point for the NodeMCU ESP8266 (ESP-12E) port of
 * NWatch 6.7.2. All implementation lives under src/.
 *
 * Original NWatch by Zak Kemble, ESP32-C3 rebuild by Huy Vector.
 * This port is licensed under GPLv3. See LICENSE.txt.
 */
#include "src/NWatchApp.h"

nw::NWatchApp app;

void setup() { app.begin(); }

void loop() { app.loop(); }
