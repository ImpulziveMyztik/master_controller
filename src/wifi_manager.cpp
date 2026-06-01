#include "wifi_manager.hpp"

#include "config.hpp"
#include "display.hpp"
#include "globals.hpp"

#include <WiFi.h>

namespace {

bool hasCredentials() {
    return strlen(config::wifi::SSID) > 0;
}

void beginConnection() {
    gState.wifi.lastAttemptMs = millis();
    gState.wifi.status = WifiStatus::Connecting;
    gState.wifi.lastError = "";
    WiFi.mode(WIFI_STA);
    WiFi.begin(config::wifi::SSID, config::wifi::PASSWORD);
    displayMarkDirty();
}

}  // namespace

void wifiManagerInit() {
    gState.wifi.ssid = config::wifi::SSID;
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);

    if (!hasCredentials()) {
        gState.wifi.status = WifiStatus::Disabled;
        gState.wifi.lastError = "set SSID in config.hpp";
        gState.wifi.ipAddress = "0.0.0.0";
        return;
    }

    beginConnection();
}

void wifiManagerUpdate() {
    const uint32_t now = millis();
    if (now - gState.wifi.lastStatusPollMs < config::wifi::STATUS_POLL_INTERVAL_MS) {
        return;
    }
    gState.wifi.lastStatusPollMs = now;

    if (!hasCredentials()) {
        gState.wifi.status = WifiStatus::Disabled;
        return;
    }

    wl_status_t status = WiFi.status();
    if (status == WL_CONNECTED) {
        String ip = WiFi.localIP().toString();
        if (gState.wifi.status != WifiStatus::Connected || gState.wifi.ipAddress != ip) {
            gState.wifi.status = WifiStatus::Connected;
            gState.wifi.ipAddress = ip;
            gState.wifi.rssi = WiFi.RSSI();
            displayMarkDirty();
        }
        return;
    }

    if (gState.wifi.status == WifiStatus::Connected) {
        gState.wifi.ipAddress = "0.0.0.0";
        gState.wifi.status = WifiStatus::Disconnected;
        displayMarkDirty();
    }

    if (gState.wifi.status != WifiStatus::Connecting &&
            now - gState.wifi.lastAttemptMs >= config::wifi::CONNECT_RETRY_INTERVAL_MS) {
        beginConnection();
        return;
    }

    if (gState.wifi.status == WifiStatus::Connecting &&
            now - gState.wifi.lastAttemptMs >= config::wifi::CONNECT_RETRY_INTERVAL_MS) {
        gState.wifi.status = WifiStatus::Error;
        gState.wifi.lastError = "connect timeout";
        WiFi.disconnect(false);
        displayMarkDirty();
    }
}

bool wifiManagerConnected() {
    return gState.wifi.status == WifiStatus::Connected;
}

const char *wifiStatusText() {
    switch (gState.wifi.status) {
        case WifiStatus::Disabled:
            return "disabled";
        case WifiStatus::Disconnected:
            return "disconnected";
        case WifiStatus::Connecting:
            return "connecting";
        case WifiStatus::Connected:
            return "connected";
        case WifiStatus::Error:
            return "error";
    }
    return "unknown";
}
