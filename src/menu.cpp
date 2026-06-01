#include "menu.hpp"

#include "display.hpp"
#include "fan.hpp"
#include "globals.hpp"

namespace {

struct MenuStackEntry {
    const MenuItem *items;
    uint8_t count;
    uint8_t selected;
    const char *label;
};

constexpr uint8_t kMaxMenuDepth = 6;
MenuStackEntry stack[kMaxMenuDepth];
uint8_t depth = 0;
MenuView currentView;
char breadcrumb[96] = "Home";

void actionMockToggleWs2811() {
    gState.ws2811.power = !gState.ws2811.power;
    displayMarkDirty();
}

void actionMockBumpBrightness() {
    gState.displaySettings.brightness =
            static_cast<uint8_t>((gState.displaySettings.brightness + 32) % 256);
    displayMarkDirty();
}

void actionMockDimLevel() {
    gState.displaySettings.dimLevel =
            static_cast<uint8_t>((gState.displaySettings.dimLevel + 20) % 180);
    displayMarkDirty();
}

const MenuItem ws2811Items[] = {
        {"Power", MenuItemKind::Toggle, nullptr, 0, actionMockToggleWs2811},
        {"Brightness", MenuItemKind::Value, nullptr, 0, nullptr},
        {"Colors", MenuItemKind::Branch, nullptr, 0, nullptr},
        {"Animations", MenuItemKind::Branch, nullptr, 0, nullptr},
};

const MenuItem ledsItems[] = {
        {"Master Brightness", MenuItemKind::Value, nullptr, 0, nullptr},
        {"WS2811", MenuItemKind::Branch, ws2811Items, 4, nullptr},
        {"WS2812B A", MenuItemKind::Branch, nullptr, 0, nullptr},
        {"WS2812B B", MenuItemKind::Branch, nullptr, 0, nullptr},
        {"Analog", MenuItemKind::Branch, nullptr, 0, nullptr},
};

const MenuItem fanItems[] = {
        {"Power", MenuItemKind::Toggle, nullptr, 0, fanTogglePower},
        {"Speed", MenuItemKind::Value, nullptr, 0, fanCycleManualSpeed},
        {"Mode", MenuItemKind::Toggle, nullptr, 0, fanToggleMode},
};

const MenuItem wifiItems[] = {
        {"Status", MenuItemKind::Action, nullptr, 0, nullptr},
        {"Scan", MenuItemKind::Action, nullptr, 0, nullptr},
        {"Connect", MenuItemKind::Action, nullptr, 0, nullptr},
};

const MenuItem timeItems[] = {
        {"NTP Server Sync", MenuItemKind::Action, nullptr, 0, nullptr},
        {"Manual Setting", MenuItemKind::Action, nullptr, 0, nullptr},
        {"Cycle Timing", MenuItemKind::Value, nullptr, 0, nullptr},
};

const MenuItem displayItems[] = {
        {"Brightness", MenuItemKind::Value, nullptr, 0, actionMockBumpBrightness},
        {"Idle Timeout", MenuItemKind::Value, nullptr, 0, nullptr},
        {"Dim Timeout", MenuItemKind::Value, nullptr, 0, nullptr},
        {"Dim Level", MenuItemKind::Value, nullptr, 0, actionMockDimLevel},
};

const MenuItem adminItems[] = {
        {"Display", MenuItemKind::Branch, displayItems, 4, nullptr},
        {"Reboot", MenuItemKind::Action, nullptr, 0, nullptr},
        {"Restart Webserver", MenuItemKind::Action, nullptr, 0, nullptr},
        {"Factory Reset", MenuItemKind::Action, nullptr, 0, nullptr},
};

const MenuItem growlightItems[] = {
        {"Light A", MenuItemKind::Branch, nullptr, 0, nullptr},
        {"Light B", MenuItemKind::Branch, nullptr, 0, nullptr},
        {"Timer", MenuItemKind::Branch, nullptr, 0, nullptr},
        {"Status", MenuItemKind::Branch, nullptr, 0, nullptr},
};

const MenuItem rootItems[] = {
        {"LEDs", MenuItemKind::Branch, ledsItems, 5, nullptr},
        {"Fan", MenuItemKind::Branch, fanItems, 3, nullptr},
        {"WiFi", MenuItemKind::Branch, wifiItems, 3, nullptr},
        {"Time", MenuItemKind::Branch, timeItems, 3, nullptr},
        {"Admin", MenuItemKind::Branch, adminItems, 4, nullptr},
        {"Growlights", MenuItemKind::Branch, growlightItems, 4, nullptr},
};

void rebuildBreadcrumb() {
    breadcrumb[0] = '\0';
    strlcat(breadcrumb, "Home", sizeof(breadcrumb));
    for (uint8_t i = 1; i < depth; ++i) {
        strlcat(breadcrumb, " > ", sizeof(breadcrumb));
        strlcat(breadcrumb, stack[i].label, sizeof(breadcrumb));
    }
}

void setCurrent(const MenuItem *items, uint8_t count, uint8_t selected) {
    currentView.items = items;
    currentView.count = count;
    currentView.selected = selected;
    displayMarkDirty();
}

void enterItem(const MenuItem &item) {
    if (item.kind == MenuItemKind::Branch && item.children != nullptr && item.childCount > 0) {
        if (depth < kMaxMenuDepth) {
            stack[depth] = {item.children, item.childCount, 0, item.label};
            ++depth;
            setCurrent(item.children, item.childCount, 0);
            rebuildBreadcrumb();
        }
        return;
    }

    if (item.action != nullptr) {
        item.action();
    }
}

void goBack() {
    if (depth <= 1) {
        menuClose();
        return;
    }
    --depth;
    setCurrent(stack[depth - 1].items, stack[depth - 1].count, stack[depth - 1].selected);
    rebuildBreadcrumb();
}

}  // namespace

