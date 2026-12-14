#pragma once

#include <stdint.h>

// Rough state of charge for a single Li-ion cell. The ADC already applies the
// divider and eFuse calibration; this only maps the resulting pack voltage.
inline uint8_t batteryPercentFromVoltage(float volts)
{
    constexpr float EMPTY_V = 3.3f; // Below the safe cutoff, report empty.
    constexpr float FULL_V = 4.2f;  // Standard Li-ion charge termination.
    if (!(volts > EMPTY_V))
        return 0;
    if (volts >= FULL_V)
        return 100;
    return static_cast<uint8_t>((volts - EMPTY_V) * 100.0f / (FULL_V - EMPTY_V) + 0.5f);
}
