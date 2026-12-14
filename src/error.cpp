#include "error.h"

#include "config.h"
#include "system.h"
#include "button_actions.h"

#include <NeoPixelBus.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

// === Debug WLED initialization ===
NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt0Ws2812xMethod> debugWLED(WLED_NUM_LEDS, WLED_DATA_PIN);

namespace {
StaticSemaphore_t debugLedMutexStorage;
SemaphoreHandle_t debugLedMutex = nullptr;
bool debugErrorActive = false;
bool wifiIndicatorActive = false;
}

bool blinkBtnLEDenable = false; // Variable to control blinking of the button LED

void initDebugWLED()
{
    // The blade task reports errors on Core 0; WLAN status is set on Core 1.
    debugLedMutex = xSemaphoreCreateMutexStatic(&debugLedMutexStorage);
    // Initialize the WLED strip
    debugWLED.Begin();
    debugWLED.Show(); // Make sure all LEDs are off at startup
}

void wledSetSolid(const RgbColor& color)
{
    xSemaphoreTake(debugLedMutex, portMAX_DELAY);
    debugErrorActive = color.R || color.G || color.B;
    wifiIndicatorActive = false;
    debugWLED.ClearTo(color);
    debugWLED.Show();
    xSemaphoreGive(debugLedMutex);
}

void wledSetWifiStatus(bool active)
{
    xSemaphoreTake(debugLedMutex, portMAX_DELAY);
    // Fault colors stay latched until explicitly cleared, including on WLAN exit.
    if (!debugErrorActive && wifiIndicatorActive != active) {
        wifiIndicatorActive = active;
        debugWLED.ClearTo(active ? RgbColor(0, 32, 48) : RgbColor(0));
        debugWLED.Show(); // Only transmit on a status change, never every loop.
    }
    xSemaphoreGive(debugLedMutex);
}

void handleErrorShutdown(){
    // handleButtonEvent(); 
    if(checkBtnPressDurationShutoff()){
        turnSystemOff(false); // Shut down without saving the EEPROM
    }
}

void blinkButtonLED(int blinkInterval) // this function assumes that the button LED is on when starting the function for the first time
{
    static unsigned long lastBlinkTime = 0;

    unsigned long currentMillis = millis();
    if (currentMillis - lastBlinkTime >= blinkInterval) // Check whether the interval has elapsed
    {
        // Read the current LED state and toggle it
        bool ledState = digitalRead(BtnLED_PIN);
        digitalWrite(BtnLED_PIN, !ledState); // Toggle the LED state
        lastBlinkTime = currentMillis;      // Update the timestamp
    }
}
