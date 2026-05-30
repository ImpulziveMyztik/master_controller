#pragma once

#include <Arduino.h>

namespace config {

namespace pins {
constexpr uint8_t ENCODER_SW = 13;
constexpr uint8_t ENCODER_DT = 14;
constexpr uint8_t ENCODER_CLK = 27;

constexpr uint8_t WS2811_STRIP = 26;
constexpr uint8_t WS2812B_STRIP_A = 25;
constexpr uint8_t WS2812B_STRIP_B = 33;
constexpr uint8_t FAN_PWM = 32;
constexpr uint8_t THERMISTOR_ADC = 4;

constexpr uint8_t TOUCH_XP = 35;
constexpr uint8_t TOUCH_YP = 34;
constexpr uint8_t TOUCH_XM = 39;
constexpr uint8_t TOUCH_YM = 36;

constexpr uint8_t DISPLAY_RST = 16;
constexpr uint8_t DISPLAY_DC = 17;
constexpr uint8_t DISPLAY_CS = 5;
constexpr uint8_t DISPLAY_CLK = 18;
constexpr uint8_t DISPLAY_MISO = 19;
constexpr uint8_t I2C_SDA = 21;
constexpr uint8_t I2C_SCL = 22;
constexpr uint8_t DISPLAY_MOSI = 23;
}  // namespace pins

namespace display {
constexpr uint16_t WIDTH = 480;
constexpr uint16_t HEIGHT = 320;
constexpr uint8_t DEFAULT_BRIGHTNESS = 220;
constexpr uint8_t DEFAULT_DIM_LEVEL = 40;
constexpr uint32_t IDLE_TIMEOUT_MS = 30000;
constexpr uint32_t DIM_TIMEOUT_MS = 15000;
constexpr uint32_t REFRESH_INTERVAL_MS = 250;
}  // namespace display

namespace mock {
constexpr const char *TIME = "14:37";
constexpr const char *IP = "192.168.4.1";
constexpr const char *WEB_STATE = "offline (phase 1)";
constexpr const char *GROWLIGHT_STATE = "mock standby";
}  // namespace mock

}  // namespace config
