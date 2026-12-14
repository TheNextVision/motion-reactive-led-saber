#pragma once

#include <NeoPixelBus.h>

extern bool blinkBtnLEDenable; 

// Function prototypes
void initDebugWLED();
void wledSetSolid(const RgbColor& color);
void wledSetWifiStatus(bool active); // Dim cyan while ready; error colors have priority.
void handleErrorShutdown();
void blinkButtonLED(int blinkInterval = 500); // Default blink interval is 500 ms
