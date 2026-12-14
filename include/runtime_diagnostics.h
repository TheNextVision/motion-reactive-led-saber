#pragma once
#include <ArduinoJson.h>
#include <stdint.h>
// Temporary persistent capture: set to 0 to disable all diagnostic NVS writes.
#ifndef SABER_PERSISTENT_DIAGNOSTICS
#define SABER_PERSISTENT_DIAGNOSTICS 1
#endif
// Regular breadcrumbs use RTC RAM only. NVS captures the first SD-init fault.
void runtimeDiagnosticsCaptureSdFailure();
void runtimeDiagnosticsBegin();
void runtimeDiagnosticsMark(uint32_t stage, bool network = false);
void runtimeDiagnosticsDescribe(JsonObject state);
