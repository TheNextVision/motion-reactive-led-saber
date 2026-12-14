#pragma once

#include <stdint.h>
#include <NeoPixelBus.h>

#include "config.h"

// Internal state for the blade
enum BladeState
{
    BLADE_OFF,
    BLADE_TURNING_ON,
    BLADE_ON,
    BLADE_TURNING_OFF
};

// function prototypes
void taskBlade(void *parameter);
BladeState getBladeState();
void setBladeState(BladeState state);
void handleBladeState();
bool turnBladeOn();
bool turnBladeOff();
void handleBladeIdle(bool &pixelChanged); 
void handleBladeOnExtended(bool &pixelChanged);
void handleBladeOn(bool &pixelChanged, float progressTarget = 1.0f, int progressTime = cfg.timing.startup_time); // progressTarget is used to set the target progress for the blade when turning on
void handleBladeOff(bool &pixelChanged);
void setBladeProgress(float progress);
void setBladeColor(const RgbColor &color);
void setupBlade();