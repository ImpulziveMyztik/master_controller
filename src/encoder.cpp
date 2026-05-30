#include "encoder.hpp"

#include "config.hpp"

#include <Arduino.h>

namespace {

bool lastSw = HIGH;
uint32_t lastDebounceMs = 0;

InputEvent eventFromSerial(char c) {
  switch (c) {
    case 'u':
    case 'U':
      return {InputEventType::Up};
    case 'd':
    case 'D':
      return {InputEventType::Down};
    case 's':
    case 'S':
      return {InputEventType::Select};
    case 'b':
    case 'B':
      return {InputEventType::Back};
    default:
      return {InputEventType::None};
  }
}

}  // namespace

void encoderInit() {
  pinMode(config::pins::ENCODER_SW, INPUT_PULLUP);
  pinMode(config::pins::ENCODER_CLK, INPUT_PULLUP);
  pinMode(config::pins::ENCODER_DT, INPUT_PULLUP);
  lastSw = digitalRead(config::pins::ENCODER_SW);
}

InputEvent encoderPoll() {
  if (Serial.available() > 0) {
    InputEvent event = eventFromSerial(static_cast<char>(Serial.peek()));
    if (event.type != InputEventType::None) {
      Serial.read();
      return event;
    }
  }

  const bool sw = digitalRead(config::pins::ENCODER_SW);
  const uint32_t now = millis();
  if (sw != lastSw && now - lastDebounceMs > 35) {
    lastDebounceMs = now;
    lastSw = sw;
    if (sw == LOW) {
      return {InputEventType::Select};
    }
  }

  return {InputEventType::None};
}
