#include "InputManager.h"

#include "AppConfig.h"
#include "UiController.h"

namespace nw {

void InputManager::begin(UiController* ui) {
  ui_ = ui;
  if (!ENABLE_PHYSICAL_BUTTONS) {
    return;
  }
  const uint8_t pins[3] = {PIN_BTN_LEFT, PIN_BTN_SELECT, PIN_BTN_RIGHT};
  for (uint8_t i = 0; i < 3; i++) {
    buttons_[i].pin = pins[i];
    buttons_[i].last = true;
    pinMode(pins[i], INPUT_PULLUP);
  }
}

bool InputManager::readButton(uint8_t index) {
  if (!ENABLE_PHYSICAL_BUTTONS || !buttons_[index].pin) {
    return true;
  }
  return digitalRead(buttons_[index].pin) != LOW;
}

void InputManager::emit(uint8_t index) {
  if (!ui_) {
    return;
  }
  if (index == 0) {
    ui_->dispatch(NavCommand::LEFT);
  } else if (index == 1) {
    ui_->dispatch(NavCommand::SELECT);
  } else {
    ui_->dispatch(NavCommand::RIGHT);
  }
}

void InputManager::poll() {
  if (!ENABLE_PHYSICAL_BUTTONS || !ui_) {
    return;
  }
  const uint32_t now = millis();
  for (uint8_t i = 0; i < 3; i++) {
    const bool rawReleased = readButton(i);
    if (rawReleased != buttons_[i].last && now - buttons_[i].debounceAt > 18) {
      buttons_[i].debounceAt = now;
      buttons_[i].last = rawReleased;
      if (!rawReleased) {
        buttons_[i].downAt = now;
        buttons_[i].longFired = false;
      } else if (buttons_[i].downAt) {
        const uint32_t held = now - buttons_[i].downAt;
        buttons_[i].downAt = 0;
        const bool wasLong = buttons_[i].longFired;
        buttons_[i].longFired = false;
        if (!wasLong && held > 30) {
          emit(i);
        }
      }
    }
    if (i == 1 && !rawReleased && buttons_[i].downAt &&
        !buttons_[i].longFired && now - buttons_[i].downAt >= 400) {
      buttons_[i].longFired = true;
      // Match upstream LONG_SELECT: go back one level, not all the way home.
      ui_->dispatch(NavCommand::BACK);
    }
  }
}

}  // namespace nw
