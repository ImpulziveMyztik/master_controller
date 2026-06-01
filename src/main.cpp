#include <Arduino.h>
#include <Wire.h>

#include "config.hpp"
#include "display.hpp"
#include "encoder.hpp"
#include "fan.hpp"
#include "globals.hpp"
#include "menu.hpp"
#include "sevenseg.hpp"
#include "time_manager.hpp"
#include "touchscreen.hpp"
#include "wifi_manager.hpp"

namespace {

void handleInput(InputEvent event) {
    if (event.type == InputEventType::None) {
        return;
    }
    menuHandleInput(event);
}

void updateIdleTimeout() {
    if (gState.screen != ScreenMode::Menu) {
        return;
    }

    const uint32_t idleMs = millis() - gState.displayRuntime.lastInteractionMs;
    if (idleMs >= gState.displaySettings.idleTimeoutMs) {
        menuClose();
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    resetSystemState();
    encoderInit();
    touchscreenInit();
    menuInit();
    displayInit();
    displayShowBoot();
    Wire.begin(config::pins::I2C_SDA, config::pins::I2C_SCL);
    Wire.setClock(config::i2c::BUS_SPEED_HZ);
    fanInit();
    wifiManagerInit();
    timeManagerInit();
    sevenSegInit();
    delay(400);
    displayMarkDirty();
}

void loop() {
    wifiManagerUpdate();
    timeManagerUpdate();
    sevenSegUpdate();
    fanUpdate();
    handleInput(encoderPoll());
    handleInput(touchscreenPoll());
    updateIdleTimeout();
    displayUpdate();
}
