/*
 * SSD1306 hardware adapter. All other modules draw into Graphics and only this
 * class knows about Adafruit_SSD1306 or the display's command set.
 */
#pragma once

#include <Adafruit_SSD1306.h>
#include <Arduino.h>

#include "AppConfig.h"

namespace nw {

class DisplayManager {
 public:
  bool begin();
  void present(const uint8_t* framebuffer, bool force = false);
  void setContrastLevel(uint8_t level);
  void setContrastRaw(uint8_t value);
  void setInverted(bool inverted);
  void setDisplayOn(bool on);
  void clearPanel();

  bool ready() const { return ready_; }
  bool inverted() const { return inverted_; }
  bool displayOn() const { return displayOn_; }
  uint8_t contrastLevel() const { return contrastLevel_; }
  uint32_t frameCounter() const { return frameCounter_; }

 private:
  bool transmitFrame();

  Adafruit_SSD1306 display_{DISPLAY_WIDTH, DISPLAY_HEIGHT, &Wire, -1};
  bool ready_ = false;
  bool inverted_ = false;
  bool displayOn_ = true;
  uint8_t contrastLevel_ = 1;
  uint8_t contrastApplied_ = 0xFF;
  uint32_t frameCounter_ = 0;
};

}  // namespace nw
