#include <cassert>
#include <iostream>
#include "SD.h"
#include "app_profiles.h"
#include "app_session.h"
#include "app_ota_policy.h"
#include "battery_level.h"
#include "sdcard.h"

TestSD SD;
std::vector<String> fontNames{"Ahsoka", "Dark", "Jedi"};
const char *DEFAULT_PATH = "/lightsaber";
uint8_t scanFonts(const char *) { return fontNames.size(); }

DynamicJsonDocument describe() {
    DynamicJsonDocument doc(appProfilesJsonCapacity());
    appProfilesDescribe(doc.to<JsonObject>());
    return doc;
}

bool command(const char *action, const char *json) {
    DynamicJsonDocument doc(2048);
    assert(!deserializeJson(doc, json));
    String error;
    const bool ok = appProfilesCommand(action, doc.as<JsonObjectConst>(), error);
    assert(ok == error.empty());
    return ok;
}

void update(const char *name, const char *color, float volume = .42f) {
    auto state = describe();
    DynamicJsonDocument request(2048);
    request["profile"].set(state["profiles"][0]);
    request["profile"]["name"] = name;
    request["profile"]["color"] = color;
    request["profile"]["volume"] = volume;
    String error;
    assert(appProfilesCommand("updateProfile", request.as<JsonObjectConst>(), error));
}

