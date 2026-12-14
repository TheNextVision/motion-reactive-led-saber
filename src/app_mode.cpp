#include "app_mode.h"
#include "runtime_diagnostics.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_netif_sta_list.h>
#include <atomic>
#include <cmath>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "app_profiles.h"
#include "app_ota.h"
#include "app_session.h"
#include "audio.h"
#include "battery.h"
#include "battery_level.h"
#include "blade_control.h"
#include "button_actions.h"
#include "config.h"
#include "error.h"
#include "sdcard.h"
#include "generated/app_page.h"
#include "generated/app_icons.h"
#include "generated/app_media.h"

#if !__has_include("secrets.h")
#error "Missing include/secrets.h. Run: python tools/install_secrets.py (see docs/configuration.md)."
#endif
#include "secrets.h"

namespace {
constexpr size_t MAX_REQUEST_BYTES = 1024;
constexpr uint8_t BROADCAST = 255;
struct Request { uint8_t client; bool connected; char json[MAX_REQUEST_BYTES + 1]; };
struct Response { uint8_t client; char *json; bool snapshot; };
QueueHandle_t requests = nullptr, responses = nullptr;
std::atomic<bool> stopNetwork{false}, networkStopped{true}, networkFailed{false}, networkReady{false};
bool active = false, closing = false;
uint32_t closeAt = 0, lastStatus = 0, lastExit = 0;
bool hasExited = false;
AppSession session;
bool batteryValid = false, batteryLive = false;
float batteryRawVoltage = 0;
uint8_t batteryPercent = 0;
uint32_t batterySampleAt = 0;
char ssid[24];

bool enqueueResponse(uint8_t client, const String &json, bool snapshot = false) {
    char *copy = static_cast<char *>(malloc(json.length() + 1));
    if (!copy) return false;
    memcpy(copy, json.c_str(), json.length() + 1);
    Response response{client, copy, snapshot};
    if (xQueueSend(responses, &response, 0) != pdTRUE) { free(copy); return false; }
    return true;
}

void publishStatus() {
    StaticJsonDocument<256> doc;
    doc["type"] = "session";
    const uint32_t left = session.remaining(millis());
    if (left != AppSession::UNLIMITED) doc["secondsRemaining"] = (left + 999) / 1000;
    doc["closing"] = closing;
    String json; serializeJson(doc, json);
    enqueueResponse(BROADCAST, json, true);
}

void publishState(uint8_t client = BROADCAST) {
    DynamicJsonDocument doc(appProfilesJsonCapacity() + 1024);
    JsonObject state = doc.to<JsonObject>();
    state["type"] = "state";
    state["ssid"] = ssid;
    const uint32_t left = session.remaining(millis());
    if (left != AppSession::UNLIMITED) state["secondsRemaining"] = (left + 999) / 1000;
    state["batteryAvailable"] = batteryValid;
    if (std::isfinite(batteryRawVoltage)) state["batteryVoltage"] = batteryRawVoltage;
    state["batteryLive"] = batteryLive;
    if (batteryValid) {
        state["batteryPercent"] = batteryPercent;
        state["batteryLive"] = batteryLive; // false = snapshot taken before Wi-Fi started.
    }
    appProfilesDescribe(state);
    runtimeDiagnosticsDescribe(state);
    appOtaDescribe(state);
    if (doc.overflowed()) return;
    String json; serializeJson(doc, json);
    enqueueResponse(client, json, true);
}

void result(uint8_t client, uint32_t id, bool ok, const String &error) {
    StaticJsonDocument<512> doc;
    doc["type"] = "result"; doc["id"] = id; doc["ok"] = ok;
    if (!ok) doc["error"] = error;
    String json; serializeJson(doc, json);
    enqueueResponse(client, json);
}

void sendResponses(WebSocketsServer &socket) {
    Response response;
    while (xQueueReceive(responses, &response, 0) == pdTRUE) {
        if (appOtaBusy() && response.snapshot) { free(response.json); continue; }
        if (response.client == BROADCAST) socket.broadcastTXT(response.json);
        else socket.sendTXT(response.client, response.json);
        free(response.json);
    }
}

void stopWifi() {
    WiFi.softAPdisconnect(true);
    while (!WiFi.mode(WIFI_OFF)) {
        Serial.println("[App] WLAN-Abschaltung wird erneut versucht.");
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// Only this task uses WiFi/WebServer/WebSockets. It never opens SD files or calls
// saber functions. Fixed-size requests cross to the main loop; responses return
// as owned allocations and are freed here after transmission.
void runNetwork() {
    WiFi.persistent(false);
    if (!WiFi.mode(WIFI_AP) || !WiFi.softAP(ssid, SABER_AP_PASSWORD, 1, false, 2)) {
        networkFailed.store(true);
        stopWifi();
        return;
    }
    if (!WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0))) {
        networkFailed.store(true); stopWifi(); return;
    }
    WebServer http(80);
    WebSocketsServer socket(81);
    bool signalClients[WEBSOCKETS_SERVER_CLIENT_MAX] = {};
    float signalAverage[WEBSOCKETS_SERVER_CLIENT_MAX] = {};
    uint32_t lastSignal = millis() - 2000;

    const char *requiredHeaders[] = {"Origin"};
    socket.onValidateHttpHeader([](String name, String value) {
        return !name.equalsIgnoreCase("Origin") || value == "http://192.168.4.1";
    }, requiredHeaders, 1);
    http.on("/", HTTP_GET, [&]() {
        http.sendHeader("Content-Encoding", "gzip");
        http.sendHeader("Cache-Control", "no-store");
        http.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char *>(APP_PAGE_GZIP), sizeof(APP_PAGE_GZIP));
    });
    const auto touchIcon = [&]() {
        http.send_P(200, "image/png", reinterpret_cast<const char *>(APP_TOUCH_ICON), sizeof(APP_TOUCH_ICON));
    };
    http.on("/apple-touch-icon.png", HTTP_GET, touchIcon);
    http.on("/apple-touch-icon-precomposed.png", HTTP_GET, touchIcon);
    http.on("/icons/icon-192.png", HTTP_GET, [&]() {
        http.send_P(200, "image/png", reinterpret_cast<const char *>(APP_ICON_192), sizeof(APP_ICON_192));
    });
    http.on("/favicon.png", HTTP_GET, [&]() {
        http.send_P(200, "image/png", reinterpret_cast<const char *>(APP_FAVICON), sizeof(APP_FAVICON));
    });
    http.on("/manifest.webmanifest", HTTP_GET, [&]() { http.send_P(200, "application/manifest+json", APP_MANIFEST); });
    http.on("/images/saber-hilt.webp", HTTP_GET, [&]() {
        http.send_P(200, "image/webp", reinterpret_cast<const char *>(APP_HILT_WEBP), sizeof(APP_HILT_WEBP));
    });
    http.onNotFound([&]() { http.sendHeader("Location", "/"); http.send(302, "text/plain", ""); });
    socket.onEvent([&](uint8_t client, WStype_t type, uint8_t *payload, size_t length) {
        if (client < WEBSOCKETS_SERVER_CLIENT_MAX) {
            if (type == WStype_CONNECTED || type == WStype_DISCONNECTED) {
                signalClients[client] = type == WStype_CONNECTED;
                signalAverage[client] = 0;
                if (type == WStype_CONNECTED) lastSignal = millis() - 2000;
            }
        }
        if (type != WStype_CONNECTED && type != WStype_TEXT) return;
        if (length > MAX_REQUEST_BYTES && type == WStype_TEXT) {
            socket.sendTXT(client, "{\"type\":\"error\",\"error\":\"Nachricht zu groß.\"}"); return;
        }
        Request request{};
        request.client = client;
        request.connected = type == WStype_CONNECTED;
        if (!request.connected) memcpy(request.json, payload, length);
        if (xQueueSend(requests, &request, 0) != pdTRUE)
            socket.sendTXT(client, "{\"type\":\"error\",\"error\":\"Gerät beschäftigt. Bitte erneut versuchen.\"}");
    });
    http.begin(); socket.begin();
    socket.enableHeartbeat(15000, 3000, 2);
    runtimeDiagnosticsMark(30, true);
    networkReady.store(true);
    Serial.printf("[App] Bereit; freier Heap: %u Bytes\n", ESP.getFreeHeap());
    while (!stopNetwork.load() || appOtaBusy()) {
        socket.loop();
        http.handleClient();
        sendResponses(socket);
        // Read AP station RSSI on the network core only. Match the browser's IP
        // to its station MAC, so two phones never receive each other's strength.
        if (!appOtaBusy() && uint32_t(millis() - lastSignal) >= 2000) {
            lastSignal = millis();
            wifi_sta_list_t stations{};
            esp_netif_sta_list_t addresses{};
            const bool available = esp_wifi_ap_get_sta_list(&stations) == ESP_OK &&
                esp_netif_get_sta_list(&stations, &addresses) == ESP_OK;
            for (uint8_t client = 0; client < WEBSOCKETS_SERVER_CLIENT_MAX; ++client) {
                if (!signalClients[client]) continue;
                int rssi = 0;
                if (available) for (int i = 0; i < addresses.num; ++i) {
                    if (IPAddress(addresses.sta[i].ip.addr) != socket.remoteIP(client)) continue;
                    for (int j = 0; j < stations.num; ++j)
                        if (!memcmp(addresses.sta[i].mac, stations.sta[j].mac, 6)) rssi = stations.sta[j].rssi;
                }
                StaticJsonDocument<128> signal;
                signal["type"] = "signal";
                if (rssi < 0 && rssi >= -127) {
                    float &average = signalAverage[client];
                    average = average == 0 ? rssi : average + .3f * (rssi - average);
                    signal["rssi"] = int(roundf(average));
                } else { signalAverage[client] = 0; signal["rssi"] = nullptr; }
                String json; serializeJson(signal, json); socket.sendTXT(client, json);
            }
        }
        if (!stopNetwork.load() || appOtaBusy()) appOtaLoop(socket);
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    sendResponses(socket);
    runtimeDiagnosticsMark(31, true);
    appOtaEnd();
    socket.close(); http.stop();
    runtimeDiagnosticsMark(32, true);
    stopWifi();
    runtimeDiagnosticsMark(33, true);
    Serial.printf("[App] Netzwerk-Stackreserve: %u Bytes\n", uxTaskGetStackHighWaterMark(nullptr));
}

void networkTask(void *) {
    runNetwork(); // Destroy network objects before telling Core 1 it may resume.
    runtimeDiagnosticsMark(34, true);
    networkReady.store(false);
    networkStopped.store(true);
    vTaskDelete(nullptr);
}

void freeQueues() {
    appOtaRelease();
    if (responses) {
        Response response;
        while (xQueueReceive(responses, &response, 0) == pdTRUE) free(response.json);
        vQueueDelete(responses); responses = nullptr;
    }
    if (requests) { vQueueDelete(requests); requests = nullptr; }
}

void beginClosing() {
    if (closing) return;
    runtimeDiagnosticsMark(20);
    closing = true;
    closeAt = millis() + 600; // Deliver the save result before dropping the connection.
    enqueueResponse(BROADCAST, "{\"type\":\"closing\"}");
}
} // namespace

