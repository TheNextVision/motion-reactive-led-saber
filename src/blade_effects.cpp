#include "blade_effects.h"

#include <Arduino.h>
#include <NeoPixelBus.h>

#include "config.h"

// Variables for enabling/disabling wled blade effects. These are cross-core flags:
// set on Core 1 (button actions / clash detection), polled on Core 0 (blade task) -
// hence std::atomic (tracking [7]).
std::atomic<bool> blaster{false};
std::atomic<bool> clash{false};
std::atomic<bool> lockup{false};
std::atomic<bool> tipDrag{false};
// for hyswing and stab those variables are not needed because no special wled blade effects are applied

std::atomic<int> centerLockup{-1}; // Center position for lockup effect

void handleEffects(bool &pixelsChanged)
{
    if (blaster)
    {
        handleSimpleBlasterEffect();
        // handleHeatRippleEffect();

        // uint8_t blasterRadius = 10;
        // handleClashEffect(blasterRadius);

        pixelsChanged = true;
    }
    else if (clash)
    {
        handleClashEffect();

        pixelsChanged = true;
    }
    else if (lockup)
    {
        handleLockupEffect();

        pixelsChanged = true;
    }
    else if (tipDrag)
    {
        handleTipDragEffect();

        pixelsChanged = true;
    }
}

void handleSimpleBlasterEffect()
{
    static uint32_t lastUpdate = 0;
    static int phase = 0;
    static int hitPosition = -1;
    const uint32_t flashDuration = 100;
    const uint32_t fadeDuration = 300;

    if (phase == 0 && hitPosition == -1)
    {
        hitPosition = random(0, BLADE_NUM_LEDS);
    }

    uint32_t elapsed = millis() - lastUpdate;

    if (phase == 0 && elapsed > flashDuration)
    {
        lastUpdate = millis();
        phase = 1;
    }
    else if (phase == 1 && elapsed > fadeDuration)
    {
        lastUpdate = millis();
        phase = 0;
        hitPosition = -1;
        blaster.store(false);
        return;
    }

    float intensity = (phase == 1) ? 1.0f - ((float)elapsed / fadeDuration) : 1.0f;
    float flicker = 0.9f + 0.1f * sinf(millis() / 10.0f);

    RgbColor flashColor;
    const uint8_t tolerance = 15; // tolerance value for "whitish" colors

    if (abs(bladeColor.R - bladeColor.G) <= tolerance &&
        abs(bladeColor.R - bladeColor.B) <= tolerance &&
        abs(bladeColor.G - bladeColor.B) <= tolerance)
    {
        // The color is recognized as "white" or "whitish"
        flashColor = RgbColor(255, 10, 10); // hellrot
    }
    else
    {
        // Calculate the inverted color based on the base color bladeColor
        flashColor.R = min(255, 255 - bladeColor.R + 5);
        flashColor.G = min(255, 255 - bladeColor.G + 5);
        flashColor.B = min(255, 255 - bladeColor.B + 5);
    }

    for (int i = 0; i < BLADE_NUM_LEDS; ++i)
    {
        float dist = abs(i - hitPosition);
        if (dist <= cfg.effects.blaster_radius)
        {
            float falloff = 1.0f - (dist / (cfg.effects.blaster_radius + 1.0f));
            float localIntensity = intensity * falloff * flicker;

            // Scale the effect color with the intensity
            RgbColor scaledFlashColor = RgbColor(
                flashColor.R * localIntensity,
                flashColor.G * localIntensity,
                flashColor.B * localIntensity);

            // Current color of the pixel
            RgbColor currentColor = bladeStrip.GetPixelColor(i);

            // Linear interpolation (lerp) between the base color and the effect color
            uint8_t r = currentColor.R * (1.0f - localIntensity) + scaledFlashColor.R * localIntensity;
            uint8_t g = currentColor.G * (1.0f - localIntensity) + scaledFlashColor.G * localIntensity;
            uint8_t b = currentColor.B * (1.0f - localIntensity) + scaledFlashColor.B * localIntensity;

            bladeStrip.SetPixelColor(i, RgbColor(r, g, b));
        }
    }
}

