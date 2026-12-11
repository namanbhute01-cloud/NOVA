/*
 * Dashboard page stored in flash (PROGMEM), not in RAM.
 *
 * The HTML is deliberately self-contained: no CDN, no external fonts and no
 * internet connection is needed. It is served only from the watch's AP/STA
 * origin.
 */
#pragma once

#include <Arduino.h>

extern const char DASHBOARD_HTML[] PROGMEM;
extern const size_t DASHBOARD_HTML_LEN;
