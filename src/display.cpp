#include "display.hpp"

#include "config.hpp"
#include "globals.hpp"
#include "menu.hpp"

#include <TFT_eSPI.h>

namespace {

TFT_eSPI tft;

uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

const uint16_t kBg = TFT_BLACK;
const uint16_t kPanel = 0x18E3;
const uint16_t kText = TFT_WHITE;
const uint16_t kMuted = 0xBDF7;
const uint16_t kAccent = 0x05FF;
const uint16_t kWarn = 0xFD20;

void drawHeader(const char *title) {
  tft.fillRect(0, 0, config::display::WIDTH, 34, rgb565(10, 22, 28));
  tft.setTextColor(kText, rgb565(10, 22, 28));
  tft.setTextSize(2);
  tft.setCursor(12, 9);
  tft.print(title);
}

void drawLabelValue(int16_t x, int16_t y, const char *label, const String &value) {
  tft.setTextSize(2);
  tft.setTextColor(kMuted, kBg);
  tft.setCursor(x, y);
  tft.print(label);
  tft.setTextColor(kText, kBg);
  tft.setCursor(x + 168, y);
  tft.print(value);
}

String stripSummary(const StripMockState &strip) {
  String out = strip.power ? "on " : "off ";
  out += String(strip.brightness);
  out += " anim ";
  out += String(strip.animation);
  return out;
}

String formatUptime() {
  uint32_t seconds = uptimeSeconds();
  uint32_t hours = seconds / 3600UL;
  uint32_t minutes = (seconds % 3600UL) / 60UL;
  uint32_t secs = seconds % 60UL;
  char buffer[24];
  snprintf(buffer, sizeof(buffer), "%02lu:%02lu:%02lu",
           static_cast<unsigned long>(hours),
           static_cast<unsigned long>(minutes),
           static_cast<unsigned long>(secs));
  return String(buffer);
}

void drawIdle() {
  tft.fillScreen(kBg);
  drawHeader("Master Controller");

  drawLabelValue(14, 48, "Time", config::mock::TIME);
  drawLabelValue(14, 74, "IP", config::mock::IP);
  drawLabelValue(14, 100, "WS2811", stripSummary(gState.ws2811));
  drawLabelValue(14, 126, "WS2812 A", stripSummary(gState.ws2812a));
  drawLabelValue(14, 152, "WS2812 B", stripSummary(gState.ws2812b));
  drawLabelValue(14, 178, "Analog RGB", stripSummary(gState.analogRgb));
  drawLabelValue(14, 204, "Growlights", config::mock::GROWLIGHT_STATE);

  String fan = gState.fan.power ? "on " : "off ";
  fan += String(gState.fan.speed);
  fan += gState.fan.autoMode ? " auto" : " manual";
  drawLabelValue(14, 230, "Fan", fan);
  drawLabelValue(14, 256, "Uptime", formatUptime());
  drawLabelValue(14, 282, "Web", config::mock::WEB_STATE);

  tft.setTextSize(2);
  tft.setTextColor(kAccent, kBg);
  tft.setCursor(72, 304);
  tft.print("Press SEL or TOUCH for menu");
}

void drawMenu() {
  tft.fillScreen(kBg);
  drawHeader(menuBreadcrumb());

  const MenuView &view = menuCurrentView();
  if (view.count == 0 || view.items == nullptr) {
    tft.setTextSize(2);
    tft.setTextColor(kWarn, kBg);
    tft.setCursor(20, 70);
    tft.print("No items yet");
    tft.setTextColor(kMuted, kBg);
    tft.setCursor(20, 100);
    tft.print("Back returns to parent");
    return;
  }

  int16_t y = 48;
  for (uint8_t i = 0; i < view.count; ++i) {
    bool selected = i == view.selected;
    uint16_t bg = selected ? kAccent : kPanel;
    uint16_t fg = selected ? TFT_BLACK : kText;
    tft.fillRoundRect(12, y - 4, 456, 28, 4, bg);
    tft.setTextSize(2);
    tft.setTextColor(fg, bg);
    tft.setCursor(22, y + 2);
    tft.print(view.items[i].label);

    const char *suffix = "";
    switch (view.items[i].kind) {
      case MenuItemKind::Branch:
        suffix = ">";
        break;
      case MenuItemKind::Toggle:
        suffix = "toggle";
        break;
      case MenuItemKind::Value:
        suffix = "value";
        break;
      case MenuItemKind::Action:
        suffix = "run";
        break;
    }
    tft.setCursor(368, y + 2);
    tft.print(suffix);
    y += 34;
  }

  tft.setTextSize(1);
  tft.setTextColor(kMuted, kBg);
  tft.setCursor(16, 306);
  tft.print("Serial stub: u/d/s/b/t = up/down/select/back/touch");
}

}  // namespace

void displayInit() {
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
}

void displayShowBoot() {
  tft.fillScreen(TFT_BLACK);
  drawHeader("Booting");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(20, 70);
  tft.print("ESP32 master shell");
  tft.setCursor(20, 100);
  tft.print("Phase 1 mock mode");
  gState.displayRuntime.dirty = true;
}

void displayUpdate() {
  const uint32_t now = millis();
  if (!gState.displayRuntime.dirty &&
      now - gState.displayRuntime.lastRenderMs < config::display::REFRESH_INTERVAL_MS) {
    return;
  }

  displayApplyDimming();

  if (gState.screen == ScreenMode::Menu) {
    drawMenu();
  } else {
    drawIdle();
  }

  gState.displayRuntime.lastRenderMs = now;
  gState.displayRuntime.dirty = false;
}

void displayMarkDirty() {
  gState.displayRuntime.dirty = true;
}

void displayApplyDimming() {
  const uint32_t idleMs = millis() - gState.displayRuntime.lastInteractionMs;
  bool shouldDim = idleMs >= gState.displaySettings.dimTimeoutMs;
  if (gState.displayRuntime.dimmed != shouldDim) {
    gState.displayRuntime.dimmed = shouldDim;
    gState.displayRuntime.dirty = true;
  }
}
