#include "system.h"

#include <Arduino.h>
#include "esp_adc_cal.h" // for eFuse calibration

#include "blade_control.h"
#include "mixer_control.h"
#include "button_actions.h"
#include "sdcard.h"
#include "error.h"
#include "battery.h"
#include "audio.h"
#include "lockup_tipdrag.h"
#include "blaster.h"
#include "swing.h"

unsigned long lastSaberOffTime = 0; // Time of the last power-off

// ==== Lightsaber On/Off ====
void turnSaberOn()
{
    if (millis() - lastSaberOffTime < cfg.timing.ignition_dead_time)
    {
        if (outputSerial)
            Serial.println("Saber cannot be turned ON yet. Minimum off duration not met.");
        return; // Abort if the minimum time has not elapsed yet
    }

    // Button-LED einschalten
    digitalWrite(BtnLED_PIN, HIGH); // Turn on the button LED
    blinkBtnLEDenable = false;      // Disable the blinking of the button LED

    if (outputSerial)
        Serial.println("Turning saber ON");
    saberActive = true;
    wavReplaced = false; // reset wavReplaced to allow new File to be loaded again

    // WLED
    turnBladeOn(); // Turn on the blade strip
}

void turnSaberOff()
{
    if (outputSerial)
        Serial.println("Turning saber OFF");
    saberActive = false;
    wavReplaced = false; // reset wavReplaced to allow new File to be loaded again

    // Stop all special sounds and clear their effect flags. Lockup/tip drag set
    // repeat = true, so without this the sound would keep looping after power-off
    // and a following font change would close the file under the mixer (crash).
    stopLockupTipDrag();
    // stopLockupTipDrag() only stops WAV_SPECIAL when a lockup/tip drag ran (it is also
    // called on button release and must not cut off the font announce there). At power-
    // off nothing on this channel may survive (e.g. a blaster mid-play), so stop it
    // unconditionally here.
    wav[WAV_SPECIAL].playing = false;
    blaster.store(false);
    clash.store(false);

    // WLED
    turnBladeOff(); // Turn off the blade strip

    lastSaberOffTime = millis(); // Store the time of the power-off
}

// ==== System On/Off ====
void turnSystemOn()
{

    pinMode(BtnLED_PIN, OUTPUT);    // Pin to enable the button LED
    pinMode(Btn_PIN, INPUT_PULLUP); // Button as input with pull-up
    digitalWrite(BtnLED_PIN, HIGH); // Turn on the button LED

    // deactivate Wireless Communication
    // WiFi.mode(WIFI_OFF);
    // btStop();

    // Set up the ADC
    analogReadResolution(12);                          // 12-bit
    analogSetPinAttenuation(BATTERY_ADC_PIN, ADC_0db); // 0 dB → max ~1.1V

    // Initialize the eFuse calibration for the unit that actually owns the pin.
    // GPIO13 is ADC2 on the classic ESP32; ADC1 covers GPIO32-39.
    const adc_unit_t batteryAdcUnit = BATTERY_ADC_IS_ADC1 ? ADC_UNIT_1 : ADC_UNIT_2;
    esp_adc_cal_characterize(batteryAdcUnit, ADC_ATTEN_DB_0, ADC_WIDTH_BIT_12, 1100, &adcChars);

    Serial.begin(115200); // Used for info/debug

    setupBlade(); // Setup the Blade LEDs
    turnSaberOn();
}

void turnSystemOff(bool eepromSave)
{
    if (eepromSave)
        saveCurrentFontToEEPROM(); // Save the current font to EEPROM

    // Turn off the WLED
    wledSetSolid(RgbColor(0)); // Set WLED to black (off)

    // Turn off the button LED
    digitalWrite(BtnLED_PIN, LOW);

    // Deactivate the buck converter --> switches off the entire system
    digitalWrite(ENABLE_PIN, LOW);
}