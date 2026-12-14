#pragma once

#include "Vector.h"

#include <atomic>

// Cross-core flag: written on Core 1 (clash detection), read on Core 0 (blade task).
// Default (sequentially consistent) ordering, see blaster.h.
extern std::atomic<bool> clash;

// function prototypes
bool handleSmoothSwing(float &dt);
void calculateSwingWeights(const Vector &gyro, float angularVelocity, float &dt);
void setNewSwingParams();
void updateSwingVolumes();

void handleClash(const Vector &accel);
void handleStab(float accel_y);
void handleAccentSwing(float gyro_deg);
