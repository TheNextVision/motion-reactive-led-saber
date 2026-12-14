#include "button_actions.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.h"
#include "system.h"
#include "sdcard.h"
#include "mixer_control.h"
#include "blaster.h"
#include "imu.h"
#include "lockup_tipdrag.h"
#include "app_mode.h"
#include "app_ota.h"
#include "blade_control.h"

// Shared static variables for all button actions
static bool btnHeldBuffer = false; // Debounced GPIO state, retained through release handling.
static bool btnPushed = false;     // Button state | This variable is necessary to set btnPressStart only once per button press | Alternatively btnPressStart could be set in the ISR, but then the ISR would run longer which is not good for performance
static uint32_t btnPressStart = 0;
static bool appHoldEligible = false;
static bool appHoldHandled = false;
static bool rawPressed = false, stablePressed = false;
static uint32_t rawChangedAt = 0;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 20;
bool saberActive = false; // State of the lightsaber: true = on, false = off

void handleButtonEvent()
{
    // Poll the physical pin as well as servicing the existing interrupt setup.
    // A press held during startup or a missed falling edge must still be detected.
    const bool pressed = digitalRead(Btn_PIN) == LOW;
    const uint32_t now = millis();
    if (pressed != rawPressed) { rawPressed = pressed; rawChangedAt = now; }
    if (uint32_t(now - rawChangedAt) >= BUTTON_DEBOUNCE_MS) stablePressed = rawPressed;
    btnHeldBuffer = stablePressed || btnPushed;

    if (btnHeldBuffer && !btnPushed)
    {
        btnPushed = true; // Button was pressed
        btnPressStart = rawChangedAt;
        // A standby hold may begin while the blade is still retracting.
        appHoldEligible = !saberActive;
        appHoldHandled = false;
        if (outputSerial)
            Serial.print("Button pressed, starting duration timer... ");
    }
}

void handleBtnPressDuration()
{
    static bool longestPressHandled = false; // Status flag for handleLongestPress

    if (btnHeldBuffer)
    {
        // Also check on the release iteration: a slow loop must not miss the
        // threshold just because the user released immediately after two seconds.
        const uint32_t heldUntil = rawPressed ? millis() : rawChangedAt;
        if (appHoldEligible && !appHoldHandled && getBladeState() == BLADE_OFF &&
            uint32_t(heldUntil - btnPressStart) >= APP_HOLD_MS)
        {
            if (appModeActive()) { appModeRequestStop(); appHoldHandled = true; }
            else {
                appHoldHandled = true; // One attempt per hold, including allocation/start failures.
                if (!appModeStart()) Serial.println("[App] Konfigurationsmodus konnte nicht gestartet werden.");
            }
        }
        if (!longestPressHandled && uint32_t(heldUntil - btnPressStart) > cfg.buttons.long_press)
        {
            handleLongestPress();       // Handle longest press action
            longestPressHandled = true; // Mark the action as executed
        }

        if (!stablePressed)
        {
            uint32_t btnPressDuration = rawChangedAt - btnPressStart;
            btnPushed = false; // reset button pushed status
            if (outputSerial)
            {
                Serial.print("Button released after ");
                Serial.print(btnPressDuration);
                Serial.println(" ms");
            }

            portENTER_CRITICAL(&mux);
            btnHeld = false; // reset the button held status
            portEXIT_CRITICAL(&mux);
            btnHeldBuffer = false; // reset the button held buffer accordingly

            longestPressHandled = false;
            if (appHoldHandled)
                return; // Consume release; it must not ignite or power off the saber.

            if (btnPressDuration <= cfg.buttons.short_press)
            {
                handleShortPress(); // Handle short press action
            }
            else if (btnPressDuration <= cfg.buttons.medium_press)
            {
                handleMediumPress(); // Handle medium press action
            }
            else if (btnPressDuration <= cfg.buttons.long_press)
            {
                handleLongPress(); // Handle long press action
            }
            else
            {
                stopLockupTipDrag();
                longestPressHandled = false; // reset when the button is released
            }
        }
    }
}

// This function should only be called when an error has occured and the system needs to be shut down via button press
bool checkBtnPressDurationShutoff()
{
    if (digitalRead(Btn_PIN) == LOW)
        return true;
    return false;
}

void handleShortPress()
{
    if (appModeActive()) { appModeRequestStop(); return; }
    if (outputSerial)
        Serial.println("ShortPress detected.");

    if (!saberActive)
    {
        turnSaberOn(); // Turn on the saber if it is currently off
    }
    else
    {
        if (cfg.effects.blaster_deflect)
            handleBlaster();
    }
}

void handleMediumPress()
{
    if (appModeActive() && appOtaActive()) return; // Never cut power during an armed/running update.
    if (outputSerial)
        Serial.println("MediumPress detected.");

    if (saberActive)
    {
        turnSaberOff();
    }
    else
    {
        turnSystemOff(); // turn off the system if the saber is off and the button is pressed for longer than the mediumPressThreshold
    }
}

void handleLongPress() // currently not used, only very small time interval specified
{
    if (outputSerial)
        Serial.println("LongPress detected.");

    if (saberActive)
    {
    }
    else
    {
    }
}

void handleLongestPress()
{
    if (outputSerial)
        Serial.println("LongestPress detected.");

    if (saberActive)
    {
        if (imu.accel_y_mps2() > 0.0f) // If the saber is active and the acceleration in y direction is positive, it means the saber is pointing upwards
        {
            startLockup(); // Start the lockup effect
        }
        else // If the saber is active and the acceleration in y direction is negative, it means the saber is pointing downwards
        {
            startTipDrag(); // Start the tip drag effect
        }
    }
    else
    {
    }
}