void handleHeatRippleEffect()
{
    static uint32_t startTime = 0;
    static int center = -1;
    static int phase = 0;          // 0 = start, 1 = effect running
    const uint32_t duration = 500; // total duration of the effect
    const int rippleRadius = 15;

    if (phase == 0)
    {
        center = random(0, BLADE_NUM_LEDS);
        startTime = millis();
        phase = 1;
    }

    uint32_t elapsed = millis() - startTime;

    if (elapsed > duration)
    {
        phase = 0;
        blaster.store(false); // Effect fully finished
        return;
    }

    float progress = (float)elapsed / duration;

    for (int i = 0; i < BLADE_NUM_LEDS; ++i)
    {
        int dist = abs(i - center);
        if (dist <= rippleRadius)
        {
            float distanceFactor = 1.0f - ((float)dist / (rippleRadius + 1));
            float flicker = 0.8f + 0.2f * sinf(millis() / 20.0f + i);
            float intensity = (1.0f - progress) * distanceFactor * flicker;

            // Calculate the heat color components
            uint8_t heatR = 255 * intensity;
            uint8_t heatG = 80 * intensity;
            uint8_t heatB = 0;

            // Current color of the pixel
            RgbColor base = bladeStrip.GetPixelColor(i);

            // Additive blending with clamping
            uint8_t r = min(255, base.R + heatR);
            uint8_t g = min(255, base.G + heatG);
            uint8_t b = min(255, base.B + heatB);

            bladeStrip.SetPixelColor(i, RgbColor(r, g, b));
        }
    }
}

void handleClashEffect()
{
    static uint32_t lastUpdate = 0;
    static int phase = 0; // 0 = flash, 1 = fade out
    static int centerClash = -1;
    static float intensity = 1.0f;
    const uint32_t flashDuration = 100;
    const uint32_t fadeDuration = 300;

    if (phase == 0)
    {
        if (centerClash == -1)
        {
            // Choose the clash center randomly near the middle
            int variation = BLADE_NUM_LEDS / 6;
            centerClash = (BLADE_NUM_LEDS / 2) + random(-variation, variation);
        }

        if (millis() - lastUpdate > flashDuration)
        {
            lastUpdate = millis();
            phase = 1;
            intensity = 1.0f;
        }
    }
    else if (phase == 1)
    {
        float fadeProgress = (float)(millis() - lastUpdate) / fadeDuration;
        intensity = 1.0f - fadeProgress;

        if (fadeProgress >= 1.0f)
        {
            lastUpdate = millis();
            phase = 0;
            clash.store(false);
            centerClash = -1;
            return;
        }
    }

    float flicker = 0.85f + 0.15f * sin(millis() / 20.0f);

    RgbColor flashColor;
    const uint8_t tolerance = 15; // tolerance value for "whitish" colors

    if (abs(bladeColor.R - bladeColor.G) <= tolerance &&
        abs(bladeColor.R - bladeColor.B) <= tolerance &&
        abs(bladeColor.G - bladeColor.B) <= tolerance)
    {
        // The color is recognized as "white" or "whitish"
        flashColor = RgbColor(255, 10, 10); // hellrot
    }
    else
    {
        // Calculate the inverted color based on the base color bladeColor
        flashColor.R = min(255, 255 - bladeColor.R + 5);
        flashColor.G = min(255, 255 - bladeColor.G + 5);
        flashColor.B = min(255, 255 - bladeColor.B + 5);
    }

    for (int i = 0; i < BLADE_NUM_LEDS; ++i)
    {
        int dist = abs(i - centerClash);
        if (dist <= cfg.effects.clash_radius)
        {
            float distanceFactor = 1.0f - ((float)dist / (cfg.effects.clash_radius + 1));
            float localIntensity = intensity * distanceFactor * flicker;

            // Scale the clash color with the intensity
            RgbColor scaledFlashColor = RgbColor(
                flashColor.R * localIntensity,
                flashColor.G * localIntensity,
                flashColor.B * localIntensity);

            // Current color of the pixel
            RgbColor currentColor = bladeStrip.GetPixelColor(i);

            // Linear interpolation (lerp) between the base color and the effect color
            uint8_t r = currentColor.R * (1.0f - localIntensity) + scaledFlashColor.R * localIntensity;
            uint8_t g = currentColor.G * (1.0f - localIntensity) + scaledFlashColor.G * localIntensity;
            uint8_t b = currentColor.B * (1.0f - localIntensity) + scaledFlashColor.B * localIntensity;

            bladeStrip.SetPixelColor(i, RgbColor(r, g, b));
        }
        else
        {
            // No change for LEDs further away (idle update remains)
        }
    }
}

