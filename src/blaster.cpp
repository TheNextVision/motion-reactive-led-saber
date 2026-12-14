#include "blaster.h"

#include "config.h"
#include "audio.h"
#include "sound_selector.h"

void handleBlaster()
{
    randomBlaster();
    // restartWav(WAV_SPECIAL); // Restart the blaster sound
    blaster.store(true);
}