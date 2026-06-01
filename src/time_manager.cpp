#include "time_manager.hpp"

#include "config.hpp"
#include "display.hpp"
#include "globals.hpp"
#include "wifi_manager.hpp"

#include <time.h>

namespace {

void configureNtpIfNeeded() {
    if (gState.time.ntpConfigured || !wifiManagerConnected()) {
        return;
    }

    configTzTime(gState.timeSettings.timezone.c_str(),
                              gState.timeSettings.ntpServer1.c_str(),
                              gState.timeSettings.ntpServer2.c_str());
    gState.time.ntpConfigured = true;
}

void updateFromLocalTime() {
    struct tm now;
    if (!getLocalTime(&now, 5)) {
        if (gState.time.timeValid) {
            gState.time.timeValid = false;
            gState.time.timeText = "--:--";
            gState.time.dateText = "--/--/----";
            displayMarkDirty();
        }
        return;
    }

    char timeBuffer[8];
    char dateBuffer[16];
    snprintf(timeBuffer, sizeof(timeBuffer), "%02d:%02d", now.tm_hour, now.tm_min);
    snprintf(dateBuffer, sizeof(dateBuffer), "%02d/%02d/%04d",
                      now.tm_mon + 1, now.tm_mday, now.tm_year + 1900);

    String newTime(timeBuffer);
    String newDate(dateBuffer);
    bool changed = !gState.time.timeValid ||
                                  gState.time.timeText != newTime ||
                                  gState.time.dateText != newDate;

    gState.time.timeValid = true;
    gState.time.timeText = newTime;
    gState.time.dateText = newDate;
    gState.time.hour = static_cast<uint8_t>(now.tm_hour);
    gState.time.minute = static_cast<uint8_t>(now.tm_min);
    gState.time.second = static_cast<uint8_t>(now.tm_sec);
    gState.time.month = static_cast<uint8_t>(now.tm_mon + 1);
    gState.time.day = static_cast<uint8_t>(now.tm_mday);
    gState.time.year = static_cast<uint16_t>(now.tm_year + 1900);

    if (changed) {
        displayMarkDirty();
    }
}

}  // namespace

void timeManagerInit() {
    gState.time.lastSyncCheckMs = 0;
    gState.time.ntpConfigured = false;
    gState.time.timeValid = false;
}

void timeManagerUpdate() {
    configureNtpIfNeeded();

    const uint32_t now = millis();
    if (now - gState.time.lastSyncCheckMs < config::time::SYNC_CHECK_INTERVAL_MS) {
        return;
    }
    gState.time.lastSyncCheckMs = now;
    updateFromLocalTime();
}

bool timeManagerHasValidTime() {
    return gState.time.timeValid;
}

String timeManagerClockText() {
    return gState.time.timeValid ? gState.time.timeText : String("--:--");
}

String timeManagerDateText() {
    return gState.time.timeValid ? gState.time.dateText : String("--/--/----");
}
