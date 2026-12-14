#pragma once

#include <vector>
#include <array>
#include <stdint.h>

// Function prototypes
float wrapRotation(float angle);
float signedAngleBetween(float angle1, float angle2);
float randomFloat(float min, float max);
uint8_t gauss(float x, float mu, float sigma, float minValue, float maxValue);