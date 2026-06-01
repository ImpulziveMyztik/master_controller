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

enum class WifiStatus : uint8_t {
    Disabled,
    Disconnected,
    Connecting,
    Connected,
    Error,
};

enum class FanMode : uint8_t {
    Manual,
    Temperature,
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

struct FanState {
    bool power = true;
    FanMode mode = FanMode::Manual;
    uint8_t manualSpeed = 128;
    uint8_t currentSpeed = 0;
    float temperatureC = 0.0F;
    bool temperatureValid = false;
    uint32_t lastSampleMs = 0;
    uint32_t lastDisplayUpdateMs = 0;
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
    bool fullRedraw = true;
    uint32_t lastInteractionMs = 0;
    uint32_t lastRenderMs = 0;
};

struct WifiState {
    WifiStatus status = WifiStatus::Disabled;
    String ssid;
    String ipAddress = "0.0.0.0";
    int32_t rssi = 0;
    uint32_t lastAttemptMs = 0;
    uint32_t lastStatusPollMs = 0;
    String lastError;
};

struct TimeSettings {
    String ntpServer1 = "pool.ntp.org";
    String ntpServer2 = "time.nist.gov";
    String timezone = "EST5EDT,M3.2.0/2,M11.1.0/2";
    uint32_t sevenSegDateIntervalMs = 15UL * 60UL * 1000UL;
    uint16_t sevenSegDateScreenMs = 1300;
};

struct TimeState {
    bool ntpConfigured = false;
    bool timeValid = false;
    String timeText = "--:--";
    String dateText = "--/--/----";
    uint8_t hour = 0;
    uint8_t minute = 0;
    uint8_t second = 0;
    uint8_t month = 1;
    uint8_t day = 1;
    uint16_t year = 1970;
    uint32_t lastSyncCheckMs = 0;
};

struct SystemState {
    ScreenMode screen = ScreenMode::Idle;
    DisplaySettings displaySettings;
    DisplayRuntime displayRuntime;
    WifiState wifi;
    TimeSettings timeSettings;
    TimeState time;

    StripMockState ws2811;
    StripMockState ws2812a;
    StripMockState ws2812b;
    StripMockState analogRgb;
    FanState fan;

    bool menuActive = false;
    uint32_t bootMs = 0;
};
