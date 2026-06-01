#pragma once

#include "types.hpp"

extern SystemState gState;

void resetSystemState();
void markUserActivity();
uint32_t uptimeSeconds();
String formatDuration(uint32_t seconds);
