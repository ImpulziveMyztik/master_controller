#pragma once

#include <Arduino.h>
#include "types.hpp"

using MenuAction = void (*)();

enum class MenuItemKind : uint8_t {
    Branch,
    Action,
    Toggle,
    Value,
};

struct MenuItem {
    const char *label;
    MenuItemKind kind;
    const MenuItem *children;
    uint8_t childCount;
    MenuAction action;
};

struct MenuView {
    const MenuItem *items = nullptr;
    uint8_t count = 0;
    uint8_t selected = 0;
};

void menuInit();
void menuOpen();
void menuClose();
void menuHandleInput(InputEvent event);
const MenuView &menuCurrentView();
const char *menuBreadcrumb();
bool menuIsOpen();
