#pragma once

#include <atomic>

// Cross-core flags: written on Core 1 (button actions), read on Core 0 (blade task).
// Default (sequentially consistent) ordering, because lockup start also publishes
// associated data (centerLockup).
extern std::atomic<bool> lockup;
extern std::atomic<bool> tipDrag;

// function prototypes
void startLockup();
void startTipDrag();
void stopLockupTipDrag();