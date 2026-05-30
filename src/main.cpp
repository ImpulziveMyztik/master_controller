#include <Arduino.h>

#include "display.hpp"
#include "encoder.hpp"
#include "globals.hpp"
#include "menu.hpp"
#include "touchscreen.hpp"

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
  resetMockState();
  encoderInit();
  touchscreenInit();
  menuInit();
  displayInit();
  displayShowBoot();
  delay(400);
  displayMarkDirty();
}

void loop() {
  handleInput(encoderPoll());
  handleInput(touchscreenPoll());
  updateIdleTimeout();
  displayUpdate();
}
