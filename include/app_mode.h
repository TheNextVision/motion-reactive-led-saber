#pragma once

#include <stdint.h>

// Called from Core 1 only. All network objects live inside a temporary Core 0 task.
constexpr uint32_t APP_HOLD_MS = 2000;
void appModeSetup();
bool appModeStart();
void appModeRequestStop();
void appModeLoop();
bool appModeActive();
bool appModeBlocksGestures();

