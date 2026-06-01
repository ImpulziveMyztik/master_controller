#pragma once

#include <Arduino.h>

void wifiManagerInit();
void wifiManagerUpdate();
bool wifiManagerConnected();
const char *wifiStatusText();