void handleLockupEffect()
{
    const int lockupRadius = 40; // radius of the affected zone

    // When the effect has just started, choose a random center
    if (centerLockup.load() == -1)
    {
        centerLockup.store((int)random(lockupRadius * 1.2, BLADE_NUM_LEDS - lockupRadius * 1.2)); // Make sure the center stays within the bounds
    }

    // Flicker effect via fast sinusoidal variation
    float flicker = 0.8f + 0.2f * sinf(millis() / 50.0f);

    for (int i = 0; i < BLADE_NUM_LEDS; i++)
    {
        int dist = abs(i - centerLockup.load());
        if (dist <= lockupRadius)
        {
            // Calculate the intensity based on the distance from the center
            float distanceFactor = 1.0f - ((float)dist / (lockupRadius + 1));

            // Intensity of the effect
            float localIntensity = distanceFactor * flicker;

            // Color for the lockup effect (e.g. whitish yellow)
            uint8_t lockupR = 255 * localIntensity;
            uint8_t lockupG = 200 * localIntensity;
            uint8_t lockupB = 50 * localIntensity;

            // Current color of the pixel
            RgbColor baseColor = bladeStrip.GetPixelColor(i);

            // Linear interpolation (lerp) between the base color and the effect color
            uint8_t blendedR = baseColor.R * (1.0f - distanceFactor) + lockupR * distanceFactor;
            uint8_t blendedG = baseColor.G * (1.0f - distanceFactor) + lockupG * distanceFactor;
            uint8_t blendedB = baseColor.B * (1.0f - distanceFactor) + lockupB * distanceFactor;

            bladeStrip.SetPixelColor(i, RgbColor(blendedR, blendedG, blendedB));
        }
    }
}

void handleTipDragEffect()
{
    const int tipLength = 20; // number of LEDs at the tip

    for (int i = BLADE_NUM_LEDS - tipLength; i < BLADE_NUM_LEDS; i++)
    {
        // Calculate the intensity based on the distance from the tip
        float distanceFactor = pow(1.0f - ((float)(BLADE_NUM_LEDS - 1 - i) / tipLength), 2);

        RgbColor effectColor;
        generateRandomColor(effectColor, 1.0f, 1.0f); // Generate a random color            // Current color of the pixel
        RgbColor baseColor = bladeStrip.GetPixelColor(i);

        // Linear interpolation (lerp) between the base color and the effect color
        uint8_t blendedR = baseColor.R * (1.0f - distanceFactor) + effectColor.R * distanceFactor;
        uint8_t blendedG = baseColor.G * (1.0f - distanceFactor) + effectColor.G * distanceFactor;
        uint8_t blendedB = baseColor.B * (1.0f - distanceFactor) + effectColor.B * distanceFactor;

        bladeStrip.SetPixelColor(i, RgbColor(blendedR, blendedG, blendedB));
    }
}

void generateRandomColor(RgbColor &color, float brightness, float saturation)
{
    // Choose a random hue between 0 and 360
    uint16_t hue = random(0, 360);

    // Convert HSV to RGB
    HsbColor hsbColor(hue / 360.0f, saturation, brightness);
    color = RgbColor(hsbColor);
}