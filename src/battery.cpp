#include "battery.h"

#include <Arduino.h>
#include "esp_adc_cal.h" // for eFuse calibration

#include "config.h"

// eFuse calibration structure
esp_adc_cal_characteristics_t adcChars;

float getBatteryVoltage()
{
    // Measure multiple times and average
    int rawValue = readAdcAveraged(BATTERY_ADC_PIN, 10);

    // Raw value -> voltage at the ADC pin in mV (corrected via eFuse)
    float Vout = esp_adc_cal_raw_to_voltage(rawValue, &adcChars) / 1000.0f; // in volts

    // Apply the voltage divider correction to compute the battery voltage
    return vinFromVout(Vout);
}

// Vout: in volts (already converted from the ADC)
float vinFromVout(float Vout) {
    return 4.2857f * Vout - 0.07; // values are optimized to detect voltages in the range of 3.4 - 3.7V (critical range for Lithium batteries and 3.3V LDOs)
}

// Take multiple measurements and average them:
uint16_t readAdcAveraged(int pin, int n)
{
    uint32_t acc = 0;
    for (int i = 0; i < n; ++i)
        acc += analogRead(pin);

    return acc / n;
}