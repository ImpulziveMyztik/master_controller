#include "globals.hpp"
#include "config.hpp"

#include <Arduino.h>

SystemState gState;

void resetMockState() {
  gState = SystemState{};
  gState.bootMs = millis();
  gState.displaySettings.brightness = config::display::DEFAULT_BRIGHTNESS;
  gState.displaySettings.dimLevel = config::display::DEFAULT_DIM_LEVEL;
  gState.displaySettings.idleTimeoutMs = config::display::IDLE_TIMEOUT_MS;
  gState.displaySettings.dimTimeoutMs = config::display::DIM_TIMEOUT_MS;
  gState.displayRuntime.lastInteractionMs = millis();

  gState.ws2811.color = 0xFF4000;
  gState.ws2812a.color = 0x00A0FF;
  gState.ws2812b.color = 0xA000FF;
  gState.analogRgb.color = 0xFF8040;
}

void markUserActivity() {
  gState.displayRuntime.lastInteractionMs = millis();
  gState.displayRuntime.dimmed = false;
  gState.displayRuntime.dirty = true;
}

uint32_t uptimeSeconds() {
  return (millis() - gState.bootMs) / 1000UL;
}
