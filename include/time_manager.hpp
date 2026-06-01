#pragma once

#include <Arduino.h>

void timeManagerInit();
void timeManagerUpdate();
bool timeManagerHasValidTime();
String timeManagerClockText();
String timeManagerDateText();
