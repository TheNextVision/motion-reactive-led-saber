#pragma once

#include "audio.h"
#include "config.h"

#include <stdint.h>
#include <vector>

extern std::vector<String> fontNames;
extern std::vector<String> swingHighFiles;
extern std::vector<String> swingLowFiles;
extern std::vector<String> hyswingFiles;
extern std::vector<String> blasterFiles;
extern std::vector<String> clashFiles;
extern std::vector<String> stabFiles;
extern std::vector<String> lockupFiles;
extern std::vector<String> tipDragFiles;

extern uint8_t currentSwingPair;
extern uint8_t currentHyswing;
extern uint8_t currentBlaster;
extern uint8_t currentClash;
extern uint8_t currentStab;
extern uint8_t currentLockup;
extern uint8_t currentTipDrag;

extern const char *DEFAULT_PATH;
extern const char *wavFiles[NUM_WAVS + 1];

// Prototype functions
bool loadConfig(const char *path, SaberConfig &config);
void setStartStopSound(bool isStart);
uint8_t scanHyswing(const char *hyswingFolderPath);
uint8_t setCurrentHyswing(uint8_t idx = 0);
uint8_t scanSwingPairs(const char *swingFolderPath);
uint8_t setCurrentSwingPair(uint8_t idx = 0);
uint8_t scanBlaster(const char *blasterFolderPath);
uint8_t setCurrentBlaster(uint8_t idx = 0);
uint8_t scanClashes(const char *clashFolderPath);
uint8_t setCurrentClash(uint8_t idx = 0);
uint8_t scanStabs(const char *stabFolderPath);
uint8_t setCurrentStab(uint8_t idx = 0);
uint8_t scanLockup(const char *lockupFolderPath);
uint8_t setCurrentLockup(uint8_t idx = 0);
uint8_t scanTipDrag(const char *tipDragFolderPath);
uint8_t setCurrentTipDrag(uint8_t idx = 0);
uint8_t scanFonts(const char *fontFolderPath);
uint8_t setCurrentFont(uint8_t idx = 0);
uint8_t setFirstFont();
uint8_t saveCurrentFontToEEPROM();
uint8_t nextFont();
uint8_t previousFont();
void announceFont();
void buildFontPaths();
void sdCardInit();