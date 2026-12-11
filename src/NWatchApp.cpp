#include "NWatchApp.h"

namespace nw {

void NWatchApp::begin() {
  Serial.begin(115200);
  Serial.println();
  Serial.println(F("========================================"));
  Serial.printf(" N-WATCH-ESP8266 %s\r\n", FW_SHORT_VERSION);
  Serial.println(F(" NWatch 6.7.2 port, GPLv3"));
  Serial.println(F("========================================"));

  // Settings first so the clock and Wi-Fi start from the saved state.
  storage_.begin();
  storage_.load(state().settings);
  Serial.printf("[STATE] face=%s brightness=%u sleep=%s\r\n",
                faceName(state().settings.face),
                static_cast<unsigned>(state().settings.brightness),
                sleepModeName(state().settings.sleepMode));

  display_.begin();
  clock_.begin(state().settings);
  apps_.begin();
  ui_.begin(display_, storage_, clock_, wifi_, faces_, menus_, apps_);

  // The AP is raised before the first watch face is drawn. A blank or wrong
  // home Wi-Fi configuration never blocks this.
  wifi_.begin(state().settings);
  web_.begin(ui_, wifi_, storage_, clock_);
  input_.begin(&ui_);

  drawBootSplash();
  // Short enough to keep boot responsive, long enough to read the AP details.
  delay(600);

  lastRender_ = millis() - RENDER_INTERVAL_MS;
  lastPhysics_ = millis();
  lastReport_ = millis();
  started_ = true;

  Serial.printf("[BOOT] ready, heap=%u\r\n",
                static_cast<unsigned>(ESP.getFreeHeap()));
}

void NWatchApp::drawBootSplash() {
  gfx_.clear();
  gfx_.text("N-WATCH", 34, 6, 2);
  gfx_.originalCenter("ESP8266 + SSD1306", 28);
  gfx_.originalCenter("AP N-WATCH", 40);
  gfx_.originalCenter("192.168.4.1", 52);
  display_.present(gfx_.buffer, true);
}

void NWatchApp::renderFrame() {
  ui_.render(gfx_);
  display_.present(gfx_.buffer);
}

void NWatchApp::reportStatus() {
  Serial.printf(
      "[STATUS] heap=%u fps=%u screen=%s face=%s ap=%u clients=%u sta=%s\r\n",
      static_cast<unsigned>(ESP.getFreeHeap()),
      static_cast<unsigned>(ui_.measuredFps()), screenName(ui_.screen()),
      faceName(state().settings.face),
      static_cast<unsigned>(wifi_.apActive() ? 1 : 0),
      static_cast<unsigned>(wifi_.apClients()), wifi_.staStatusText());
}

void NWatchApp::loop() {
  if (!started_) {
    return;
  }
  const uint32_t now = millis();

  // Keep the socket serviced even while the OLED is asleep or a game is open.
  web_.tick();
  wifi_.tick();
  clock_.tick();
  input_.poll();
  ui_.tick();

  const Screen screen = ui_.screen();
  if (now - lastPhysics_ >= PHYSICS_INTERVAL_MS) {
    lastPhysics_ = now;
    if (screen == Screen::BREAKOUT || screen == Screen::CARDODGE) {
      apps_.update(screen);
    }
  }

  if (!ui_.displayAsleep() && now - lastRender_ >= RENDER_INTERVAL_MS) {
    lastRender_ = now;
    renderFrame();
  }

  if (now - lastReport_ >= 10000UL) {
    lastReport_ = now;
    reportStatus();
  }
}

}  // namespace nw
