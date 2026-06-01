#include "fan.hpp"

#include "config.hpp"
#include "display.hpp"
#include "globals.hpp"

#include <math.h>

namespace {

bool readThermistorC(float &temperatureC) {
    const int raw = analogRead(config::pins::THERMISTOR_ADC);
    if (raw <= 0 || raw >= static_cast<int>(config::thermistor::ADC_MAX)) {
        return false;
    }

    const float adc = static_cast<float>(raw);
    const float resistance =
            config::thermistor::SERIES_RESISTOR_OHMS * adc / (config::thermistor::ADC_MAX - adc);
    const float nominalKelvin = config::thermistor::NOMINAL_TEMPERATURE_C + 273.15F;
    const float steinhart =
            (1.0F / nominalKelvin) +
            (logf(resistance / config::thermistor::NOMINAL_RESISTANCE_OHMS) /
                    config::thermistor::BETA_COEFFICIENT);
    temperatureC = (1.0F / steinhart) - 273.15F;
    return isfinite(temperatureC);
}

uint8_t computeAutoSpeed() {
    if (!gState.fan.temperatureValid) {
        return 0;
    }

    const float temp = gState.fan.temperatureC;
    if (temp <= config::fan::AUTO_OFF_TEMP_C) {
        return 0;
    }
    if (temp <= config::fan::AUTO_MIN_TEMP_C) {
        return config::fan::MIN_AUTO_SPEED;
    }
    if (temp >= config::fan::AUTO_FULL_TEMP_C) {
        return 255;
    }

    const float span = config::fan::AUTO_FULL_TEMP_C - config::fan::AUTO_MIN_TEMP_C;
    const float fraction = (temp - config::fan::AUTO_MIN_TEMP_C) / span;
    const float speed =
            config::fan::MIN_AUTO_SPEED + fraction * (255.0F - config::fan::MIN_AUTO_SPEED);
    return static_cast<uint8_t>(constrain(speed, 0.0F, 255.0F));
}

uint8_t desiredFanSpeed() {
    if (!gState.fan.power) {
        return 0;
    }

    if (gState.fan.mode == FanMode::Temperature) {
        return computeAutoSpeed();
    }

    return gState.fan.manualSpeed;
}

void writeFanOutput(uint8_t speed) {
    if (speed == gState.fan.currentSpeed) {
        return;
    }

    gState.fan.currentSpeed = speed;
    ledcWrite(config::pins::FAN_PWM, speed);
    displayMarkDirty();
}

}  // namespace

void fanInit() {
    analogReadResolution(config::thermistor::ADC_BITS);
    pinMode(config::pins::THERMISTOR_ADC, INPUT);
    ledcAttach(config::pins::FAN_PWM,
            config::fan::PWM_FREQUENCY_HZ,
            config::fan::PWM_RESOLUTION_BITS);
    writeFanOutput(0);
}

void fanUpdate() {
    const uint32_t now = millis();
    if (now - gState.fan.lastSampleMs >= config::thermistor::SAMPLE_INTERVAL_MS) {
        gState.fan.lastSampleMs = now;
        const float previous = gState.fan.temperatureC;
        const bool wasValid = gState.fan.temperatureValid;
        float temperatureC = previous;
        gState.fan.temperatureValid = readThermistorC(temperatureC);
        if (gState.fan.temperatureValid) {
            gState.fan.temperatureC = temperatureC;
        }
        const bool displayIntervalElapsed =
                now - gState.fan.lastDisplayUpdateMs >= config::fan::DISPLAY_UPDATE_INTERVAL_MS;
        const bool temperatureChanged =
                wasValid != gState.fan.temperatureValid ||
                fabsf(previous - gState.fan.temperatureC) >= 0.5F;
        if (displayIntervalElapsed && temperatureChanged) {
            gState.fan.lastDisplayUpdateMs = now;
            displayMarkDirty();
        }
    }

    writeFanOutput(desiredFanSpeed());
}

void fanSetPower(bool power) {
    if (gState.fan.power == power) {
        return;
    }
    gState.fan.power = power;
    displayMarkDirty();
}

void fanTogglePower() {
    fanSetPower(!gState.fan.power);
}

void fanSetModeTemperature(bool temperatureMode) {
    const FanMode next = temperatureMode ? FanMode::Temperature : FanMode::Manual;
    if (gState.fan.mode == next) {
        return;
    }
    gState.fan.mode = next;
    displayMarkDirty();
}

void fanToggleMode() {
    fanSetModeTemperature(gState.fan.mode == FanMode::Manual);
}

void fanSetManualSpeed(uint8_t speed) {
    if (gState.fan.manualSpeed == speed) {
        return;
    }
    gState.fan.manualSpeed = speed;
    displayMarkDirty();
}

void fanCycleManualSpeed() {
    static const uint8_t speeds[] = {0, 64, 128, 192, 255};
    uint8_t next = speeds[0];
    for (uint8_t i = 0; i < sizeof(speeds); ++i) {
        if (gState.fan.manualSpeed < speeds[i]) {
            next = speeds[i];
            fanSetManualSpeed(next);
            return;
        }
    }
    fanSetManualSpeed(next);
}

String fanStatusText() {
    String out = gState.fan.power ? "on " : "off ";
    out += String(gState.fan.currentSpeed);
    out += "/";
    out += String(gState.fan.manualSpeed);
    out += gState.fan.mode == FanMode::Temperature ? " temp" : " manual";
    return out;
}

String temperatureText() {
    if (!gState.fan.temperatureValid) {
        return "--.- C";
    }

    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.1f C", static_cast<double>(gState.fan.temperatureC));
    return String(buffer);
}
