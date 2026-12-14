#pragma once

#include <NeoPixelBus.h>
#include <atomic>

extern NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> bladeStrip;
extern RgbColor bladeColor;
// Cross-core data: written on Core 1 (startLockup sets -1), read/written on Core 0
// (effect picks a random center). Default (sequentially consistent) ordering, because
// it is read only after the lockup flag was observed true - relaxed could reorder.
extern std::atomic<int> centerLockup;

// function prototypes
void handleEffects(bool &pixelsChanged);

void handleSimpleBlasterEffect();
void handleHeatRippleEffect();
void handleClashEffect();
void handleLockupEffect();
void handleTipDragEffect();
void generateRandomColor(RgbColor &color, float brightness = 1.0f, float saturation = 1.0f);