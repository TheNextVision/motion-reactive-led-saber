#pragma once

#include <stdint.h>
#include "esp_adc_cal.h"  // for eFuse calibration

extern esp_adc_cal_characteristics_t adcChars;

// Function prototypes
float getBatteryVoltage(); 
float vinFromVout(float Vout);
uint16_t readAdcAveraged(int pin, int n = 10); // Default to averaging over 10 samples