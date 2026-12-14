#include "blade_control.h"

#include "config.h"
#include "error.h"
#include "blade_idle.h"
#include "blade_effects.h"

#include <Arduino.h>
#include <atomic>
#include <NeoPixelBus.h>

// Defines the LED strip (GRB color scheme)
NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> bladeStrip(BLADE_NUM_LEDS, BLADE_DATA_PIN);

// Defines the blade color
RgbColor bladeColor(0, 0, 0); // Initial color (off)

static std::atomic<int> bladeStateAtomic{static_cast<int>(BLADE_OFF)}; // Current state of the blade
static unsigned long startTime = 0;                                    // Timestamp of the last step
float bladeProgress = 0.0f;                                            // Ignition/retraction progress (0-1.0)
static uint16_t lastActiveLEDs = 0;                                    // Stores the number of recently active LEDs

void taskBlade(void *parameter)
{
    // Serial.print("Task_WledBlade running on core ");
    // Serial.println(xPortGetCoreID());

    // Blade Setup is handled in system.cpp -> turnSystemOn()

    while (1)
    {
        handleBladeState(); // Process the current blade state

        if (uxTaskGetStackHighWaterMark(NULL) < 500)
            wledSetSolid(RgbColor(255, 0, 0)); // Show red when the stack is almost overflowing

        vTaskDelay(1 / portTICK_PERIOD_MS); // Delay in ticks converted to ms
    }
}

// Getter (read access to the atomic variable)
BladeState getBladeState()
{
    return static_cast<BladeState>(bladeStateAtomic.load(std::memory_order_relaxed));
}

// Setter (write access to the atomic variable)
void setBladeState(BladeState state)
{
    bladeStateAtomic.store(static_cast<int>(state), std::memory_order_relaxed);
}

void handleBladeState()
{
    bool pixelsChanged = false; // Variable which lets the handle functions indicate a change in Pixelcolor has occured

    switch (getBladeState())
    {
    case BLADE_OFF:
        // Blade is off, nothing to do
        break;

    case BLADE_TURNING_ON:
        handleBladeIdle(pixelsChanged);
        handleBladeOnExtended(pixelsChanged);
        break;

    case BLADE_ON:
        handleBladeIdle(pixelsChanged);
        handleEffects(pixelsChanged); // bladeStrip.Show(); is only executed in handleEffects()
        break;

    case BLADE_TURNING_OFF:
        handleBladeIdle(pixelsChanged);
        handleBladeOff(pixelsChanged);
        break;

    default:
        // if (outputSerial)
        //     Serial.println("Unknown blade state.");
        break;
    }

    if (pixelsChanged) // Only update Blade if a change has occured
        bladeStrip.Show();
}

bool turnBladeOn() // This function can be called from anywhere to turn the blade on
{
    BladeState current = getBladeState();
    if (current == BLADE_OFF || current == BLADE_TURNING_OFF)
    {
        setBladeState(BLADE_TURNING_ON); // Change the state
        // bladeProgress = 0;             // reset the progress

        if (outputSerial)
            Serial.println("Turning blade ON...");

        return true;
    }
    else
    {
        if (outputSerial)
            Serial.println("Blade is already ON.");
    }
    return false;
}

bool turnBladeOff() // This function can be called from anywhere to turn the blade off
{
    BladeState current = getBladeState();
    if (current == BLADE_ON || current == BLADE_TURNING_ON)
    {
        setBladeState(BLADE_TURNING_OFF); // Change the state
        // bladeProgress = 100;            // Set the progress to 100%

        if (outputSerial)
            Serial.println("Turning blade OFF...");

        return true;
    }
    else
    {
        if (outputSerial)
            Serial.println("Blade is already OFF.");
    }
    return false;
}

void handleBladeOnExtended(bool &pixelChanged)
{
    if (cfg.effects.ignition_2step) // If ignition_2step is configured, handle the ignition in two steps
    {
        static unsigned long startTimeLocal = 0;
        static bool startTimeSet = false; // Flag to check if startTime has been set
        if (!startTimeSet)
        {
            startTimeLocal = millis(); // Set start time
            startTimeSet = true;       // Mark that startTimeLocal has been set
        }
        // if (millis() - startTimeLocal < cfg.timing.startup_firststep_time)
        if (bladeProgress < cfg.timing.startup_firststep_progress_target)                                                 // If the progress is less than the first step target
            handleBladeOn(pixelChanged, cfg.timing.startup_firststep_progress_target, cfg.timing.startup_firststep_time); // Handle the first step of the ignition
        else if (millis() - startTimeLocal < cfg.timing.delay_between_steps + cfg.timing.startup_firststep_time)
            // do nothing, just wait
            // Progress still needs to be set to a constantly fixed value, so the blade does not turn on completely suddenly
            setBladeProgress(cfg.timing.startup_firststep_progress_target); // Set the progress to the first step target
        // else if (millis() - startTimeLocal < cfg.timing.startup_time + cfg.timing.delay_between_steps + cfg.timing.startup_firststep_time)
        else if (bladeProgress < 1.0f)                                  // If the progress is less than 100%
            handleBladeOn(pixelChanged, 1.0f, cfg.timing.startup_time); // Handle the second step of the ignition
        else
        {                           // is only reached at the next blade activation, so the state must be reset first
            startTimeSet = false;   // reset the flag for the next ignition
            setBladeProgress(0.0f); // reset the progress to 0
        }
    }
    else // If ignition_2step is not configured, handle the ignition without 2-step ignition
    {
        // Handle the ignition without 2-step ignition
        handleBladeOn(pixelChanged, 1.0f, cfg.timing.startup_time);
    }
}

