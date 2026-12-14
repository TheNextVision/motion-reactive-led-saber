#pragma once

#include <ArduinoJson.h>
#include "config.h"

// Main-loop ownership only. The network task never touches profiles, cfg, or SD.
void appProfilesBegin();
bool appProfilesRefresh();
bool appProfilesDirty();
size_t appProfilesJsonCapacity();
void appProfilesApply(const String &font, SaberConfig &config);
uint8_t appProfilesAdjacentFont(uint8_t current, int direction);
uint8_t appProfilesSelectedFont();
void appProfilesCheckpoint();
void appProfilesDiscard();
bool appProfilesSave(String &error);
bool appProfilesCommand(const char *action, JsonObjectConst request, String &error);
void appProfilesDescribe(JsonObject state);

