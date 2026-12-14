#include "blade_idle.h"

#include "config.h"
#include "helper_math.h"

#include <Arduino.h>
#include <NeoPixelBus.h>

void handleBladeIdle(bool &pixelsChanged) // Prerequisite: this function must only be called when BladeState == BLADE_ON
{
    // Blade is on, run the idle effect
    if (cfg.effects.idle_effect == 0) // 0 = no effect, static color
    {
        bladeStrip.ClearTo(bladeColor); // Set the blade to the static color
    }
    else if (cfg.effects.idle_effect == 1) // 1 = pulse effect
    {
        idlePulseEffect();
    }
    else if (cfg.effects.idle_effect == 2) // 2 = sparkle effect
    {
        idleSparkleEffect();
    }
    else if (cfg.effects.idle_effect == 3) // 3 = color fade effect
    {
        idleColorFadeEffect();
    }
    else if (cfg.effects.idle_effect == 4) // 4 = rainbow effect
    {
        idleRainbowEffect();
    }
    else if (cfg.effects.idle_effect == 5) // 5 =
    {
    }
    else if (cfg.effects.idle_effect == 6) // 6 =
    {
    }
    else if (cfg.effects.idle_effect == 7) // 7 =
    {
    }
    else if (cfg.effects.idle_effect == 8) // 8 =
    {
    }
    else if (cfg.effects.idle_effect == 9) // 9 =
    {
    }
    else if (cfg.effects.idle_effect == 10) // 10 =
    {
    }

    // if (cfg.effects.idle_effect != 0)
    pixelsChanged = true;
}

// This function creates a calm pulsing effect
void idlePulseEffect()
{
    static uint32_t lastUpdate = 0;
    static long startTimeThisCycle = 0;
    static float brightness = 0.2f;

    static uint16_t mu = cfg.blade.pulse_mu;
    static uint16_t sigma = cfg.blade.pulse_sigma;

    if (millis() - lastUpdate > cfg.blade.pulse_interval)
    {
        lastUpdate = millis();

        uint16_t timeThisCycle = lastUpdate - startTimeThisCycle;

        // Calculate the brightness based on the Gaussian function
        uint8_t brightness = gauss(timeThisCycle, mu, sigma, cfg.blade.pulse_min_brightness, cfg.blade.pulse_max_brightness);

        // if (outputSerial)
        // {
        //     Serial.print("brightness: "), Serial.print(brightness);
        //     Serial.print("\ttimeThisCycle: "), Serial.println(timeThisCycle);
        // }

        if (timeThisCycle > mu + sigma * 3) // if gauss curve is executed, change gauss parameters and restart animation
        {                                   // sigma needs to be multiplied because only 68% of all gauss curve values are in width of +-sigma --> to get close to 100% a larger width is needed
            chooseNewGaussParams(mu, sigma);
            startTimeThisCycle = lastUpdate; // start new cycle when gauss curve/peak is over
        }

        for (uint16_t i = 0; i < BLADE_NUM_LEDS; i++)
        {
            bladeStrip.SetPixelColor(i, RgbColor(
                                            (bladeColor.R * brightness) / 255,
                                            (bladeColor.G * brightness) / 255,
                                            (bladeColor.B * brightness) / 255));
        }
    }
}

void chooseNewGaussParams(uint16_t &mu, uint16_t &sigma)
{
    mu = random(cfg.blade.pulse_mu - cfg.blade.pulse_mu_max_variation, cfg.blade.pulse_mu + cfg.blade.pulse_mu_max_variation);                // Centre of the Gaussian curve (moment of the sudden brightening)
    sigma = random(cfg.blade.pulse_sigma - cfg.blade.pulse_sigma_max_variation, cfg.blade.pulse_sigma + cfg.blade.pulse_sigma_max_variation); // Width of the Gaussian curve (how fast the effect falls off)

    // if (outputSerial)
    //     Serial.print("Choosing new gauss Parameters: mu = "), Serial.print(mu), Serial.print(", sigma = "), Serial.println(sigma);
}

// This function creates a sparkle/fire effect, found in unstable lightsabers (e.g. Kylo Ren's saber)
// Only the brightness of the LEDs is changed, no color change
void idleSparkleEffect()
{
    static uint32_t lastUpdate = 0;

    if (millis() - lastUpdate > cfg.blade.sparkle_interval)
    {
        lastUpdate = millis();
        for (uint16_t i = 0; i < BLADE_NUM_LEDS; i++)
        {
            if (random(100) < cfg.blade.sparkle_chance) // Decide whether the pixel should be a "standard sparkle"  |  e.g. 90 means 90%
            {
                // Choose a random brightness
                uint8_t flicker = random(cfg.blade.sparkle_min_brightness, cfg.blade.sparkle_max_brightness); // Random brightness between min and max
                bladeStrip.SetPixelColor(i, RgbColor(
                                                (bladeColor.R * flicker) / 255,
                                                (bladeColor.G * flicker) / 255,
                                                (bladeColor.B * flicker) / 255));
            }
            else // If the pixel should not sparkle at all, just show the bladeColor
            {
                bladeStrip.SetPixelColor(i, bladeColor);
            }
            if (random(1000) < cfg.blade.super_sparkle_chance) // Decide whether this pixel should be a "super sparkle"  |  e.g. 5 means 0.5 %
            {
                // Generate a random grayscale value - all color channels can light up
                uint8_t flicker = random(0, cfg.blade.sparkle_max_brightness * 0.8); // Random brightness
                bladeStrip.SetPixelColor(i, RgbColor(flicker));
            }
        }
    }
}

// This function creates a color fade effect that cycles through colors
void idleColorFadeEffect()
{
    static uint32_t lastUpdate = 0;
    static float hue = 0.0f;
    const uint32_t interval = 100;

    if (millis() - lastUpdate > interval)
    {
        lastUpdate = millis();
        // hue += 0.01f; // Shift the hue
        // if (hue > 1.0f)
        //     hue = 0.0f;
        hue += 0.01f;
        hue = fmod(hue, 1.0f);

        for (int i = 0; i < BLADE_NUM_LEDS; ++i)
        {
            bladeStrip.SetPixelColor(i, HslColor(hue, 1.0f, 0.5f)); // Color change with medium brightness
        }
    }
}

// This Function creates a rainbow effect that cycles through colors
void idleRainbowEffect()
{
    static uint32_t lastUpdate = 0;
    static float hueOffset = 0.0f;
    const uint32_t interval = 20;

    if (millis() - lastUpdate > interval)
    {
        lastUpdate = millis();
        hueOffset += 0.01f; // small step width for smooth movement

        // hueOffset can grow larger than 1; fmod is applied per LED
        float normalizedOffset = fmod(hueOffset, 1.0f);

        for (int i = 0; i < BLADE_NUM_LEDS; ++i)
        {
            // Tip = i=0, hilt = i=BLADE_NUM_LEDS-1 → color travels towards the tip
            float positionHue = (float)(BLADE_NUM_LEDS - 1 - i) / BLADE_NUM_LEDS;
            float hue = fmod(normalizedOffset + positionHue, 1.0f);

            bladeStrip.SetPixelColor(i, HslColor(hue, 1.0f, 0.5f));
        }
    }
}
