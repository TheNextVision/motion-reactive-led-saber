#include "app_profiles.h"

#include <SD.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "sdcard.h"

namespace {
size_t profileLimit() { return fontNames.size() + 32; } // Every SD font plus 32 custom variants.
constexpr const char *STORE = "/saber-app.json";
constexpr const char *TEMP = "/saber-app.tmp";
constexpr const char *BACKUP = "/saber-app.bak";

struct Profile {
    String id, name, font;
    uint8_t r, g, b, effect, brightness;
    float volume;
    bool builtin;
};

struct PulseSettings { String font; uint16_t values[7]; };
std::vector<PulseSettings> pulseSettings;
const char *pulseKeys[] = {"pulse_min_brightness", "pulse_max_brightness", "pulse_interval", "pulse_mu", "pulse_mu_max_variation", "pulse_sigma", "pulse_sigma_max_variation"};
const uint16_t pulseDefaults[] = {100, 255, 10, 500, 200, 150, 50};
std::vector<Profile> profiles, savedProfiles;
std::vector<String> order, savedOrder;
String selected, savedSelected;
bool ready = false;
bool dirty = false;
bool primaryValid = false;
bool backupValid = false;

int fontIndex(const String &font) {
    for (size_t i = 0; i < fontNames.size(); ++i)
        if (fontNames[i] == font) return static_cast<int>(i);
    return -1;
}

Profile *findProfile(const String &id) {
    for (auto &profile : profiles) if (profile.id == id) return &profile;
    return nullptr;
}

String builtinId(const String &font) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < font.length(); ++i) hash = (hash ^ uint8_t(font[i])) * 16777619u;
    char id[12];
    snprintf(id, sizeof(id), "f-%08lx", static_cast<unsigned long>(hash));
    return String(id);
}

String shortName(const String &name, size_t limit) {
    if (name.length() <= limit) return name;
    size_t end = limit;
    while (end > 0 && (uint8_t(name[end]) & 0xc0) == 0x80) --end;
    return name.substring(0, end);
}

Profile defaultProfile(const String &font) {
    Profile profile{builtinId(font), font, font, 85, 85, 85, 0, 255, 0.3f, true};
    // Read only the app's editable fields; never rewrite a font's original config.
    StaticJsonDocument<768> filter;
    for (const auto *key : pulseKeys) filter["blade"][key] = true;
    filter["profile_name"] = true;
    filter["blade"]["color"] = true;
    filter["sound"]["global_volume"] = true;
    filter["effects"]["idle_effect"] = true;
    StaticJsonDocument<1024> doc;
    File file = SD.open(String(DEFAULT_PATH) + "/" + font + "/config.json", FILE_READ);
    if (file && !deserializeJson(doc, file, DeserializationOption::Filter(filter))) {
        profile.name = shortName(String(doc["profile_name"] | font.c_str()), 40);
        profile.r = doc["blade"]["color"]["r"] | 85;
        profile.g = doc["blade"]["color"]["g"] | 85;
        profile.b = doc["blade"]["color"]["b"] | 85;
        profile.volume = doc["sound"]["global_volume"] | 0.3f;
        profile.effect = doc["effects"]["idle_effect"] | 0;
    }
    PulseSettings pulse{font, {}};
    for (size_t i = 0; i < 7; ++i) pulse.values[i] = doc["blade"][pulseKeys[i]] | pulseDefaults[i];
    pulseSettings.push_back(pulse);
    if (file) file.close();
    if (!std::isfinite(profile.volume) || profile.volume < 0 || profile.volume > 1) profile.volume = 0.3f;
    if (profile.effect > 4) profile.effect = 0;
    return profile;
}

void describeProfile(JsonObject object, const Profile &profile) {
    object["id"] = profile.id;
    object["name"] = profile.name;
    object["font"] = profile.font;
    char color[8];
    snprintf(color, sizeof(color), "#%02x%02x%02x", profile.r, profile.g, profile.b);
    object["color"] = color;
    object["volume"] = profile.volume;
    object["effect"] = profile.effect;
    object["brightness"] = profile.brightness;
    object["builtin"] = profile.builtin;
}

