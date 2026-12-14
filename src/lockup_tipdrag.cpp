#include "lockup_tipdrag.h"

#include "config.h"
#include "audio.h"
#include "sdcard.h"
#include "sound_selector.h"
#include "blade_effects.h"

void startLockup()
{
    randomLockup(); // Randomly select a lockup sound
    centerLockup.store(-1);
    wav[WAV_SPECIAL].repeat = true; // Ensure the lockup sound can repeat
    lockup.store(true);
}

void startTipDrag()
{
    randomTipDrag(); // Randomly select a tip drag sound
    // restartWav(WAV_SPECIAL);
    wav[WAV_SPECIAL].repeat = true; // Ensure the tip drag sound can repeat
    tipDrag.store(true);
}

void stopLockupTipDrag()
{
    bool wasActive = lockup.load() || tipDrag.load();
    lockup.store(false);
    tipDrag.store(false);
    wav[WAV_SPECIAL].repeat = false; // Stop repeating the sound
    // Only stop the channel when a lockup/tip drag actually ran: WAV_SPECIAL is shared
    // with the font announce sound, and this function also runs on button release -
    // an unconditional stop here cut off a running announce mid-play when the button
    // was released during a twist font change (field-reported).
    if (wasActive)
        wav[WAV_SPECIAL].playing = false; // Stop the sound if it is currently playing
}