int main() {
    AppOtaWindow ota;
    assert(AppOtaWindow::validPassword("test-password-123"));
    assert(!AppOtaWindow::validPassword("short"));
    assert(!AppOtaWindow::validPassword("has space"));
    assert(!AppOtaWindow::validPassword(std::string(65, 'x').c_str()));
    ota.begin(UINT32_MAX - 100);
    assert(ota.remaining(99) == 299800);
    assert(ota.remaining(299899) == 0);
    ota.end(); assert(ota.remaining(1) == 0);
    assert(batteryPercentFromVoltage(0) == 0);
    assert(batteryPercentFromVoltage(3.2f) == 0);
    assert(batteryPercentFromVoltage(3.3f) == 0);
    assert(batteryPercentFromVoltage(3.75f) == 50);
    assert(batteryPercentFromVoltage(4.2f) == 100);
    assert(batteryPercentFromVoltage(4.4f) == 100); // Clamp a floating reading.
    AppSession clock;
    clock.begin(100);
    assert(clock.remaining(100) == 180000);
    assert(clock.remaining(180099) == 1);
    assert(clock.remaining(180100) == 0); // No device joined within the grace period.
    clock.begin(100);
    clock.extendGrace(100000);
    assert(clock.remaining(100000) == 180000); // OTA can move the grace window.
    clock.begin(100);
    clock.setClientConnected(true, 100000);
    assert(clock.remaining(600100) == AppSession::UNLIMITED); // A connected device has no time limit.
    clock.setClientConnected(false, 600100);
    assert(clock.remaining(600100) == 180000); // Disconnect starts a fresh grace period.
    assert(clock.remaining(780099) == 1);
    assert(clock.remaining(780100) == 0);
    clock.setClientConnected(true, 700000); // Reconnecting keeps the session open again.
    assert(clock.remaining(900000) == AppSession::UNLIMITED);
    clock.setClientConnected(false, UINT32_MAX - 100);
    assert(clock.remaining(99) == 179800);
    assert(clock.remaining(179899) == 0); // Grace timeout across millis() rollover.

    const std::string original = R"({"profile_name":"Ahsoka","blade":{"color":{"r":1,"g":2,"b":3}},"sound":{"global_volume":0.3,"special_volume":0.8},"motion":{"twist_threshold":1000}})";
    for (const auto &font : fontNames) SD.put("/lightsaber/" + font + "/config.json", original);
    appProfilesBegin();
    assert(SD.writes == 0); // Merely booting never writes a card.
    auto initial = describe();
    assert(initial["profiles"].size() == 3);
    const std::string firstId = initial["profiles"][0]["id"].as<std::string>();
    assert(!command("reorderFonts", R"({"fontOrder":["Ahsoka","Ahsoka","Jedi"]})"));
    assert(command("reorderFonts", R"({"fontOrder":["Jedi","Ahsoka","Dark"]})"));
    assert(appProfilesAdjacentFont(0, -1) == 2);
    assert(appProfilesAdjacentFont(2, 1) == 0);
    assert(fontNames[0] == "Ahsoka"); // Legacy EEPROM indices keep their meaning.

    update("Jade", "#65d9b0");
    String error;
    assert(appProfilesSave(error));
    const auto firstSave = SD.get("/saber-app.json");
    assert(SD.get("/lightsaber/Ahsoka/config.json") == original);
    update("Unsaved", "#ff0000");
    const auto writesBeforeDiscard = SD.writes;
    assert(command("discardChanges", "{}"));
    assert(!appProfilesDirty());
    assert(SD.writes == writesBeforeDiscard);
    SaberConfig config{};
    config.timing.startup_time = 987;
    config.sound.special_volume = .8f;
    appProfilesApply("Ahsoka", config);
    assert(config.profile_name == "Jade" && config.blade.color.g == 217);
    assert(config.timing.startup_time == 987 && config.sound.special_volume == .8f);

    auto brightnessState = describe();
    DynamicJsonDocument brightnessRequest(2048);
    brightnessRequest["profile"].set(brightnessState["profiles"][0]);
    brightnessRequest["profile"]["brightness"] = 128;
    assert(appProfilesCommand("updateProfile", brightnessRequest.as<JsonObjectConst>(), error));
    appProfilesApply("Ahsoka", config);
    assert(config.blade.color.g == 109 && config.blade.brightness == 128);
    brightnessRequest["profile"]["brightness"] = -1;
    assert(!appProfilesCommand("updateProfile", brightnessRequest.as<JsonObjectConst>(), error));
    appProfilesDiscard();

    update("Must not survive", "#0000ff");
    SD.failWrites = true;
    assert(!appProfilesSave(error));
    assert(SD.get("/saber-app.json") == firstSave);
    SD.failWrites = false;
    SD.failInstall = true;
    assert(!appProfilesSave(error));
    assert(SD.get("/saber-app.json") == firstSave); // Rename failure rolls back.
    assert(!appProfilesSave(error));
    assert(SD.get("/saber-app.json") == firstSave); // Repeated retries keep the good copy.
    SD.failInstall = false;
    appProfilesDiscard();

    const std::string create = "{\"sourceId\":\"" + firstId + "\"}";
    assert(command("createProfile", create.c_str()));
    assert(describe()["profiles"].size() == 4);
    assert(appProfilesSave(error));
    assert(SD.get("/saber-app.bak") == firstSave);
    appProfilesBegin();
    assert(describe()["profiles"].size() == 4); // Round trip, custom profile and order.
    assert(appProfilesSelectedFont() == 0);

    SD.put("/saber-app.json", "{corrupt");
    appProfilesBegin();
    assert(describe()["profiles"].size() == 3); // Restore the previous good backup.
    SD.failInstall = true;
    assert(!appProfilesSave(error));
    SD.failInstall = false;
    appProfilesBegin();
    assert(describe()["profiles"][0]["name"] == "Jade"); // Backup survived failed recovery save.
    assert(appProfilesSave(error));

    auto state = describe();
    DynamicJsonDocument invalid(2048);
    invalid["profile"].set(state["profiles"][0]);
    invalid["profile"]["volume"] = 2.0;
    assert(!appProfilesCommand("updateProfile", invalid.as<JsonObjectConst>(), error));
    assert(describe()["profiles"][0]["volume"].as<float>() == .42f);
    assert(!command("deleteProfile", ("{\"profileId\":\"" + firstId + "\"}").c_str()));
    // New profiles are independent of a source; all fields are validated atomically.
    assert(!command("createProfile", R"({"profile":{"name":"Fresh","font":"Missing","color":"#159cff","volume":0.3,"effect":0}})"));
    assert(command("createProfile", R"({"profile":{"name":"Fresh","font":"Jedi","color":"#159cff","volume":0.3,"effect":2,"brightness":128}})"));
    auto fresh = describe();
    const String freshId = fresh["selected"].as<String>();
    DynamicJsonDocument edit(2048);
    edit["profile"].set(fresh["profiles"][fresh["profiles"].size()-1]);
    edit["profile"]["font"] = "Dark";
    assert(appProfilesCommand("updateProfile", edit.as<JsonObjectConst>(), error));
    assert(appProfilesSelectedFont() == 1);
    edit["profile"]["font"] = "Missing";
    edit["profile"]["name"] = "Must not apply";
    assert(!appProfilesCommand("updateProfile", edit.as<JsonObjectConst>(), error));
    assert(appProfilesSelectedFont() == 1);
    assert(describe()["profiles"][3]["name"] == "Fresh");
    edit["profile"].set(describe()["profiles"][0]);
    edit["profile"]["font"] = "Jedi";
    assert(!appProfilesCommand("updateProfile", edit.as<JsonObjectConst>(), error));
    assert(appProfilesSave(error));
    appProfilesBegin();
    assert(appProfilesSelectedFont() == 1); // Font reassignment persists across restart.
    assert(command("deleteProfile", ("{\"profileId\":\"" + freshId + "\"}").c_str()));
    for (int i = 3; i < 35; ++i) assert(command("createProfile", create.c_str()));
    assert(!command("createProfile", create.c_str()));
    assert(appProfilesSave(error)); // Maximum-sized manifest fits the real JSON pool.
    appProfilesBegin();
    assert(describe()["profiles"].size() == 35);
    // Every directory gets a base profile, including catalogs larger than 32.
    for (unsigned i = 0; i < 40; ++i) fontNames.push_back("Extra_" + std::to_string(i));
    assert(appProfilesRefresh());
    assert(describe()["fontOrder"].size() == 43);
    assert(describe()["profiles"].size() == 75);
    // Persisting must retain every base profile and custom variant after a restart.
    appProfilesBegin();
    assert(describe()["profiles"].size() == 75);
    assert(appProfilesSave(error));
    appProfilesBegin();
    assert(describe()["profiles"].size() == 75);
    std::cout << "App tests passed: timeouts, rollover, profiles, validation, ordering, save failures, rollback, recovery, capacity.\n";
}
