#include "touchscreen.hpp"

#include <Arduino.h>

void touchscreenInit() {
  // Real resistive touch calibration lands in a later phase.
}

InputEvent touchscreenPoll() {
  if (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.peek());
    if (c == 't' || c == 'T') {
      Serial.read();
      return {InputEventType::Touch};
    }
  }

  return {InputEventType::None};
}
