#include "encoder.hpp"

#include "config.hpp"

#include <Arduino.h>

namespace {

bool lastSw = HIGH;
bool lastClk = HIGH;
uint32_t lastDebounceMs = 0;
uint32_t lastStepMs = 0;
uint32_t swPressStartMs = 0;
bool swHoldReported = false;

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
    lastClk = digitalRead(config::pins::ENCODER_CLK);
}

InputEvent encoderPoll() {
    if (Serial.available() > 0) {
        InputEvent event = eventFromSerial(static_cast<char>(Serial.peek()));
        if (event.type != InputEventType::None) {
            Serial.read();
            return event;
        }
    }

    const bool clk = digitalRead(config::pins::ENCODER_CLK);
    if (clk != lastClk) {
        const uint32_t now = millis();
        const bool fallingEdge = lastClk == HIGH && clk == LOW;
        lastClk = clk;

        if (fallingEdge && now - lastStepMs >= config::encoder::STEP_DEBOUNCE_MS) {
            lastStepMs = now;
            const bool dt = digitalRead(config::pins::ENCODER_DT);
            const bool clockwise = config::encoder::INVERT_DIRECTION ? !dt : dt;
            return {clockwise ? InputEventType::Down : InputEventType::Up};
        }
    }

    const bool sw = digitalRead(config::pins::ENCODER_SW);
    const uint32_t now = millis();
    if (sw != lastSw && now - lastDebounceMs > 35) {
        lastDebounceMs = now;
        lastSw = sw;
        if (sw == LOW) {
            // Button pressed
            swPressStartMs = now;
            swHoldReported = false;
        } else {
            // Button released
            if (!swHoldReported && swPressStartMs > 0) {
                // Quick press/release - generate Select
                swPressStartMs = 0;
                swHoldReported = false;
                return {InputEventType::Select};
            }
            swPressStartMs = 0;
            swHoldReported = false;
        }
    }

    // Check for long press while button is held
    if (lastSw == LOW && !swHoldReported && swPressStartMs > 0) {
        const uint32_t holdTimeMs = now - swPressStartMs;
        if (holdTimeMs >= config::encoder::BACK_HOLD_TIME_MS) {
            swHoldReported = true;
            return {InputEventType::Back};
        }
    }

    return {InputEventType::None};
}
