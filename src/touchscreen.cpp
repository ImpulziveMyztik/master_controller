#include "touchscreen.hpp"

#include "config.hpp"

#include <Arduino.h>

namespace {

bool lastTouched = false;
uint32_t lastTouchMs = 0;

bool pinCanOutput(uint8_t pin) {
    return pin < 34;
}

bool touchPinsCanDrivePanel() {
    return pinCanOutput(config::pins::TOUCH_XP) &&
           pinCanOutput(config::pins::TOUCH_YP) &&
           pinCanOutput(config::pins::TOUCH_XM) &&
           pinCanOutput(config::pins::TOUCH_YM);
}

}  // namespace

void touchscreenInit() {
    if (!touchPinsCanDrivePanel()) {
        Serial.println("Touch disabled: configured ESP32 touch pins are input-only ADC pins.");
        return;
    }
}

InputEvent touchscreenPoll() {
    if (Serial.available() > 0) {
        const char c = static_cast<char>(Serial.peek());
        if (c == 't' || c == 'T') {
            Serial.read();
            return {InputEventType::Touch};
        }
    }

    if (!touchPinsCanDrivePanel()) {
        return {InputEventType::None};
    }

    pinMode(config::pins::TOUCH_XP, OUTPUT);
    pinMode(config::pins::TOUCH_XM, OUTPUT);
    digitalWrite(config::pins::TOUCH_XP, HIGH);
    digitalWrite(config::pins::TOUCH_XM, LOW);
    pinMode(config::pins::TOUCH_YP, INPUT);
    pinMode(config::pins::TOUCH_YM, INPUT);

    const uint16_t pressureProbe = analogRead(config::pins::TOUCH_YP);
    const bool touched = pressureProbe > config::touchscreen::PRESS_THRESHOLD;
    const uint32_t now = millis();

    if (touched && !lastTouched && now - lastTouchMs >= config::touchscreen::TOUCH_DEBOUNCE_MS) {
        lastTouchMs = now;
        lastTouched = true;
        return {InputEventType::Touch};
    }

    if (!touched) {
        lastTouched = false;
    }

    return {InputEventType::None};
}
