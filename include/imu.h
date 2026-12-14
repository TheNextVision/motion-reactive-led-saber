#pragma once

#include "mpu6500.h"

extern bfs::Mpu6500 imu;

// Function prototypes
void imuSetup();
void randomSeedIMU();

bool checkTwist(float twistGyro);
bool checkForwardMotion(float accel);