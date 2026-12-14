#include <cassert>
#include <cstdint>
#include <iostream>
#include "button_actions.h"
#include "app_mode.h"
#include "blade_control.h"
#include "config.h"
#include "imu.h"

TestConfig cfg;
TestSerial Serial;
TestImu imu;
bool outputSerial = false;
volatile bool btnHeld = false; // Intentionally never set: GPIO polling must suffice.
int mux = 0;
uint32_t now = 0;
int pin = HIGH;
BladeState blade = BLADE_OFF;
bool appActive = false;
int starts = 0, stops = 0, ignitions = 0, shutdowns = 0, lockups = 0, blasters = 0;
unsigned long millis() { return now; }
int digitalRead(int) { return pin; }
BladeState getBladeState() { return blade; }
bool appModeActive() { return appActive; }
bool appModeStart() { ++starts; appActive = true; return true; }
void appModeRequestStop() { ++stops; appActive = false; }
bool appOtaActive() { return false; }
void turnSaberOn() { ++ignitions; saberActive = true; blade = BLADE_ON; }
void turnSaberOff() { saberActive = false; blade = BLADE_TURNING_OFF; }
void turnSystemOff(bool) { ++shutdowns; }
void handleBlaster() { ++blasters; }
void startLockup() { ++lockups; }
void startTipDrag() { ++lockups; }
void stopLockupTipDrag() {}

void tick(uint32_t elapsed) { now += elapsed; handleButtonEvent(); handleBtnPressDuration(); }
void press() { pin = LOW; tick(1); tick(20); }
void release() { pin = HIGH; tick(1); tick(20); }
void standby() { saberActive = false; blade = BLADE_OFF; appActive = false; }

int main() {
    // A normal short press ignites on its debounced release, with no double-click wait.
    press(); tick(90); release();
    assert(ignitions == 1 && starts == 0);
    tick(1000); assert(ignitions == 1);
    // Normal on-blade short press still triggers a blaster; long hold still lockup.
    press(); tick(90); release(); assert(blasters == 1);
    press(); tick(1700); assert(lockups == 1); release(); assert(starts == 0);
    standby();
    // Switch bounce must not become a short press/ignition.
    pin = LOW; tick(1); pin = HIGH; tick(5); tick(25); assert(ignitions == 1);
    // An indefinitely held button activates once and consumes its release.
    press(); tick(APP_HOLD_MS); assert(starts == 1);
    tick(6000); assert(starts == 1 && stops == 0);
    release(); assert(ignitions == 1 && shutdowns == 0);
    press(); tick(90); release(); assert(stops == 1);
    // Hold begun during retraction becomes eligible when the blade reaches OFF.
    standby(); blade = BLADE_TURNING_OFF;
    press(); tick(500); blade = BLADE_OFF; tick(1600);
    assert(starts == 2); release();
    // If the loop stalls over the threshold, the first release sample still activates.
    standby(); press(); tick(1800);
    now += 250; release(); assert(starts == 3 && ignitions == 1);
    // Debounce time cannot turn a too-short hold into a WLAN activation.
    standby(); press(); tick(1964);
    pin = HIGH; tick(1); tick(10); tick(10); assert(starts == 3);
    // Unsigned elapsed time is valid across millis() rollover.
    now = UINT32_MAX - 100; standby();
    press(); tick(APP_HOLD_MS); assert(starts == 4); release();
    std::cout << "Button tests passed: immediate ignition, GPIO without ISR, debounce, hold/release, retraction, rollover and existing actions.\n";
}
