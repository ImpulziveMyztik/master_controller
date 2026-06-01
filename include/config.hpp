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

namespace i2c {
    constexpr uint8_t HT16K33_CLOCK_1 = 0x70;
    constexpr uint8_t HT16K33_CLOCK_2 = 0x74;
    constexpr uint32_t BUS_SPEED_HZ = 400000;
}  // namespace i2c

namespace wifi {
    constexpr const char *SSID = "Teknotika";
    constexpr const char *PASSWORD = "Thanat0si@n*(";
    constexpr uint32_t CONNECT_RETRY_INTERVAL_MS = 10000;
    constexpr uint32_t STATUS_POLL_INTERVAL_MS = 1000;
}  // namespace wifi

namespace time {
    constexpr const char *NTP_SERVER_1 = "pool.ntp.org";
    constexpr const char *NTP_SERVER_2 = "time.nist.gov";
    constexpr const char *TIMEZONE = "EST5EDT,M3.2.0/2,M11.1.0/2";
    constexpr uint32_t SYNC_CHECK_INTERVAL_MS = 1000;
    constexpr uint32_t SEVENSEG_DATE_INTERVAL_MS = 15UL * 60UL * 1000UL;
    constexpr uint16_t SEVENSEG_DATE_SCREEN_MS = 1300;
}  // namespace time

namespace display {
    constexpr uint16_t WIDTH = 480;
    constexpr uint16_t HEIGHT = 320;
    constexpr uint8_t ROTATION = 3;
    constexpr uint8_t DEFAULT_BRIGHTNESS = 220;
    constexpr uint8_t DEFAULT_DIM_LEVEL = 40;
    constexpr uint32_t IDLE_TIMEOUT_MS = 30000;
    constexpr uint32_t DIM_TIMEOUT_MS = 15000;
    constexpr uint32_t REFRESH_INTERVAL_MS = 250;
}  // namespace display

namespace encoder {
    constexpr bool INVERT_DIRECTION = false;
    constexpr uint32_t STEP_DEBOUNCE_MS = 5;
    constexpr uint32_t BACK_HOLD_TIME_MS = 500;
}  // namespace encoder

namespace touchscreen {
    constexpr uint16_t PRESS_THRESHOLD = 700;
    constexpr uint32_t TOUCH_DEBOUNCE_MS = 120;
}  // namespace touchscreen

namespace thermistor {
    constexpr uint8_t ADC_BITS = 12;
    constexpr float ADC_MAX = 4095.0F;
    constexpr float SERIES_RESISTOR_OHMS = 100000.0F;
    constexpr float NOMINAL_RESISTANCE_OHMS = 100000.0F;
    constexpr float NOMINAL_TEMPERATURE_C = 25.0F;
    constexpr float BETA_COEFFICIENT = 3950.0F;
    constexpr uint32_t SAMPLE_INTERVAL_MS = 1000;
}  // namespace thermistor

namespace fan {
    constexpr uint8_t PWM_RESOLUTION_BITS = 8;
    constexpr uint32_t PWM_FREQUENCY_HZ = 25000;
    constexpr uint32_t DISPLAY_UPDATE_INTERVAL_MS = 5000;
    constexpr uint8_t DEFAULT_MANUAL_SPEED = 128;
    constexpr uint8_t MIN_AUTO_SPEED = 80;
    constexpr float AUTO_OFF_TEMP_C = 32.0F;
    constexpr float AUTO_MIN_TEMP_C = 35.0F;
    constexpr float AUTO_FULL_TEMP_C = 45.0F;
}  // namespace fan

namespace placeholder {
    constexpr const char *WEB_STATE = "not started (phase 5)";
    constexpr const char *GROWLIGHT_STATE = "mock standby";
}  // namespace placeholder

}  // namespace config
