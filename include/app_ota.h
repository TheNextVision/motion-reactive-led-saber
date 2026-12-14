#pragma once
#include <ArduinoJson.h>
class WebSocketsServer;

// Control requests cross a queue; ArduinoOTA and its callbacks belong to Core 0.
bool appOtaSetup();
void appOtaRelease();
bool appOtaRequest(bool enable, const char *password, String &error);
bool appOtaActive();
bool appOtaBusy();
void appOtaDescribe(JsonObject state);
void appOtaLoop(WebSocketsServer &socket);
void appOtaEnd();
