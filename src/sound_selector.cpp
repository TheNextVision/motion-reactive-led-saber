#include "sound_selector.h"
#include "config.h"
#include "sdcard.h"
#include "audio.h"

// ==== RANDOM SOUND SELECTION FUNCTIONS ====
// All functions unconditionally select a random sound and return the updated index.

// Random H/L swing change
uint8_t randomSwingPair()
{
    uint8_t numPairs = min(swingHighFiles.size(), swingLowFiles.size());
    if (numPairs > 1)
    {
        uint8_t newPair = random(numPairs); // generate a new random pair index --> same pair is possible

        if (newPair != currentSwingPair)
            setCurrentSwingPair(newPair); // The swing pair is only set if it has changed, because separate WAV files are used for high swing and low swing (unlike WAV_SPECIAL). setCurrentSwingPair() performs SD card I/O (closes and re-opens the two swing files), so skip it when the pair is unchanged.
    }
    return currentSwingPair; // Return the current pair (whether updated or not)
}

// Random hyswing change
uint8_t randomHyswing()
{
    // Change the hyswing sound when no hyswing is currently playing
    if (!wav[WAV_SPECIAL].playing)
    {
        uint8_t numSounds = hyswingFiles.size();
        if (numSounds > 1)
        {
            uint8_t newSound;
            do
            {
                newSound = random(numSounds); // generate a new random sound index
            } while (newSound == currentHyswing); // ensure new sound is different from current

            setCurrentHyswing(newSound);
        }
    }
    return currentHyswing; // Return the current hyswing sound (whether updated or not)
}

// Random blaster change
uint8_t randomBlaster()
{
    // Change the blaster sound
    uint8_t numSounds = blasterFiles.size();
    uint8_t newSound = 0; // Default to 0 if only one sound is available
    if (numSounds > 1)
    {
        do
        {
            newSound = random(numSounds); // generate a new random sound index
        } while (newSound == currentBlaster); // ensure new sound is different from current
    }
    setCurrentBlaster(newSound); // The blaster sound is always set, even if only 1 sound is available, because a different special sound may have been set before (e.g. hyswing, clash, stab)

    return currentBlaster; // Return the current blaster sound (whether updated or not)
}

// Random clash change
uint8_t randomClash()
{
    // Change the clash sound
    uint8_t numSounds = clashFiles.size();
    uint8_t newSound = 0; // Default to 0 if only one sound is available
    if (numSounds > 1)
    {
        do
        {
            newSound = random(numSounds); // generate a new random sound index
        } while (newSound == currentClash); // ensure new sound is different from current
    }
    setCurrentClash(newSound); // The clash sound is always set, even if only 1 sound is available, because a different special sound may have been set before (e.g. hyswing, blaster, stab)

    return currentClash; // Return the current clash sound (whether updated or not)
}

// Random stab change
uint8_t randomStab()
{
    // Change the stab sound
    uint8_t numSounds = stabFiles.size();
    uint8_t newSound = 0; // Default to 0 if only one sound is available
    if (numSounds > 1)
    {
        do
        {
            newSound = random(numSounds); // generate a new random sound index
        } while (newSound == currentStab); // ensure new sound is different from current
    }
    setCurrentStab(newSound); // The stab sound is always set, even if only 1 sound is available, because a different special sound may have been set before (e.g. clash, hyswing, blaster)

    return currentStab; // Return the current stab sound (whether updated or not)
}

// Random lockup change
uint8_t randomLockup()
{
    // Change the lockup sound
    uint8_t numSounds = lockupFiles.size();
    uint8_t newSound = 0; // Default to 0 if only one sound is available
    if (numSounds > 1)
    {
        do
        {
            newSound = random(numSounds); // generate a new random sound index
        } while (newSound == currentLockup); // ensure new sound is different from current
    }
    setCurrentLockup(newSound); // The lockup sound is always set, even if only 1 sound is available, because a different special sound may have been set before (e.g. clash, hyswing, blaster)

    return currentLockup; // Return the current lockup sound (whether updated or not)
}

// Random tip drag change
uint8_t randomTipDrag()
{
    // Change the tip drag sound
    uint8_t numSounds = tipDragFiles.size();
    uint8_t newSound = 0; // Default to 0 if only one sound is available
    if (numSounds > 1)
    {
        do
        {
            newSound = random(numSounds); // generate a new random sound index
        } while (newSound == currentTipDrag); // ensure new sound is different from current
    }
    setCurrentTipDrag(newSound); // The tip drag sound is always set, even if only 1 sound is available, because a different special sound may have been set before (e.g. clash, hyswing, blaster)

    return currentTipDrag; // Return the current tip drag sound (whether updated or not)
}
