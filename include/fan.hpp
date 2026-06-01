#pragma once

#include <Arduino.h>

void fanInit();
void fanUpdate();
void fanSetPower(bool power);
void fanTogglePower();
void fanSetModeTemperature(bool temperatureMode);
void fanToggleMode();
void fanSetManualSpeed(uint8_t speed);
void fanCycleManualSpeed();
String fanStatusText();
String temperatureText();
