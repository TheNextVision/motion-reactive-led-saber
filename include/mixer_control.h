#pragma once

extern unsigned long startupTime;
extern bool wavReplaced;

// Prototype functions
void handleIdleStart();
void handleIdleFadeIn();
void handleStopAndIdleFadeOut();
void handleIdleFadeOut();

void changeStartStopSound(bool isStart, unsigned long &idleFadeStartTime, bool &idleFadeActive);