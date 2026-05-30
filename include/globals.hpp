#pragma once

#include "types.hpp"

extern SystemState gState;

void resetMockState();
void markUserActivity();
uint32_t uptimeSeconds();