bool readFields(JsonObjectConst object, Profile &profile, String &error) {
    if (!object["name"].is<const char *>() || !object["color"].is<const char *>() ||
        !object["volume"].is<float>() || !object["effect"].is<unsigned int>()) {
        error = "Ungültige Profilwerte."; return false;
    }
    String name = object["name"].as<String>();
    name.trim();
    const String color = object["color"].as<String>();
    const float volume = object["volume"].as<float>();
    const unsigned effect = object["effect"].as<unsigned>();
    const unsigned brightness = object["brightness"] | 255u;
    if ((object.containsKey("brightness") && !object["brightness"].is<unsigned>()) || brightness > 255) {
        error = "Ungültige Helligkeit."; return false;
    }
    if (name.isEmpty() || name.length() > 40 || color.length() != 7 || color[0] != '#' ||
        !std::isfinite(volume) || volume < 0 || volume > 1 || effect > 4) {
        error = "Name, Farbe, Lautstärke oder Effekt außerhalb des gültigen Bereichs."; return false;
    }
    const String font = object.containsKey("font") ? String(object["font"] | "") : profile.font;
    if (fontIndex(font) < 0) { error = "Soundfont nicht auf der SD-Karte gefunden."; return false; }
    if (profile.builtin && font != profile.font) {
        error = "Für einen anderen Soundfont bitte ein eigenes Profil erstellen oder duplizieren."; return false;
    }
    for (size_t i = 0; i < name.length(); ++i)
        if (uint8_t(name[i]) < 32) { error = "Der Name enthält Steuerzeichen."; return false; }
    uint32_t rgb = 0;
    for (size_t i = 1; i < 7; ++i) {
        const char c = color[i];
        const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (digit < 0) { error = "Ungültige Farbe."; return false; }
        rgb = (rgb << 4) | digit;
    }
    profile.name = name;
    profile.font = font;
    profile.r = rgb >> 16; profile.g = rgb >> 8; profile.b = rgb;
    profile.volume = volume; profile.effect = effect;
    profile.brightness = brightness;
    return true;
}

bool readStore(const char *path) {
    File file = SD.open(path, FILE_READ);
    if (!file || file.size() > appProfilesJsonCapacity()) return false;
    DynamicJsonDocument doc(appProfilesJsonCapacity());
    const auto result = deserializeJson(doc, file);
    file.close();
    if (result || doc["version"] != 1 || !doc["profiles"].is<JsonArray>() ||
        !doc["fontOrder"].is<JsonArray>() || !doc["selected"].is<const char *>()) return false;

    std::vector<Profile> loaded;
    size_t customCount = 0;
    for (JsonObjectConst item : doc["profiles"].as<JsonArrayConst>()) {
        const String font = item["font"] | "";
        if (fontIndex(font) < 0) continue; // Removed SD fonts do not break the other profiles.
        const String id = item["id"] | "";
        if (id.isEmpty() || id.length() > 20) return false;
        for (const auto &existing : loaded) if (existing.id == id) return false;
        Profile profile{id, "", font, 0, 0, 0, 0, 255, 0, id == builtinId(font)};
        String error;
        if (!readFields(item, profile, error)) return false;
        if (!profile.builtin && ++customCount > profileLimit() - fontNames.size()) continue;
        loaded.push_back(profile);
    }
    // Keep a base profile for every font, including fonts added since the last save.
    for (const auto &base : profiles) {
        bool found = false;
        for (const auto &item : loaded) if (item.id == base.id) found = true;
        if (!found) loaded.push_back(base);
    }
    std::vector<String> loadedOrder;
    for (JsonVariantConst value : doc["fontOrder"].as<JsonArrayConst>()) {
        if (!value.is<const char *>()) return false;
        const String font = value.as<String>();
        if (fontIndex(font) >= 0 && std::find(loadedOrder.begin(), loadedOrder.end(), font) == loadedOrder.end()) loadedOrder.push_back(font);
    }
    for (const auto &font : fontNames)
        if (std::find(loadedOrder.begin(), loadedOrder.end(), font) == loadedOrder.end()) loadedOrder.push_back(font);
    profiles = std::move(loaded);
    order = std::move(loadedOrder);
    selected = doc["selected"].as<String>();
    if (!findProfile(selected)) selected = profiles.empty() ? "" : profiles.front().id;
    return true;
}
} // namespace

void appProfilesBegin() {
    profiles.clear(); pulseSettings.clear(); order = fontNames;
    for (const auto &font : fontNames) {
        profiles.push_back(defaultProfile(font));
    }
    selected = profiles.empty() ? "" : profiles.front().id;
    primaryValid = readStore(STORE);
    backupValid = !primaryValid && readStore(BACKUP);
    ready = true;
    appProfilesCheckpoint();
}

size_t appProfilesJsonCapacity() {
    const size_t count = profileLimit();
    return std::max(size_t(16384), JSON_OBJECT_SIZE(12) + JSON_ARRAY_SIZE(count) +
        count * (JSON_OBJECT_SIZE(10) + 160) + JSON_ARRAY_SIZE(fontNames.size()) + fontNames.size() * (JSON_OBJECT_SIZE(1) + JSON_ARRAY_SIZE(7) + 100) + 1024);
}