void appModeSetup() {
    snprintf(ssid, sizeof(ssid), "%s-%06lx", SABER_AP_SSID, static_cast<unsigned long>(ESP.getEfuseMac() & 0xffffff));
}

bool appModeActive() { return active; }
bool appModeBlocksGestures() { return active || (hasExited && uint32_t(millis() - lastExit) < 1000); }

bool appModeStart() {
    if (active || saberActive || getBladeState() != BLADE_OFF) return false;
    // GPIO13 belongs to ADC2, which the Wi-Fi driver owns while the access point
    // is running. Sample once here, while the radio is still off, and report the
    // value as a snapshot instead of pretending it is a live measurement.
    const float batteryVoltage = getBatteryVoltage();
    batteryRawVoltage = batteryVoltage;
    batteryValid = batteryVoltage >= 2.8f && batteryVoltage <= 4.5f;
    batteryPercent = batteryValid ? batteryPercentFromVoltage(batteryVoltage) : 0;
    batteryLive = false;
    batterySampleAt = millis();
    requests = xQueueCreate(4, sizeof(Request));
    responses = xQueueCreate(6, sizeof(Response));
    if (!requests || !responses || !appOtaSetup()) { freeQueues(); return false; }
    // Stop playback using the existing channel flags. The original mixer keeps
    // pumping silence and retains ownership of every file and I2S buffer.
    for (auto &channel : wav) channel.playing = false;
    if (!appProfilesRefresh()) { freeQueues(); return false; }
    runtimeDiagnosticsMark(10);
    session.begin(millis()); lastStatus = millis(); closing = false;
    stopNetwork.store(false); networkStopped.store(false); networkFailed.store(false);
    networkReady.store(false);
    active = true;
    if (xTaskCreatePinnedToCore(networkTask, "Saber App", 8192, nullptr, 1, nullptr, 0) != pdPASS) {
        active = false; networkStopped.store(true); freeQueues(); return false;
    }
    Serial.printf("[App] WLAN %s, http://192.168.4.1\n", ssid);
    return true;
}

