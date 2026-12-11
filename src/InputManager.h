/*
 * Physical input adapter for the optional three-button harness.
 *
 * The phone dashboard is the committed input path for this build. When
 * ENABLE_PHYSICAL_BUTTONS is turned on later, these pins produce exactly the same
 * NavCommand values that the HTTP controls use, so no menu logic is duplicated.
 */
#pragma once

#include <Arduino.h>

namespace nw {

class UiController;

class InputManager {
 public:
  void begin(UiController* ui);
  void poll();

 private:
  struct Button {
    uint8_t pin;
    bool last = true;
    uint32_t downAt = 0;
    uint32_t debounceAt = 0;
    bool longFired = false;
  };

  void emit(uint8_t index);
  bool readButton(uint8_t index);

  UiController* ui_ = nullptr;
  Button buttons_[3] = {{0, true, 0, 0, false},
                        {0, true, 0, 0, false},
                        {0, true, 0, 0, false}};
};

}  // namespace nw