bool appProfilesDirty() { return dirty; }

bool appProfilesRefresh() {
    const auto previousFonts = fontNames;
    scanFonts(DEFAULT_PATH);
    if (fontNames.empty() || fontNames.size() > 255) { fontNames = previousFonts; return false; }
    profiles.erase(std::remove_if(profiles.begin(), profiles.end(), [](const Profile &p) {
        return fontIndex(p.font) < 0;
    }), profiles.end());
    order.erase(std::remove_if(order.begin(), order.end(), [](const String &font) {
        return fontIndex(font) < 0;
    }), order.end());
    pulseSettings.clear();
    for (const auto &font : fontNames) {
        const Profile base = defaultProfile(font);
        if (!findProfile(builtinId(font))) profiles.push_back(base);
        if (std::find(order.begin(), order.end(), font) == order.end()) order.push_back(font);
    }
    if (!findProfile(selected)) selected = profiles.front().id;
    appProfilesCheckpoint();
    return true;
}

void appProfilesApply(const String &font, SaberConfig &config) {
    if (!ready) return;
    Profile *profile = findProfile(selected);
    if (!profile || profile->font != font) profile = findProfile(builtinId(font));
    if (!profile) return;
    selected = profile->id;
    config.profile_name = profile->name;
    // Only the base blade color is scaled; the existing effect/audio pipelines
    // remain unchanged. Legacy profiles default to 255 (their previous color).
    const auto scaled = [&](uint8_t value) { return uint8_t((uint16_t(value) * profile->brightness + 127) / 255); };
    config.blade.color.r = scaled(profile->r); config.blade.color.g = scaled(profile->g); config.blade.color.b = scaled(profile->b);
    config.blade.brightness = profile->brightness;
    config.sound.global_volume = profile->volume;
    config.effects.idle_effect = profile->effect;
}

uint8_t appProfilesAdjacentFont(uint8_t current, int direction) {
    if (fontNames.empty()) return 0;
    if (ready && current < fontNames.size()) {
        const auto it = std::find(order.begin(), order.end(), fontNames[current]);
        if (it != order.end()) {
            const int index = (static_cast<int>(it - order.begin()) + static_cast<int>(order.size()) + direction) % order.size();
            return static_cast<uint8_t>(fontIndex(order[index]));
        }
    }
    return (current + fontNames.size() + direction) % fontNames.size();
}

uint8_t appProfilesSelectedFont() {
    const auto *profile = findProfile(selected);
    const int index = profile ? fontIndex(profile->font) : -1;
    return index < 0 ? 0 : static_cast<uint8_t>(index);
}

void appProfilesCheckpoint() {
    savedProfiles = profiles; savedOrder = order; savedSelected = selected; dirty = false;
}

void appProfilesDiscard() {
    profiles = savedProfiles; order = savedOrder; selected = savedSelected; dirty = false;
}

void appProfilesDescribe(JsonObject state) {
    JsonObject pulse = state.createNestedObject("pulseSettings");
    for (const auto &settings : pulseSettings) {
        JsonArray values = pulse.createNestedArray(settings.font);
        for (const auto value : settings.values) values.add(value);
    }
    state["selected"] = selected;
    state["dirty"] = dirty;
    state["maxProfiles"] = profileLimit();
    JsonArray items = state.createNestedArray("profiles");
    for (const auto &profile : profiles) describeProfile(items.createNestedObject(), profile);
    JsonArray fonts = state.createNestedArray("fontOrder");
    for (const auto &font : order) fonts.add(font);
}

bool appProfilesSave(String &error) {
    DynamicJsonDocument doc(appProfilesJsonCapacity());
    JsonObject root = doc.to<JsonObject>();
    root["version"] = 1;
    appProfilesDescribe(root);
    if (doc.overflowed() || measureJson(doc) > appProfilesJsonCapacity()) { error = "Profilspeicher ist voll."; return false; }
    SD.remove(TEMP);
    File file = SD.open(TEMP, FILE_WRITE);
    if (!file) { error = "SD-Karte konnte nicht beschrieben werden."; return false; }
    const size_t bytes = serializeJson(doc, file);
    file.flush(); file.close();
    if (bytes != measureJson(doc)) { SD.remove(TEMP); error = "Schreibfehler auf der SD-Karte."; return false; }
    // Verify the actual file before moving the last known configuration aside.
    File verify = SD.open(TEMP, FILE_READ);
    // Compare serialized bytes exactly, with one JSON pool even for large SD catalogs.
    String expectedJson;
    serializeJson(doc, expectedJson);
    bool verified = verify && expectedJson.length() == bytes && verify.size() == bytes;
    for (size_t i = 0; verified && i < bytes; ++i)
        verified = verify.read() == uint8_t(expectedJson[i]);
    verify.close();
    if (!verified) {
        SD.remove(TEMP); error = "Gespeicherte Daten konnten nicht geprüft werden."; return false;
    }
    if (SD.exists(STORE)) {
        if (primaryValid) {
            if (SD.exists(BACKUP) && !SD.remove(BACKUP)) { error = "Alte Sicherung konnte nicht ersetzt werden."; return false; }
            backupValid = false;
            if (!SD.rename(STORE, BACKUP)) { error = "Sicherung konnte nicht angelegt werden."; return false; }
            backupValid = true;
        } else if (!SD.remove(STORE)) { error = "Beschädigte Profildatei konnte nicht ersetzt werden."; return false; }
    }
    if (!SD.rename(TEMP, STORE)) {
        if (backupValid && SD.rename(BACKUP, STORE)) { primaryValid = true; backupValid = false; }
        error = "Profil konnte nicht übernommen werden."; return false;
    }
    primaryValid = true;
    appProfilesCheckpoint();
    return true;
}

