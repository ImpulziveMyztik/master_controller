#pragma once

#include <Arduino.h>

enum class ScreenMode : uint8_t {
  Idle,
  Menu,
};

enum class InputEventType : uint8_t {
  None,
  Up,
  Down,
  Select,
  Back,
  Touch,
};

struct InputEvent {
  InputEventType type = InputEventType::None;
};

struct StripMockState {
  bool power = true;
  uint8_t brightness = 128;
  uint8_t animation = 0;
  uint32_t color = 0xFF8040;
};

struct FanMockState {
  bool power = true;
  uint8_t speed = 120;
  bool autoMode = false;
};

struct DisplaySettings {
  uint8_t brightness = 220;
  uint32_t idleTimeoutMs = 30000;
  uint32_t dimTimeoutMs = 15000;
  uint8_t dimLevel = 40;
};

struct DisplayRuntime {
  bool dimmed = false;
  bool dirty = true;
  uint32_t lastInteractionMs = 0;
  uint32_t lastRenderMs = 0;
};

struct SystemState {
  ScreenMode screen = ScreenMode::Idle;
  DisplaySettings displaySettings;
  DisplayRuntime displayRuntime;

  StripMockState ws2811;
  StripMockState ws2812a;
  StripMockState ws2812b;
  StripMockState analogRgb;
  FanMockState fan;

  bool wifiConnected = false;
  bool menuActive = false;
  uint32_t bootMs = 0;
};
