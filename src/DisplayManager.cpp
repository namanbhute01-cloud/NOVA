#include "DisplayManager.h"

#include <Wire.h>
#include <string.h>

namespace nw {
namespace {

// Same four visibly distinct levels used by the supplied NWatch build.
constexpr uint8_t kContrastLevels[4] = {0x18, 0x30, 0x50, 0x70};

}  // namespace

bool DisplayManager::begin() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);

  // Wire is already initialised with the proven D2/D1 pins. Pass
  // periphBegin=false so the Adafruit library does not reinitialise it with
  // different pins during its own begin().
  ready_ = display_.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, true, false);
  if (!ready_) {
    Serial.println("[OLED] SSD1306 init failed at 0x3C");
    return false;
  }
  display_.clearDisplay();
  display_.display();
  setContrastLevel(1);
  setDisplayOn(true);
  Serial.printf("[OLED] SSD1306 128x64 ready at 0x%02X (SDA D2, SCL D1)\r\n",
                OLED_ADDRESS);
  return true;
}

void DisplayManager::present(const uint8_t* framebuffer, bool force) {
  if (!ready_ || !framebuffer || !displayOn_) {
    return;
  }
  uint8_t* destination = display_.getBuffer();
  if (!destination) {
    return;
  }
  if (force || memcmp(destination, framebuffer, FRAMEBUFFER_BYTES) != 0) {
    memcpy(destination, framebuffer, FRAMEBUFFER_BYTES);
    transmitFrame();
  }
}

bool DisplayManager::transmitFrame() {
  // Adafruit's display() handles the SSD1306 page window and I2C chunking. The
  // original SH1106 page writer is intentionally not used here.
  display_.display();
  frameCounter_++;
  return true;
}

void DisplayManager::setContrastRaw(uint8_t value) {
  if (!ready_) {
    return;
  }
  if (value == contrastApplied_) {
    return;
  }
  display_.ssd1306_command(0x81);
  display_.ssd1306_command(value);
  contrastApplied_ = value;
}

void DisplayManager::setContrastLevel(uint8_t level) {
  contrastLevel_ = level & 0x03;
  setContrastRaw(kContrastLevels[contrastLevel_]);
}

void DisplayManager::setInverted(bool inverted) {
  if (!ready_ || inverted_ == inverted) {
    return;
  }
  inverted_ = inverted;
  display_.ssd1306_command(inverted_ ? 0xA7 : 0xA6);
}

void DisplayManager::setDisplayOn(bool on) {
  if (!ready_ || displayOn_ == on) {
    return;
  }
  displayOn_ = on;
  display_.ssd1306_command(on ? 0xAF : 0xAE);
}

void DisplayManager::clearPanel() {
  if (!ready_) {
    return;
  }
  display_.clearDisplay();
  display_.display();
  frameCounter_++;
}

}  // namespace nw
