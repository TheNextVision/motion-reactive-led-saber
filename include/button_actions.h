#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// External variables and functions used in multiple files
extern volatile bool btnHeld;
extern portMUX_TYPE mux;
extern bool saberActive;

// Function prototypes
void handleButtonEvent();
void handleBtnPressDuration();
bool checkBtnPressDurationShutoff();
void handleShortPress();
void handleMediumPress();
void handleLongPress();
void handleLongestPress();
