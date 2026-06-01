#include "globals.hpp"
#include "config.hpp"

#include <Arduino.h>

SystemState gState;

void resetSystemState() {
    gState = SystemState{};
    gState.bootMs = millis();
    gState.displaySettings.brightness = config::display::DEFAULT_BRIGHTNESS;
    gState.displaySettings.dimLevel = config::display::DEFAULT_DIM_LEVEL;
    gState.displaySettings.idleTimeoutMs = config::display::IDLE_TIMEOUT_MS;
    gState.displaySettings.dimTimeoutMs = config::display::DIM_TIMEOUT_MS;
    gState.displayRuntime.lastInteractionMs = millis();
    gState.fan.manualSpeed = config::fan::DEFAULT_MANUAL_SPEED;
    gState.fan.currentSpeed = 0;
    gState.fan.mode = FanMode::Manual;
    gState.wifi.ssid = config::wifi::SSID;
    gState.timeSettings.ntpServer1 = config::time::NTP_SERVER_1;
    gState.timeSettings.ntpServer2 = config::time::NTP_SERVER_2;
    gState.timeSettings.timezone = config::time::TIMEZONE;
    gState.timeSettings.sevenSegDateIntervalMs = config::time::SEVENSEG_DATE_INTERVAL_MS;
    gState.timeSettings.sevenSegDateScreenMs = config::time::SEVENSEG_DATE_SCREEN_MS;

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

String formatDuration(uint32_t seconds) {
    uint32_t days = seconds / 86400UL;
    seconds %= 86400UL;
    uint32_t hours = seconds / 3600UL;
    uint32_t minutes = (seconds % 3600UL) / 60UL;
    uint32_t secs = seconds % 60UL;

    char buffer[32];
    if (days > 0) {
        snprintf(buffer, sizeof(buffer), "%lud %02lu:%02lu:%02lu",
                          static_cast<unsigned long>(days),
                          static_cast<unsigned long>(hours),
                          static_cast<unsigned long>(minutes),
                          static_cast<unsigned long>(secs));
    } else {
        snprintf(buffer, sizeof(buffer), "%02lu:%02lu:%02lu",
                          static_cast<unsigned long>(hours),
                          static_cast<unsigned long>(minutes),
                          static_cast<unsigned long>(secs));
    }
    return String(buffer);
}
