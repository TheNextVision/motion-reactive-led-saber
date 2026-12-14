#pragma once

#include <NeoPixelBus.h>

extern NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> bladeStrip;
extern RgbColor bladeColor;

// function prototypes
void handleBladeIdle(bool &pixelsChanged);

void idlePulseEffect();
void chooseNewGaussParams(uint16_t &mu, uint16_t &sigma);
void idleSparkleEffect();
void idleColorFadeEffect();
void idleRainbowEffect();