// Handles the blade ignition sequence
void handleBladeOn(bool &pixelChanged, float progressTarget, int progressTime) // Prerequisite: this function must only be called when BladeState == BLADE_TURNING_ON
{
    static bool startTimeSet = false;           // Flag to check whether the start time has been set
    static unsigned long startTimeInternal = 0; // Internal start time for the blade
    static float initialProgress = 0.0f;        // Initial blade progress

    if (!startTimeSet)
    {
        startTimeInternal = millis();    // Set the start time
        startTimeSet = true;             // Mark that the start time has been set
        initialProgress = bladeProgress; // Store the initial progress
        // ! TODO maybe add a parameter indicating that the initialProgress should be taken into account
    }

    unsigned long currentTime = millis();

    // Calculate progress based on the total duration (0-100%)
    bladeProgress = (1.0f - initialProgress) * (currentTime - startTimeInternal) * progressTarget / progressTime + initialProgress;

    if (bladeProgress >= progressTarget)
    {                                   // When the progress has reached the target
        bladeProgress = progressTarget; // Set the progress to the target
        startTimeSet = false;           // reset the internal flag for the next call
    }
    // Clamp progress in case it exceeds 100%
    if (bladeProgress >= 1.0f)
    {
        bladeProgress = 1.0f;    // Maximum progress is 100%
        setBladeState(BLADE_ON); // Set the state to ON as soon as the blade is fully lit
        startTimeSet = false;    // reset the flag for the next ignition

        if (outputSerial)
            Serial.println("Blade is fully ON.");
    }

    static float lastProgress = -1.0f; // Stores the last progress to avoid unnecessary updates
    if (bladeProgress != lastProgress) // Only update when the progress has changed
    {
        lastProgress = bladeProgress;    // Store the current progress
        setBladeProgress(bladeProgress); // Adjust the blade progress
        pixelChanged = true;             // Mark that the pixels have changed
    }
}

// Handles the blade retraction sequence
void handleBladeOff(bool &pixelChanged) // Prerequisite: this function must only be called when BladeState == BLADE_TURNING_OFF
{
    static bool startTimeSet = false; // Check whether startTime has already been set

    if (!startTimeSet)
    {
        startTime = millis(); // Set the start time
        startTimeSet = true;  // Mark that the start time has been set
    }

    unsigned long currentTime = millis();

    // Calculate progress based on the total duration (100-0%)
    bladeProgress = 1.0 - (currentTime - startTime) * 1.0f / cfg.timing.stop_time;

    // Clamp progress in case it drops below 0
    if (bladeProgress <= 0.0f)
    {
        bladeProgress = 0.0f;
        setBladeState(BLADE_OFF); // Set the state to OFF
        startTimeSet = false;     // reset the flag for the next retraction

        if (outputSerial)
            Serial.println("Blade is fully OFF.");
    }

    static float lastProgress = 0.0f;  // Stores the last progress to avoid unnecessary updates
    if (bladeProgress != lastProgress) // Only update when the progress has changed
    {
        lastProgress = bladeProgress;    // Store the current progress
        setBladeProgress(bladeProgress); // Adjust the blade progress
        pixelChanged = true;             // Mark that the pixels have changed
    }
}

// This function applies the blade progress to the strip
void setBladeProgress(float progress)
{
    // Calculate the number of active LEDs based on the progress
    uint8_t activeLEDs = progress * BLADE_NUM_LEDS;

    // Turn off the LEDs above the current progress
    for (uint16_t i = activeLEDs; i < BLADE_NUM_LEDS; i++)
    {
        bladeStrip.SetPixelColor(i, RgbColor(0)); // Turn off the LEDs
    }

    // Debug output
    if (outputSerial)
    {
        Serial.print("Blade Progress: ");
        Serial.print(progress * 100);
        Serial.print("% - Active LEDs: ");
        Serial.println(activeLEDs);
    }
}

void setBladeColor(const RgbColor &color)
{
    if (outputSerial)
    {
        Serial.print("Setting blade color: ");
        Serial.print(color.R);
        Serial.print(", ");
        Serial.print(color.G);
        Serial.print(", ");
        Serial.println(color.B);
    }

    bladeColor = color;
}

void setupBlade()
{
    // Initialize the LED strip
    bladeStrip.Begin();
    bladeStrip.Show(); // Turn off all LEDs

    setBladeState(BLADE_OFF);
    bladeProgress = 0.0f; // Set the progress to 0

    if (outputSerial)
        Serial.println("Blade setup completed.");
}