bool appProfilesCommand(const char *action, JsonObjectConst request, String &error) {
    if (!strcmp(action, "discardChanges")) {
        appProfilesDiscard();
        return true;
    } else if (!strcmp(action, "selectProfile")) {
        const String id = request["profileId"] | "";
        if (!findProfile(id)) { error = "Profil nicht gefunden."; return false; }
        selected = id;
    } else if (!strcmp(action, "updateProfile")) {
        JsonObjectConst item = request["profile"];
        Profile *profile = findProfile(item["id"] | "");
        if (!profile) { error = "Profil nicht gefunden."; return false; }
        Profile candidate = *profile;
        if (!readFields(item, candidate, error)) return false;
        *profile = candidate;
    } else if (!strcmp(action, "createProfile")) {
        if (profiles.size() >= profileLimit()) { error = "Kein Platz für ein weiteres Profil."; return false; }
        const bool copy = request.containsKey("sourceId");
        const Profile *source = copy ? findProfile(request["sourceId"] | "") : nullptr;
        if (copy && !source) { error = "Quellprofil nicht gefunden."; return false; }
        Profile profile = source ? *source : Profile{"", "Neues Profil", "", 21, 156, 255, 0, 255, .3f, false};
        profile.builtin = false;
        if (source) profile.name = shortName(profile.name, 30) + " Kopie";
        if (request.containsKey("profile")) {
            if (!request["profile"].is<JsonObjectConst>() || !readFields(request["profile"], profile, error)) {
                if (error.isEmpty()) error = "Ungültige Profilwerte.";
                return false;
            }
        } else if (!source) { error = "Bitte das neue Profil vollständig einrichten."; return false; }
        char id[16];
        do { snprintf(id, sizeof(id), "p-%08lx", static_cast<unsigned long>(esp_random())); } while (findProfile(id));
        profile.id = id;
        profiles.push_back(profile); selected = profile.id;
    } else if (!strcmp(action, "deleteProfile")) {
        Profile *profile = findProfile(request["profileId"] | "");
        if (!profile || profile->builtin) { error = "Basisprofile können nicht gelöscht werden."; return false; }
        const String fallback = builtinId(profile->font);
        const String id = profile->id;
        profiles.erase(std::remove_if(profiles.begin(), profiles.end(), [&](const Profile &p) { return p.id == id; }), profiles.end());
        if (selected == id) selected = fallback;
    } else if (!strcmp(action, "moveFont")) {
        const String font = request["font"] | "";
        const int offset = request["offset"] | 0;
        const auto found = std::find(order.begin(), order.end(), font);
        const int index = found - order.begin();
        if (found == order.end() || (offset != -1 && offset != 1) || index + offset < 0 ||
            index + offset >= int(order.size())) { error = "Ungültige Font-Verschiebung."; return false; }
        std::swap(order[index], order[index + offset]);
    } else if (!strcmp(action, "reorderFonts")) {
        JsonArrayConst values = request["fontOrder"];
        if (values.isNull() || values.size() != fontNames.size()) { error = "Unvollständige Font-Reihenfolge."; return false; }
        std::vector<String> candidate;
        for (JsonVariantConst value : values) {
            const String font = value.is<const char *>() ? value.as<String>() : String();
            if (fontIndex(font) < 0 || std::find(candidate.begin(), candidate.end(), font) != candidate.end()) { error = "Ungültige Font-Reihenfolge."; return false; }
            candidate.push_back(font);
        }
        order = std::move(candidate);
    } else {
        error = "Unbekannte Aktion."; return false;
    }
    dirty = true;
    return true;
}