void menuInit() {
    depth = 0;
    menuClose();
}

void menuOpen() {
    gState.screen = ScreenMode::Menu;
    gState.menuActive = true;
    depth = 1;
    stack[0] = {rootItems, 6, 0, "Home"};
    setCurrent(rootItems, 6, 0);
    rebuildBreadcrumb();
    markUserActivity();
}

void menuClose() {
    gState.screen = ScreenMode::Idle;
    gState.menuActive = false;
    depth = 0;
    currentView = MenuView{};
    displayMarkDirty();
}

void menuHandleInput(InputEvent event) {
    if (event.type == InputEventType::None) {
        return;
    }

    markUserActivity();

    if (!menuIsOpen()) {
        if (event.type == InputEventType::Select || event.type == InputEventType::Touch) {
            menuOpen();
        }
        return;
    }

    if (event.type == InputEventType::Back) {
        goBack();
        return;
    }

    if (currentView.count == 0) {
        return;
    }

    // Check if we're in a submenu to account for visual back item
    const bool isSubmenu = depth > 1;
    const uint8_t effectiveCount = currentView.count + (isSubmenu ? 1 : 0);

    if (event.type == InputEventType::Up) {
        uint8_t nextSelected;
        if (currentView.selected == 255) {
            // Back item is selected, go to last regular item
            nextSelected = currentView.count - 1;
        } else if (currentView.selected == 0 && !isSubmenu) {
            // At first item in root menu
            nextSelected = currentView.count - 1;
        } else if (currentView.selected == 0 && isSubmenu) {
            // At first regular item in submenu, go to back item
            currentView.selected = 255;
            stack[depth - 1].selected = 255;
            displayMarkDirty();
            return;
        } else {
            // Normal up navigation
            nextSelected = currentView.selected - 1;
        }
        currentView.selected = nextSelected;
        stack[depth - 1].selected = nextSelected;
        displayMarkDirty();
        return;
    }

    if (event.type == InputEventType::Down) {
        uint8_t nextSelected;
        if (currentView.selected == 255) {
            // Back item is selected, go to first regular item
            nextSelected = 0;
        } else if (currentView.selected == currentView.count - 1) {
            if (isSubmenu) {
                // At last regular item in submenu, go to back item
                nextSelected = 255;
            } else {
                // At last item in root menu, wrap to first
                nextSelected = 0;
            }
        } else {
            // Normal down navigation
            nextSelected = currentView.selected + 1;
        }
        currentView.selected = nextSelected;
        stack[depth - 1].selected = nextSelected;
        displayMarkDirty();
        return;
    }

    if (event.type == InputEventType::Select || event.type == InputEventType::Touch) {
        // Check if back item is selected
        if (currentView.selected == 255) {
            goBack();
            return;
        }
        if (currentView.selected < currentView.count) {
            enterItem(currentView.items[currentView.selected]);
        }
    }
}

const MenuView &menuCurrentView() {
    return currentView;
}

const char *menuBreadcrumb() {
    return breadcrumb;
}

bool menuIsOpen() {
    return gState.menuActive;
}
