#include "app_ota.h"
#include "app_ota_policy.h"
#include <ArduinoOTA.h>
#include <WebSocketsServer.h>
#include <atomic>
#include <memory>
#include <esp_ota_ops.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace {
struct Control { bool enable; char password[65]; };
QueueHandle_t controls = nullptr;
std::atomic<bool> enabled{false}, busy{false}, pending{false};
std::atomic<unsigned> seconds{0}, progress{0}, failure{0};
std::unique_ptr<ArduinoOTAClass> service; // Network-task ownership only.
AppOtaWindow window;
bool completed = false;
uint32_t rebootAt = 0, lastStatus = 0;

const char *errorText() {
    switch (failure.load()) {
        case 1: return "OTA-Passwort stimmt nicht überein.";
        case 2: return "Firmware passt nicht in die OTA-Partition oder Update konnte nicht starten.";
        case 3: return "Rückverbindung zum Upload-Rechner fehlgeschlagen. Firewall prüfen.";
        case 4: return "Übertragung unterbrochen. Firmware wurde nicht aktiviert.";
        case 5: return "Firmware-Prüfung fehlgeschlagen. Firmware wurde nicht aktiviert.";
        case 6: return "Nur Firmware-Updates sind erlaubt, keine Dateisystem-Uploads.";
        case 7: return "Keine zweite OTA-App-Partition vorhanden. Zuerst per USB einrichten.";
        default: return "";
    }
}

void publish(WebSocketsServer &socket) {
    StaticJsonDocument<512> doc;
    appOtaDescribe(doc.to<JsonObject>());
    doc["type"] = "ota";
    String json; serializeJson(doc, json);
    socket.broadcastTXT(json);
    lastStatus = millis();
}
} // namespace

bool appOtaSetup() {
    enabled.store(false); busy.store(false); pending.store(false);
    seconds.store(0); progress.store(0); failure.store(0);
    completed = false; window.end();
    controls = xQueueCreate(1, sizeof(Control));
    return controls != nullptr;
}

void appOtaRelease() {
    if (controls) { vQueueDelete(controls); controls = nullptr; }
}

bool appOtaActive() { return enabled.load() || pending.load(); }
bool appOtaBusy() { return busy.load(); }

bool appOtaRequest(bool enable, const char *password, String &error) {
    if (busy.load() || pending.load()) { error = "OTA ist beschäftigt."; return false; }
    if (enable && enabled.load()) { error = "OTA ist bereits aktiv."; return false; }
    if (enable && !AppOtaWindow::validPassword(password)) {
        error = "OTA-Passwort: 8–64 sichtbare ASCII-Zeichen ohne Leerzeichen."; return false;
    }
    Control control{}; control.enable = enable;
    if (enable) memcpy(control.password, password, strlen(password));
    pending.store(true);
    const bool ok = controls && xQueueSend(controls, &control, 0) == pdTRUE;
    memset(control.password, 0, sizeof(control.password));
    if (!ok) { pending.store(false); error = "OTA-Steuerung ist beschäftigt."; }
    return ok;
}

void appOtaDescribe(JsonObject state) {
    JsonObject ota = state.createNestedObject("ota");
    ota["active"] = enabled.load(); ota["busy"] = busy.load();
    ota["pending"] = pending.load(); ota["seconds"] = seconds.load();
    ota["progress"] = progress.load(); ota["error"] = errorText();
}

void appOtaEnd() {
    if (service) { service->end(); service.reset(); }
    window.end(); enabled.store(false); seconds.store(0);
}

void appOtaLoop(WebSocketsServer &socket) {
    if (completed) {
        if (int32_t(millis() - rebootAt) >= 0) ESP.restart();
        return;
    }
    Control control{};
    if (controls && xQueueReceive(controls, &control, 0) == pdTRUE) {
        appOtaEnd(); failure.store(0); progress.store(0);
        if (control.enable && esp_ota_get_next_update_partition(nullptr)) {
            service.reset(new ArduinoOTAClass());
            service->setHostname("kyber-saber").setPassword(control.password);
            service->setMdnsEnabled(false).setRebootOnSuccess(false);
            service->setTimeout(10000);
            service->onStart([&socket]() {
                busy.store(true); failure.store(0); progress.store(0);
                if (service->getCommand() != U_FLASH) {
                    // ArduinoOTA calls onStart after Update.begin, before the first write.
                    Update.abort(); failure.store(6);
                }
                publish(socket);
            });
            service->onProgress([&socket](unsigned received, unsigned total) {
                progress.store(total ? uint64_t(received) * 100 / total : 0);
                if (uint32_t(millis() - lastStatus) >= 200) {
                    publish(socket);
                    socket.loop(); // Keep the WebSocket alive during ArduinoOTA's transfer loop.
                }
            });
            service->onError([&socket](ota_error_t error) {
                if (failure.load() != 6) failure.store(unsigned(error) + 1);
                busy.store(false);
                publish(socket);
            });
            service->onEnd([&socket]() {
                progress.store(100); completed = true; rebootAt = millis() + 1500;
                // Keep busy true until reboot: Core 1 must not resume SD/config writes.
                publish(socket);
            });
            service->begin(); window.begin(millis()); enabled.store(true);
        } else if (control.enable) failure.store(7);
        memset(control.password, 0, sizeof(control.password));
        pending.store(false);
        seconds.store((window.remaining(millis()) + 999) / 1000);
        publish(socket);
    }
    if (enabled.load() && !busy.load() && !window.remaining(millis())) { appOtaEnd(); publish(socket); }
    if (enabled.load()) service->handle();
    seconds.store((window.remaining(millis()) + 999) / 1000);
    if (enabled.load() && uint32_t(millis() - lastStatus) >= 1000) publish(socket);
}