void appModeRequestStop() { if (active && !appOtaBusy()) beginClosing(); }

void appModeLoop() {
    if (!active) return;
    const bool networkUp = networkReady.load() && !networkStopped.load();
    wledSetWifiStatus(networkUp);
    const uint32_t now = millis();
    // An associated device holds the session open; only an empty access point
    // counts down. This is the AP's station list, not just open WebSockets, so
    // a phone that keeps the WLAN association does not lose the session.
    session.setClientConnected(networkUp && WiFi.softAPgetStationNum() > 0, now);
    // OTA owns flash while transferring. Armed OTA also locks SD edits, and its
    // five-minute window must outlast a phone that dropped off the network.
    if (appOtaActive()) session.extendGrace(now);
    if (appOtaBusy()) { digitalWrite(BtnLED_PIN, (now / 100) % 2); return; }
    // Only ADC1 stays readable while Wi-Fi is active. With the stock ADC2 pin the
    // value sampled at session start remains the best available measurement.
    if (BATTERY_ADC_IS_ADC1 && uint32_t(now - batterySampleAt) >= 5000) {
        const float batteryVoltage = getBatteryVoltage();
        batteryRawVoltage = batteryVoltage;
        if (batteryVoltage >= 2.8f && batteryVoltage <= 4.5f) {
            batteryValid = true;
            batteryPercent = batteryPercentFromVoltage(batteryVoltage);
            batteryLive = true;
        }
        batterySampleAt = now;
    }
    if (!closing && session.remaining(now) == 0) beginClosing();
    if (closing && int32_t(now - closeAt) >= 0) stopNetwork.store(true);
    if (networkStopped.load()) {
        runtimeDiagnosticsMark(21);
        freeQueues();
        runtimeDiagnosticsMark(22);
        appProfilesDiscard(); // Restore the most recent explicit save (or entry state).
        // Wi-Fi is fully stopped before this path can perform the legacy ADC2
        // battery check or rebuild WAV paths. The blade is still BLADE_OFF.
        runtimeDiagnosticsMark(23);
        setCurrentFont(appProfilesSelectedFont());
        for (size_t i = 0; i < NUM_WAVS; ++i)
            if (i != WAV_SPECIAL) wav[i].playing = false; // Keep standby silent; allow the font announcement.
        runtimeDiagnosticsMark(24);
        saveCurrentFontToEEPROM();
        runtimeDiagnosticsMark(25);
        active = false; hasExited = true; lastExit = now;
        digitalWrite(BtnLED_PIN, HIGH);
        Serial.println(networkFailed.load() ? "[App] WLAN-Start fehlgeschlagen." : "[App] WLAN beendet.");
        return;
    }
    digitalWrite(BtnLED_PIN, (now / 350) % 2);
    Request request{};
    if (!closing && xQueueReceive(requests, &request, 0) == pdTRUE) {
        if (request.connected) { publishState(request.client); return; }
        StaticJsonDocument<2048> doc;
        const auto parseError = deserializeJson(doc, request.json);
        const uint32_t id = doc["id"] | 0u;
        if (parseError || !doc["action"].is<const char *>()) {
            result(request.client, id, false, "Ungültige Nachricht."); return;
        }
        const char *action = doc["action"];
        if (!strcmp(action, "getState")) { publishState(request.client); result(request.client, id, true, ""); return; }
        String error;
        bool ok;
        if (!strcmp(action, "otaEnable")) {
            if (appProfilesDirty()) { ok = false; error = "Bitte Änderungen vor OTA speichern."; }
            else ok = appOtaRequest(true, doc["password"] | "", error);
        }
        else if (!strcmp(action, "otaDisable")) ok = appOtaRequest(false, "", error);
        else if (appOtaActive() && strcmp(action, "close")) {
            ok = false; error = "Einstellungen sind gesperrt, solange OTA aktiv ist.";
        }
        else if (!strcmp(action, "save")) ok = appProfilesSave(error);
        else if (!strcmp(action, "close")) {
            ok = !(doc["save"] | false) || !appProfilesDirty() || appProfilesSave(error);
        } else ok = appProfilesCommand(action, doc.as<JsonObjectConst>(), error);
        result(request.client, id, ok, error);
        if (ok) {
            // Commands come from an associated device, so they never need to
            // extend a timer; only an empty access point has one.
            if (!strcmp(action, "close")) beginClosing();
            else publishState();
        }
    }
    if (networkReady.load() && uint32_t(now - lastStatus) >= 1000) { lastStatus = now; publishStatus(); }
}
