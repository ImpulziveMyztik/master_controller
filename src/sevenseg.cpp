#include "sevenseg.hpp"

#include "config.hpp"
#include "globals.hpp"
#include "time_manager.hpp"

#include <Wire.h>

namespace {

constexpr uint8_t kDigitCount = 4;
constexpr uint8_t kCycleScreens = 6;
constexpr uint8_t kDisplayCount = 2;

const uint8_t kDigitSegments[] = {
        0x3F,  // 0
        0x06,  // 1
        0x5B,  // 2
        0x4F,  // 3
        0x66,  // 4
        0x6D,  // 5
        0x7D,  // 6
        0x07,  // 7
        0x7F,  // 8
        0x6F,  // 9
};

const uint8_t kHt16k33DigitAddress[] = {0, 1, 3, 4};

enum class SevenSegMode : uint8_t {
    Time,
    DateCycle,
};

struct ClockDisplay {
    uint8_t address;
    bool present = false;
    SevenSegMode mode = SevenSegMode::Time;
    uint32_t lastDateCycleMs = 0;
    uint32_t cycleStartedMs = 0;
    int32_t lastDateCycleSlot = -1;
    uint8_t lastRenderedScreen = 255;
    int16_t lastMinuteRendered = -1;
};

ClockDisplay displays[kDisplayCount] = {
        {config::i2c::HT16K33_CLOCK_1},
        {config::i2c::HT16K33_CLOCK_2},
};

bool writeCommand(uint8_t address, uint8_t command) {
    Wire.beginTransmission(address);
    Wire.write(command);
    return Wire.endTransmission() == 0;
}

void writeRaw(uint8_t address, const uint8_t digits[kDigitCount], bool colon) {
    uint8_t buffer[16] = {};
    for (uint8_t i = 0; i < kDigitCount; ++i) {
        buffer[kHt16k33DigitAddress[i] * 2] = digits[i];
    }
    if (colon) {
        buffer[2 * 2] = 0x02;
    }

    Wire.beginTransmission(address);
    Wire.write(0x00);
    for (uint8_t value : buffer) {
        Wire.write(value);
    }
    Wire.endTransmission();
}

uint8_t digitOrBlank(int value) {
    if (value < 0 || value > 9) {
        return 0x00;
    }
    return kDigitSegments[value];
}

void renderNumber(ClockDisplay &display, uint16_t value, bool padToFour) {
    uint8_t digits[kDigitCount] = {};
    digits[0] = (padToFour || value >= 1000) ? digitOrBlank((value / 1000) % 10) : 0;
    digits[1] = (padToFour || value >= 100) ? digitOrBlank((value / 100) % 10) : 0;
    digits[2] = (padToFour || value >= 10) ? digitOrBlank((value / 10) % 10) : 0;
    digits[3] = digitOrBlank(value % 10);
    writeRaw(display.address, digits, false);
}

void renderTime(ClockDisplay &display) {
    uint8_t digits[kDigitCount] = {};
    const uint8_t hour = gState.time.hour;
    const uint8_t minute = gState.time.minute;

    if (hour >= 10) {
        digits[0] = digitOrBlank(hour / 10);
        digits[1] = digitOrBlank(hour % 10);
    } else {
        digits[0] = 0x00;
        digits[1] = digitOrBlank(hour);
    }

    digits[2] = digitOrBlank(minute / 10);
    digits[3] = digitOrBlank(minute % 10);
    writeRaw(display.address, digits, true);
}

void renderDateScreen(ClockDisplay &display, uint8_t screen) {
    switch (screen % 3) {
        case 0:
            renderNumber(display, gState.time.month, false);
            break;
        case 1:
            renderNumber(display, gState.time.day, false);
            break;
        default:
            renderNumber(display, gState.time.year, true);
            break;
    }
}

void beginDateCycle(ClockDisplay &display, uint32_t now) {
    display.mode = SevenSegMode::DateCycle;
    display.cycleStartedMs = now;
    display.lastRenderedScreen = 255;
    display.lastDateCycleMs = now;
}

void maybeStartScheduledCycle(ClockDisplay &display, uint32_t now) {
    if (!timeManagerHasValidTime() || display.mode != SevenSegMode::Time) {
        return;
    }

    uint32_t intervalSeconds = gState.timeSettings.sevenSegDateIntervalMs / 1000UL;
    intervalSeconds = max<uint32_t>(60UL, intervalSeconds);
    const uint32_t secondsToday =
            static_cast<uint32_t>(gState.time.hour) * 3600UL +
            static_cast<uint32_t>(gState.time.minute) * 60UL +
            static_cast<uint32_t>(gState.time.second);
    const int32_t cycleSlot = static_cast<int32_t>(secondsToday / intervalSeconds);
    const bool onBoundary = secondsToday % intervalSeconds <= 1;

    if (onBoundary && cycleSlot != display.lastDateCycleSlot) {
        display.lastDateCycleSlot = cycleSlot;
        beginDateCycle(display, now);
    }
}

void updateDisplay(ClockDisplay &display, uint32_t now) {
    if (!display.present) {
        return;
    }

    maybeStartScheduledCycle(display, now);

    if (!timeManagerHasValidTime()) {
        uint8_t blank[kDigitCount] = {};
        writeRaw(display.address, blank, false);
        return;
    }

    if (display.mode == SevenSegMode::DateCycle) {
        const uint32_t elapsed = now - display.cycleStartedMs;
        const uint32_t screenMs = max<uint16_t>(250, gState.timeSettings.sevenSegDateScreenMs);
        const uint8_t screen = static_cast<uint8_t>(elapsed / screenMs);
        if (screen >= kCycleScreens) {
            display.mode = SevenSegMode::Time;
            display.lastMinuteRendered = -1;
            renderTime(display);
            return;
        }
        if (screen != display.lastRenderedScreen) {
            display.lastRenderedScreen = screen;
            renderDateScreen(display, screen);
        }
        return;
    }

    if (display.lastMinuteRendered != gState.time.minute) {
        display.lastMinuteRendered = gState.time.minute;
        renderTime(display);
    }
}

}  // namespace

void sevenSegInit() {
    for (ClockDisplay &display : displays) {
        display.present = writeCommand(display.address, 0x21);
        if (!display.present) {
            continue;
        }
        writeCommand(display.address, 0x81);
        writeCommand(display.address, 0xE0 | 8);
        uint8_t blank[kDigitCount] = {};
        writeRaw(display.address, blank, false);
    }
}

void sevenSegUpdate() {
    const uint32_t now = millis();
    for (ClockDisplay &display : displays) {
        updateDisplay(display, now);
    }
}

void sevenSegForceDateCycle() {
    const uint32_t now = millis();
    for (ClockDisplay &display : displays) {
        if (display.present && timeManagerHasValidTime()) {
            beginDateCycle(display, now);
        }
    }
}
