#include "display.hpp"

#include "config.hpp"
#include "fan.hpp"
#include "globals.hpp"
#include "menu.hpp"
#include "time_manager.hpp"
#include "wifi_manager.hpp"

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
ScreenMode lastRenderedScreen = ScreenMode::Idle;
bool idleLayoutDrawn = false;
bool menuLayoutDrawn = false;
const MenuItem *lastMenuItems = nullptr;
uint8_t lastMenuCount = 0;
uint8_t lastMenuSelected = 255;
char lastMenuBreadcrumb[96] = "";

void useUiFont() {
    tft.setFreeFont(&FreeSans9pt7b);
    tft.setTextSize(1);
}

void useSmallFont() {
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
}

void drawHeader(const char *title) {
    tft.fillRect(0, 0, config::display::WIDTH, 34, rgb565(10, 22, 28));
    useUiFont();
    tft.setTextColor(kText, rgb565(10, 22, 28));
    tft.setCursor(12, 24);
    tft.print(title);
}

String fitValue(String value, uint8_t maxChars) {
    if (value.length() <= maxChars) {
        return value;
    }
    if (maxChars <= 3) {
        return value.substring(0, maxChars);
    }
    return value.substring(0, maxChars - 3) + "...";
}

void drawLabelValue(int16_t x, int16_t y, const char *label, const String &value) {
    useUiFont();
    tft.setTextColor(kMuted, kBg);
    tft.setCursor(x, y);
    tft.print(label);
    tft.fillRect(x + 168, y - 15, 298, 21, kBg);
    tft.setTextColor(kText, kBg);
    tft.setCursor(x + 168, y);
    tft.print(fitValue(value, 24));
}

void drawIdleStaticLayout() {
    tft.fillScreen(kBg);
    drawHeader("Master Controller");

    drawLabelValue(14, 55, "Time", "");
    drawLabelValue(14, 80, "IP", "");
    drawLabelValue(14, 105, "WS2811", "");
    drawLabelValue(14, 130, "WS2812 A", "");
    drawLabelValue(14, 155, "WS2812 B", "");
    drawLabelValue(14, 180, "Analog RGB", "");
    drawLabelValue(14, 205, "Growlights", "");
    drawLabelValue(14, 230, "Fan", "");
    drawLabelValue(14, 255, "Uptime", "");
    drawLabelValue(14, 280, "Web/WiFi", "");

    useSmallFont();
    tft.setTextColor(kAccent, kBg);
    tft.setCursor(314, 306);
    tft.print("Press SEL for menu");
    idleLayoutDrawn = true;
}

String stripSummary(const StripMockState &strip) {
    String out = strip.power ? "on " : "off ";
    out += String(strip.brightness);
    out += " anim ";
    out += String(strip.animation);
    return out;
}

void drawIdleValues() {
    drawLabelValue(14, 55, "Time", timeManagerClockText() + "  " + timeManagerDateText());
    drawLabelValue(14, 80, "IP", gState.wifi.ipAddress);
    drawLabelValue(14, 105, "WS2811", stripSummary(gState.ws2811));
    drawLabelValue(14, 130, "WS2812 A", stripSummary(gState.ws2812a));
    drawLabelValue(14, 155, "WS2812 B", stripSummary(gState.ws2812b));
    drawLabelValue(14, 180, "Analog RGB", stripSummary(gState.analogRgb));
    drawLabelValue(14, 205, "Growlights", config::placeholder::GROWLIGHT_STATE);

    drawLabelValue(14, 230, "Fan", fanStatusText() + "  " + temperatureText());
    drawLabelValue(14, 255, "Uptime", formatDuration((uptimeSeconds() / 60UL) * 60UL));
    String web = "Web phase5 / WiFi ";
    web += wifiStatusText();
    drawLabelValue(14, 280, "Web/WiFi", web);
}

void drawIdle(bool fullRedraw) {
    if (fullRedraw || !idleLayoutDrawn) {
        drawIdleStaticLayout();
    }
    drawIdleValues();
}

const char *menuItemSuffix(const MenuItem &item) {
    switch (item.kind) {
        case MenuItemKind::Branch:
            return ">";
        case MenuItemKind::Toggle:
            return "toggle";
        case MenuItemKind::Value:
            return "value";
        case MenuItemKind::Action:
            return "run";
    }
    return "";
}

int16_t menuRowBaseline(uint8_t index) {
    return 54 + static_cast<int16_t>(index) * 34;
}

bool isInSubmenu() {
    // Check if we're not at root (breadcrumb contains more than just "Home")
    const char *breadcrumb = menuBreadcrumb();
    return breadcrumb != nullptr && strcmp(breadcrumb, "Home") != 0;
}

void drawMenuRow(const MenuItem &item, uint8_t index, bool selected) {
    const int16_t y = menuRowBaseline(index);
    const uint16_t bg = selected ? kAccent : kPanel;
    const uint16_t fg = selected ? TFT_BLACK : kText;

    tft.fillRoundRect(12, y - 20, 456, 29, 4, bg);
    useUiFont();
    tft.setTextColor(fg, bg);
    tft.setCursor(22, y);
    tft.print(item.label);
    tft.setCursor(368, y);
    tft.print(menuItemSuffix(item));
}

