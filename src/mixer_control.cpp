#include "mixer_control.h"
#include "config.h"
#include "sdcard.h"
#include "audio.h"

#include <Arduino.h>

unsigned long startupTime = 0;
static bool idleFadeInActive = false;
static bool idleFadeOutActive = false;
static unsigned long idleFadeInStartTime = 0;
static unsigned long idleFadeOutStartTime = 0;
bool wavReplaced = false;

void handleIdleStart()
{
  if (!idleFadeInActive && !wavReplaced && (millis() - startupTime > cfg.timing.startup_time))
  {
    wav[WAV_IDLE].playing = true;
  wav[WAV_IDLE].volume = 0.0f;
  changeStartStopSound(true, idleFadeInStartTime, idleFadeInActive); // Load the idle file into wav[WAV_IDLE] and start the fade-in
  }
}

void handleIdleFadeIn()
{
  if (idleFadeInActive)
  {
    unsigned long fadeElapsed = millis() - idleFadeInStartTime;
    float fadeProgress = (float)fadeElapsed / (float)cfg.timing.idle_fadein_time;
    if (fadeProgress >= 1.0f)
    {
      fadeProgress = 1.0f;
      idleFadeInActive = false; // Fade-in complete
      wav[WAV_SWING_HIGH].playing = true;
      wav[WAV_SWING_LOW].playing = true;
    }

    wav[WAV_IDLE].volume = cfg.sound.idle_volume * fadeProgress;
  }
}

void handleStopAndIdleFadeOut()
{
  if (!idleFadeOutActive && !wavReplaced)
  {
    changeStartStopSound(false, idleFadeOutStartTime, idleFadeOutActive);
  }
}

void handleIdleFadeOut()
{
  if (idleFadeOutActive)
  {
    unsigned long fadeElapsed = millis() - idleFadeOutStartTime;
    float fadeProgress = (float)fadeElapsed / (float)cfg.timing.idle_fadeout_time;
    if (fadeProgress > 1.0f)
      fadeProgress = 1.0f;
    wav[WAV_IDLE].volume = cfg.sound.idle_volume * (1.0f - fadeProgress);

    if (fadeProgress >= 1.0f)
    {
      wav[WAV_IDLE].playing = false; // Really stop the idle sound
      idleFadeOutActive = false;
    }
  }
}

void changeStartStopSound(bool isStart, unsigned long &idleFadeStartTime, bool &idleFadeActive)
{
  // Load the new file into wav[WAV_STARTSTOP]
  setStartStopSound(isStart); // Set the start/stop sound file path

  wav[WAV_STARTSTOP].repeat = false;
  wav[WAV_STARTSTOP].playing = true;

  if (!isStart)
  {
    // Disable smooth swing --> important! handleStopAndIdleFadeOut must be called after handleSmoothSwing
    wav[WAV_SWING_HIGH].playing = false;
    wav[WAV_SWING_LOW].playing = false;
  }

  idleFadeStartTime = millis();
  idleFadeActive = true;
  wavReplaced = true;
}