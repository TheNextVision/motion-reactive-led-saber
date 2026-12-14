#include "runtime_diagnostics.h"
#include <esp_attr.h>
#include <esp_system.h>
#if SABER_PERSISTENT_DIAGNOSTICS
#include <Preferences.h>
#endif

namespace {
constexpr uint32_t MAGIC = 0x53414232;
struct Slot { uint32_t value, inverse; };
struct Trace { uint32_t magic; Slot main, network; };
RTC_NOINIT_ATTR volatile Trace retained;
uint32_t previousMain = 0, previousNetwork = 0;
bool previousValid = false;
// Fixed, versioned record; no pointers, strings, or heap data survive a boot.
struct FaultRecord {
    uint32_t magic, version, reset, previousValid, main, network, check;
};
FaultRecord storedFault{};
bool captureAttempted = false;
uint32_t checksum(const FaultRecord &r) {
    return r.magic ^ r.version ^ r.reset ^ r.previousValid ^ r.main ^ r.network ^ 0xa5b3c781;
}
bool validFault(const FaultRecord &r) { return r.magic == MAGIC && r.version == 1 && r.check == checksum(r); }
void readFault() {
#if SABER_PERSISTENT_DIAGNOSTICS
    Preferences prefs;
    if (!prefs.begin("saber-diag", true)) return; // Never create a namespace on a healthy boot.
    FaultRecord candidate{};
    if (prefs.getBytesLength("sd-fault") == sizeof(candidate) &&
        prefs.getBytes("sd-fault", &candidate, sizeof(candidate)) == sizeof(candidate) && validFault(candidate)) storedFault = candidate;
    prefs.end();
#endif
}
const char *stageName(uint32_t stage) {
    switch (stage) {
        case 1: return "Boot: setup";
        case 2: return "Boot: SD initialization";
        case 3: return "Boot: SD ready";
        case 10: return "Wi-Fi: entering app mode";
        case 20: return "Wi-Fi exit: closing requested";
        case 21: return "Wi-Fi exit: releasing queues";
        case 22: return "Wi-Fi exit: restoring saved profiles";
        case 23: return "Wi-Fi exit: loading soundfont";
        case 24: return "Wi-Fi exit: storing font index";
        case 25: return "Wi-Fi exit: standby ready";
        case 30: return "Network: running";
        case 31: return "Network: stopping services";
        case 32: return "Network: stopping Wi-Fi";
        case 33: return "Network: Wi-Fi stopped";
        case 34: return "Network: objects destroyed";
        default: return "No trace";
    }
}
const char *resetName(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_POWERON: return "Power on";
        case ESP_RST_SW: return "Software restart";
        case ESP_RST_PANIC: return "Panic / exception";
        case ESP_RST_INT_WDT: return "Interrupt watchdog";
        case ESP_RST_TASK_WDT: return "Task watchdog";
        case ESP_RST_WDT: return "Watchdog";
        case ESP_RST_BROWNOUT: return "Brownout";
        case ESP_RST_EXT: return "External reset";
        case ESP_RST_DEEPSLEEP: return "Deep sleep wakeup";
        default: return "Unknown / other reset";
    }
}
}
void runtimeDiagnosticsBegin() {
    storedFault = {}; captureAttempted = false;
    previousMain = previousNetwork = 0;
    readFault();
    const auto reason = esp_reset_reason();
    // Cold start / unstable supply cannot promise retention. Each core owns a
    // separate slot; complement detects an interrupted/torn update.
    previousValid = reason != ESP_RST_POWERON && reason != ESP_RST_BROWNOUT && retained.magic == MAGIC;
    if (previousValid && retained.main.inverse == ~retained.main.value) previousMain = retained.main.value;
    if (previousValid && retained.network.inverse == ~retained.network.value) previousNetwork = retained.network.value;
    retained.magic = 0;
    retained.main.value = 0; retained.main.inverse = ~uint32_t(0);
    retained.network.value = 0; retained.network.inverse = ~uint32_t(0);
    retained.magic = MAGIC;
    runtimeDiagnosticsMark(1);
}
void runtimeDiagnosticsMark(uint32_t stage, bool network) {
    volatile Slot &slot = network ? retained.network : retained.main;
    slot.value = stage; slot.inverse = ~stage;
}
void runtimeDiagnosticsCaptureSdFailure() {
#if SABER_PERSISTENT_DIAGNOSTICS
    // Called once BEFORE the fatal SD loop. Keep the first valid record forever:
    // repeated failures and later healthy boots never append or overwrite it.
    if (captureAttempted || validFault(storedFault)) return;
    captureAttempted = true;
    FaultRecord record{MAGIC, 1, uint32_t(esp_reset_reason()), uint32_t(previousValid), previousMain, previousNetwork, 0};
    record.check = checksum(record);
    Preferences prefs;
    if (!prefs.begin("saber-diag", false)) return;
    if (prefs.putBytes("sd-fault", &record, sizeof(record)) == sizeof(record)) storedFault = record;
    prefs.end();
#endif
}
void runtimeDiagnosticsDescribe(JsonObject state) {
    JsonObject info = state.createNestedObject("runtimeDiagnostics");
    JsonObject fault = info.createNestedObject("sdFault");
    fault["available"] = validFault(storedFault);
    if (validFault(storedFault)) {
        fault["resetReason"] = resetName(esp_reset_reason_t(storedFault.reset));
        fault["previousAvailable"] = bool(storedFault.previousValid);
        fault["previousMain"] = stageName(storedFault.main);
        fault["previousNetwork"] = stageName(storedFault.network);
    }
    info["resetReason"] = resetName(esp_reset_reason());
    info["previousAvailable"] = previousValid;
    info["previousMain"] = stageName(previousMain);
    info["previousNetwork"] = stageName(previousNetwork);
    info["currentMain"] = stageName(retained.main.value);
    info["currentNetwork"] = stageName(retained.network.value);
}
