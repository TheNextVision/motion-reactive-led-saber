#pragma once

#include <atomic>

// Cross-core flag: written on Core 1 (button actions), read on Core 0 (blade task).
// Default (sequentially consistent) ordering, because effect start also publishes
// associated data (e.g. the blaster sound selection).
extern std::atomic<bool> blaster;

// function prototypes
void handleBlaster();