void drawBackRow(uint8_t index, bool selected) {
    const int16_t y = menuRowBaseline(index);
    const uint16_t bg = selected ? kAccent : kPanel;
    const uint16_t fg = selected ? TFT_BLACK : kText;

    tft.fillRoundRect(12, y - 20, 456, 29, 4, bg);
    useUiFont();
    tft.setTextColor(fg, bg);
    tft.setCursor(22, y);
    tft.print("< Back");
}

void drawMenuStaticLayout(const MenuView &view) {
    tft.fillScreen(kBg);
    drawHeader(menuBreadcrumb());

    const bool showBack = isInSubmenu();

    if (view.count == 0 || view.items == nullptr) {
        useUiFont();
        if (showBack) {
            drawBackRow(0, false);
            tft.setTextColor(kMuted, kBg);
            tft.setCursor(20, 110);
            tft.print("No items, use Back to return");
        } else {
            tft.setTextColor(kWarn, kBg);
            tft.setCursor(20, 82);
            tft.print("No items yet");
            tft.setTextColor(kMuted, kBg);
            tft.setCursor(20, 110);
            tft.print("Press SEL for menu");
        }
        return;
    }

    uint8_t displayIndex = 0;
    if (showBack) {
        drawBackRow(displayIndex, view.selected == 255);
        displayIndex++;
    }

    for (uint8_t i = 0; i < view.count; ++i) {
        drawMenuRow(view.items[i], displayIndex, i == view.selected);
        displayIndex++;
    }

    useSmallFont();
    tft.setTextColor(kMuted, kBg);
    tft.setCursor(16, 306);
    if (showBack) {
        tft.print("Hold SEL for back, or select < Back");
    } else {
        tft.print("Serial stub: u/d/s/b/t = up/down/select/back/touch");
    }
    menuLayoutDrawn = true;
    lastMenuItems = view.items;
    lastMenuCount = view.count;
    lastMenuSelected = view.selected;
    strlcpy(lastMenuBreadcrumb, menuBreadcrumb(), sizeof(lastMenuBreadcrumb));
}

void drawMenu(bool fullRedraw) {
    const MenuView &view = menuCurrentView();
    const bool menuChanged = view.items != lastMenuItems ||
                             view.count != lastMenuCount ||
                             strcmp(menuBreadcrumb(), lastMenuBreadcrumb) != 0;

    if (fullRedraw || !menuLayoutDrawn || menuChanged || view.count == 0 || view.items == nullptr) {
        drawMenuStaticLayout(view);
        return;
    }

    const bool showBack = isInSubmenu();
    uint8_t displayIndex = 0;

    // Handle back item redraw
    if (showBack) {
        if (lastMenuSelected == 255 && view.selected != 255) {
            drawBackRow(0, false);
        } else if (lastMenuSelected != 255 && view.selected == 255) {
            drawBackRow(0, true);
        }
        displayIndex = 1;
    }

    // Handle regular menu items redraw
    if (lastMenuSelected < view.count && lastMenuSelected != view.selected) {
        drawMenuRow(view.items[lastMenuSelected], lastMenuSelected + displayIndex, false);
    }
    if (view.selected < view.count) {
        drawMenuRow(view.items[view.selected], view.selected + displayIndex, true);
    }

    lastMenuSelected = view.selected;
}

}  // namespace

void displayInit() {
    tft.init();
    tft.setRotation(config::display::ROTATION);
    tft.setTextWrap(false, false);
    tft.fillScreen(TFT_BLACK);
}

void displayShowBoot() {
    tft.fillScreen(TFT_BLACK);
    drawHeader("Booting");
    useUiFont();
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setCursor(20, 84);
    tft.print("ESP32 master shell");
    tft.setCursor(20, 112);
    tft.print("Phase 3 fan + temp");
    gState.displayRuntime.dirty = true;
}

void displayUpdate() {
    displayApplyDimming();

    if (!gState.displayRuntime.dirty) {
        return;
    }

    const bool screenChanged = gState.screen != lastRenderedScreen;
    const bool fullRedraw = gState.displayRuntime.fullRedraw || screenChanged;

    if (gState.screen == ScreenMode::Menu) {
        drawMenu(fullRedraw);
        idleLayoutDrawn = false;
    } else {
        drawIdle(fullRedraw);
        menuLayoutDrawn = false;
    }

    lastRenderedScreen = gState.screen;
    gState.displayRuntime.lastRenderMs = millis();
    gState.displayRuntime.dirty = false;
    gState.displayRuntime.fullRedraw = false;
}

void displayMarkDirty() {
    gState.displayRuntime.dirty = true;
}

void displayRequestFullRedraw() {
    gState.displayRuntime.dirty = true;
    gState.displayRuntime.fullRedraw = true;
}

void displayApplyDimming() {
    const uint32_t idleMs = millis() - gState.displayRuntime.lastInteractionMs;
    bool shouldDim = idleMs >= gState.displaySettings.dimTimeoutMs;
    if (gState.displayRuntime.dimmed != shouldDim) {
        gState.displayRuntime.dimmed = shouldDim;
        displayRequestFullRedraw();
    }
}
