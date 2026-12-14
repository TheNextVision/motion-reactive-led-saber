#include "sdcard.h"

#include <Arduino.h>
#include <SD.h>
#include <EEPROM.h>
#include <vector>
#include <algorithm>
#include <ArduinoJson.h>

#include "config.h"
#include "audio.h"
#include "blade_control.h"
#include "error.h"
#include "battery.h"
#include "app_profiles.h"
#include "runtime_diagnostics.h"

#define EEPROM_SIZE 1                // EEPROM size for storing the configuration
static uint8_t lastEEPROMmemory = 0; // Variable to store the last used font index in EEPROM

// WAV format of the sound files: PCM 16-bit, 22050 Hz, stereo (constants see config.h).
// Non-conforming files are rejected and logged by validWavData() in audio.cpp at load time.
// Conversion e.g. with Audacity: mix tracks -> stereo, 22050 Hz, export as 16-bit PCM.
const char *DEFAULT_PATH = "/lightsaber"; // Default path for wav files

static const char *PATH_IDLE = "/Idle/idle.wav";
static const char *PATH_POWERON = "/Out/poweron.wav";
static const char *PATH_POWEROFF = "/In/poweroff.wav";
static const char *PATH_ANNOUNCEFONT = "/Font/font.wav";
static const char *PATH_CONFIG = "/config.json";

static char filePathIdle[64];
static char filePathSwingH[64];
static char filePathSwingL[64];
static char filePathPowerOn[64];
static char filePathPowerOff[64];
static char filePathHyswing[64];
static char filePathBlaster[64];
static char filePathClash[64];
static char filePathStab[64];
static char filePathLockup[64];
static char filePathTipDrag[64];
static char filePathAnnounceFont[64]; // Path for the font announce sound
static char filePathConfig[64];       // Path for the config file

// Vectors for the paths
std::vector<String> fontNames; // Contains the names of the fonts
std::vector<String> swingHighFiles;
std::vector<String> swingLowFiles;
std::vector<String> hyswingFiles;
std::vector<String> blasterFiles;
std::vector<String> clashFiles;
std::vector<String> stabFiles;
std::vector<String> lockupFiles;
std::vector<String> tipDragFiles;

static char fontName[32];

uint8_t currentFont = 0;      // Current font (index)
uint8_t currentSwingPair = 0; // Current swing pair (index)
uint8_t currentHyswing = 0;   // Current hyswing sound (index)
uint8_t currentBlaster = 0;   // Current blaster sound (index)
uint8_t currentClash = 0;     // Current clash sound (index)
uint8_t currentStab = 0;      // Current stab sound (index)
uint8_t currentLockup = 0;    // Current lockup sound (index)
uint8_t currentTipDrag = 0;   // Current tip drag sound (index)

const char *wavFiles[NUM_WAVS + 1];

SaberConfig cfg;

bool loadConfig(const char *path, SaberConfig &config)
{
    File file = SD.open(path, FILE_READ);
    if (!file)
    {
        Serial.println("[Config] Could not open file.");
        return false;
    }

    StaticJsonDocument<2048> doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();

    if (error)
    {
        Serial.print("[Config] Failed to parse JSON file: ");
        Serial.println(error.f_str());
        return false;
    }

    // Profile Name
    config.profile_name = doc["profile_name"] | "Default";

    // Timing
    config.timing.startup_time = doc["timing"]["startup_time"] | 400;
    config.timing.startup_firststep_time = doc["timing"]["startup_firststep_time"] | 50;
    config.timing.startup_firststep_progress_target = doc["timing"]["startup_firststep_progress_target"] | 0.1f;
    config.timing.delay_between_steps = doc["timing"]["delay_between_steps"] | 150;
    config.timing.idle_fadein_time = doc["timing"]["idle_fadein_time"] | 1100;
    config.timing.stop_time = doc["timing"]["stop_time"] | 400;
    config.timing.idle_fadeout_time = doc["timing"]["idle_fadeout_time"] | 500;
    config.timing.clash_dead_time = doc["timing"]["clash_dead_time"] | 300;
    config.timing.stab_dead_time = doc["timing"]["stab_dead_time"] | 300;
    config.timing.swing_change_dead_time = doc["timing"]["swing_change_dead_time"] | 500;
    config.timing.hyswing_dead_time = doc["timing"]["hyswing_dead_time"] | 1000;
    config.timing.twist_dead_time = doc["timing"]["twist_dead_time"] | 1500;
    config.timing.ignition_dead_time = doc["timing"]["ignition_dead_time"] | 500;

    // Sound
    config.sound.global_volume = doc["sound"]["global_volume"] | 0.3f;
    config.sound.idle_volume = doc["sound"]["idle_volume"] | 0.2f;
    config.sound.idle_startup_volume = doc["sound"]["idle_startup_volume"] | 0.0f;
    config.sound.hl_swing_volume = doc["sound"]["hl_swing_volume"] | 1.0f;
    config.sound.special_volume = doc["sound"]["special_volume"] | 0.4f;
    config.sound.hyswing_volume = (doc["sound"]["hyswing_volume"] | 1.0f) * config.sound.special_volume;             // Hyswing volume is a multiple of special volume
    config.sound.blaster_volume = (doc["sound"]["blaster_volume"] | 1.25f) * config.sound.special_volume;            // Blaster volume is a multiple of special volume
    config.sound.clash_volume = (doc["sound"]["clash_volume"] | 1.25f) * config.sound.special_volume;                // Clash volume is a multiple of special volume
    config.sound.stab_volume = (doc["sound"]["stab_volume"] | 1.0f) * config.sound.special_volume;                   // Stab volume is a multiple of special volume
    config.sound.lockup_volume = (doc["sound"]["lockup_volume"] | 1.5f) * config.sound.special_volume;               // Lockup volume is a multiple of special volume
    config.sound.tipdrag_volume = (doc["sound"]["tipdrag_volume"] | 1.5f) * config.sound.special_volume;             // Tip Drag volume is a multiple of special volume
    config.sound.announce_font_volume = (doc["sound"]["announce_font_volume"] | 2.5f) * config.sound.special_volume; // Announce Font volume is a multiple of special volume
    config.sound.volume_threshold = doc["sound"]["volume_threshold"] | 0.01f;
    config.sound.max_hum_ducking = doc["sound"]["max_hum_ducking"] | 0.75f;

    // Blade
    config.blade.color.r = doc["blade"]["color"]["r"] | 85; // Default color is a dim white (85, 85, 85)
    config.blade.color.g = doc["blade"]["color"]["g"] | 85;
    config.blade.color.b = doc["blade"]["color"]["b"] | 85;
    config.blade.brightness = doc["blade"]["brightness"] | 200;
    // Pulse Effect
    config.blade.pulse_min_brightness = doc["blade"]["pulse_min_brightness"] | 100;
    config.blade.pulse_max_brightness = doc["blade"]["pulse_max_brightness"] | 255;
    config.blade.pulse_interval = doc["blade"]["pulse_interval"] | 10;
    config.blade.pulse_mu = doc["blade"]["pulse_mu"] | 500;
    config.blade.pulse_mu_max_variation = doc["blade"]["pulse_mu_max_variation"] | 200;
    config.blade.pulse_sigma = doc["blade"]["pulse_sigma"] | 150;
    config.blade.pulse_sigma_max_variation = doc["blade"]["pulse_sigma_max_variation"] | 50;
    // Sparkle Effect
    config.blade.sparkle_min_brightness = doc["blade"]["sparkle_min_brightness"] | 50;
    config.blade.sparkle_max_brightness = doc["blade"]["sparkle_max_brightness"] | 255;
    config.blade.sparkle_chance = doc["blade"]["sparkle_chance"] | 80;
    config.blade.super_sparkle_chance = doc["blade"]["super_sparkle_chance"] | 5;
    config.blade.sparkle_interval = doc["blade"]["sparkle_interval"] | 100;

    // Buttons
    config.buttons.short_press = doc["buttons"]["short_press"] | 500;
    config.buttons.medium_press = doc["buttons"]["medium_press"] | 1500;
    config.buttons.long_press = doc["buttons"]["long_press"] | 1600; // long press threshold currently not used, therefore interval only set to 100ms

    // Motion
    config.motion.twist_threshold = (doc["motion"]["twist_threshold"] | 1000.0f) * degToRad;
    config.motion.swing_threshold = doc["motion"]["swing_threshold"] | 0.05f;
    config.motion.hyswing_threshold = (doc["motion"]["hyswing_threshold"] | 700.0f) * degToRad;
    config.motion.clash_threshold = doc["motion"]["clash_threshold"] | 45.0f;
    config.motion.stab_threshold = doc["motion"]["stab_threshold"] | 30.0f;
    config.motion.forward_motion_threshold = (doc["motion"]["forward_motion_threshold"] | 16.0f);
    config.motion.smooth_swing_sensitivity = (doc["motion"]["smooth_swing_sensitivity"] | 720.0f) * degToRad;
    config.motion.swing_strength_exponent = doc["motion"]["swing_strength_exponent"] | 1.7f;
    config.motion.same_swing_dir_threshold = doc["motion"]["same_swing_dir_threshold"] | 0.0f;
    config.motion.min_pitch_boundary = (doc["motion"]["min_pitch_boundary"] | 10.0f) * degToRad;
    config.motion.max_pitch_boundary = (doc["motion"]["max_pitch_boundary"] | 60.0f) * degToRad;
    config.motion.half_transition1_angle = (doc["motion"]["transition1_angle"] | 45.0f) / 2 * degToRad;
    config.motion.half_transition2_angle = (doc["motion"]["transition2_angle"] | 150.0f) / 2 * degToRad;

    // Effects
    config.effects.blaster_radius = doc["effects"]["blaster_radius"] | 20;
    config.effects.clash_radius = doc["effects"]["clash_radius"] | 50;
    config.effects.smooth_swing = doc["effects"]["smooth_swing"] | true;
    config.effects.clash_flash = doc["effects"]["clash_flash"] | true;
    config.effects.blaster_deflect = doc["effects"]["blaster_deflect"] | true;
    config.effects.stab_enable = doc["effects"]["stab_enable"] | false;
    config.effects.hyswing_enable = doc["effects"]["hyswing_enable"] | false;
    config.effects.ignition_2step = doc["effects"]["ignition_2step"] | false;
    config.effects.idle_effect = doc["effects"]["idle_effect"] | 0;

    // Filters
    config.filters.swing_buffer_size = doc["filters"]["swing_buffer_size"] | 5;
    config.filters.angular_vel_buffer_size = doc["filters"]["angular_vel_buffer_size"] | 6;

    // Battery
    config.battery.warning_voltage = doc["battery"]["warning_voltage"] | 3.5;

    // --- Sanity checks: reject implausible values with a fallback to the default. ---
    // A bad value here must never crash the firmware (e.g. a buffer size of 0 would cause
    // a division by zero / modulo-by-zero in the ring buffers).
    const float eps = 0.0001f;
    if (config.filters.swing_buffer_size < 1 || config.filters.swing_buffer_size > 100)
    {
        Serial.println("[Config] swing_buffer_size out of range (1-100), using default 5.");
        config.filters.swing_buffer_size = 5;
    }
    if (config.filters.angular_vel_buffer_size < 1 || config.filters.angular_vel_buffer_size > 100)
    {
        Serial.println("[Config] angular_vel_buffer_size out of range (1-100), using default 6.");
        config.filters.angular_vel_buffer_size = 6;
    }
    if (config.sound.global_volume < -eps || config.sound.global_volume > 1.0f + eps)
    {
        Serial.println("[Config] global_volume out of range (0-1), using default 0.3.");
        config.sound.global_volume = 0.3f;
    }
    if (config.sound.idle_volume < -eps || config.sound.idle_volume > 1.0f + eps)
    {
        Serial.println("[Config] idle_volume out of range (0-1), using default 0.2.");
        config.sound.idle_volume = 0.2f;
    }
    if (config.sound.special_volume < -eps || config.sound.special_volume > 1.0f + eps)
    {
        Serial.println("[Config] special_volume out of range (0-1), using default 0.4.");
        config.sound.special_volume = 0.4f;
        // The special sub-volumes derive from special_volume, so re-derive them with defaults.
        config.sound.hyswing_volume = 1.0f * config.sound.special_volume;
        config.sound.blaster_volume = 1.25f * config.sound.special_volume;
        config.sound.clash_volume = 1.25f * config.sound.special_volume;
        config.sound.stab_volume = 1.0f * config.sound.special_volume;
        config.sound.lockup_volume = 1.5f * config.sound.special_volume;
        config.sound.tipdrag_volume = 1.5f * config.sound.special_volume;
        config.sound.announce_font_volume = 2.5f * config.sound.special_volume;
    }

    Serial.println("[Config] Settings loaded successfully.");
    return true;
}

// Builds all font paths and sets the first swing pair as default
void buildFontPaths()
{
    snprintf(filePathIdle, sizeof(filePathIdle), "%s/%s%s", DEFAULT_PATH, fontName, PATH_IDLE);                         // Path for the idle sound
    snprintf(filePathPowerOn, sizeof(filePathPowerOn), "%s/%s%s", DEFAULT_PATH, fontName, PATH_POWERON);                // Path for the power-on sound
    snprintf(filePathPowerOff, sizeof(filePathPowerOff), "%s/%s%s", DEFAULT_PATH, fontName, PATH_POWEROFF);             // Path for the power-off sound
    snprintf(filePathAnnounceFont, sizeof(filePathAnnounceFont), "%s/%s%s", DEFAULT_PATH, fontName, PATH_ANNOUNCEFONT); // Path for the font announce sound
    snprintf(filePathConfig, sizeof(filePathConfig), "%s/%s%s", DEFAULT_PATH, fontName, PATH_CONFIG);                   // Path for the config file

    wavFiles[WAV_IDLE] = filePathIdle;         // WAV_IDLE
    wavFiles[WAV_STARTSTOP] = filePathPowerOn; // WAV_STARTSTOP (start)

    if (!loadConfig(filePathConfig, cfg)) // Load the configuration
    {
        Serial.println("[Config] Error loading config, cannot proceed.");
        while (true) // Stop execution if config cannot be loaded
        {
            Serial.println("Please check the config file on the SD card and reset the device.");
            delay(5000); // Wait 5 seconds before trying again
        }
    }

    // --- Scan swing pairs and set paths ---
    char swingFolderPath[64];
    snprintf(swingFolderPath, sizeof(swingFolderPath), "%s/%s/Swing", DEFAULT_PATH, fontName);
    scanSwingPairs(swingFolderPath);
    if (!swingHighFiles.empty() && !swingLowFiles.empty())
        setCurrentSwingPair(0); // Default: first pair

    // WAV_SPECIAL is not set at the beginning, only when a special sound is requested
    wavFiles[WAV_SPECIAL] = nullptr; // Set WAV_SPECIAL to nullptr to indicate it has not been set yet

    // --- Scan hyswing sounds and set path ---
    char hyswingFolderPath[64];
    snprintf(hyswingFolderPath, sizeof(hyswingFolderPath), "%s/%s/Hyswing", DEFAULT_PATH, fontName);
    scanHyswing(hyswingFolderPath);

    // --- Scan blaster sounds and set path ---
    char blasterFolderPath[64];
    snprintf(blasterFolderPath, sizeof(blasterFolderPath), "%s/%s/Blaster", DEFAULT_PATH, fontName);
    scanBlaster(blasterFolderPath);
    // if (!blasterFiles.empty())
    //     setCurrentBlaster(0);

    // Scan clash sounds and set path
    char clashFolderPath[64];
    snprintf(clashFolderPath, sizeof(clashFolderPath), "%s/%s/Clash", DEFAULT_PATH, fontName);
    scanClashes(clashFolderPath);

    // Scan stab sounds and set path
    char stabFolderPath[64];
    snprintf(stabFolderPath, sizeof(stabFolderPath), "%s/%s/Stab", DEFAULT_PATH, fontName);
    scanStabs(stabFolderPath);

    // Scan lockup sounds and set path
    char lockupFolderPath[64];
    snprintf(lockupFolderPath, sizeof(lockupFolderPath), "%s/%s/Lockup", DEFAULT_PATH, fontName);
    scanLockup(lockupFolderPath);

    // Scan tip drag sounds and set path
    char tipDragFolderPath[64];
    snprintf(tipDragFolderPath, sizeof(tipDragFolderPath), "%s/%s/Drag", DEFAULT_PATH, fontName);
    scanTipDrag(tipDragFolderPath);
}

void sdCardInit()
{
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH); // SD card chips select, must use GPIO 5 (ESP32 SS)
    // 20 MHz SPI clock: the default 4 MHz made every SD operation ~5x slower, and the
    // swing pair change (two SD file re-opens inside the mixer loop, [AudioDiag]
    // periodMax up to ~197 ms) ran right into the DMA buffer reserve - audible as the
    // rare residual crackling. All SD stalls scale down proportionally.
    // NOTE: the SPIClass instance must outlive SD.begin() (SD keeps using it), hence static.
    static SPIClass sdSPI(VSPI);
    sdSPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    if (!SD.begin(SD_CS, sdSPI, 20000000))
    {
        Serial.print("Error talking to SD card! Press reset (via button press) to try again ");
        runtimeDiagnosticsCaptureSdFailure(); // Temporary, first-fault NVS capture before power can be cut.
        wledSetSolid(RgbColor(255, 165, 0)); // Display orange solid light to indicate error with SD card
        while (1)
        {
            handleErrorShutdown(); // Check for button press to shut down the system
            Serial.print(".");
            delay(100);
        } // endless loop to halt execution
    }
    Serial.println("SD card initialized");
}

uint8_t nextFont()
{
    return setCurrentFont(appProfilesAdjacentFont(currentFont, 1));
}

uint8_t previousFont()
{
    return setCurrentFont(appProfilesAdjacentFont(currentFont, -1));
}

// Scan for LightSaber Font Folders
uint8_t scanFonts(const char *fontFolderPath)
{
    fontNames.clear();

    File dir = SD.open(fontFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("Font folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        // Only directories and no hidden entries
        if (entry.isDirectory())
        {
            String name = entry.name();
            // Optional: skip empty or invalid names
            if (name.length() > 0 && name[0] != '.')
            {
                fontNames.push_back(name);
            }
        }
        entry.close();
    }
    dir.close();

    if (outputSerial)
    {
        Serial.print("Fonts found: ");
        Serial.println(fontNames.size());

        for (size_t i = 0; i < fontNames.size(); ++i)
        {
            Serial.print("FontName[");
            Serial.print(i);
            Serial.print("]: ");
            Serial.println(fontNames[i]);
        }
    }

    return fontNames.size();
}

uint8_t setCurrentFont(uint8_t idx)
{
    // --- Index validation ---
    if (idx >= fontNames.size())
    {
        if (outputSerial)
            Serial.println("Invalid font index! Falling back to default path 0.");
        idx = 0; // Fall back to the first font
    }
    currentFont = idx;

    // --- Serial output ---
    if (outputSerial)
        Serial.print("Current font set: "), Serial.println(fontNames[currentFont]);

    // --- Set the paths for the current font ---
    // Set the fontName variable for global availability
    strncpy(fontName, fontNames[currentFont].c_str(), sizeof(fontName));
    fontName[sizeof(fontName) - 1] = '\0'; // Ensure null termination

    // Close all open WAV files
    closeAllWavFiles();

    // Builds the sound paths based on the current font
    buildFontPaths();
    appProfilesApply(fontNames[currentFont], cfg);

    // Load the header for the idle sound; the remaining sounds are set in buildFontPaths()
    initWavFile(WAV_IDLE);

    // Set the blade color based on the configuration
    setBladeColor(RgbColor(cfg.blade.color.r, cfg.blade.color.g, cfg.blade.color.b));

    // Announce sound is not played on the first font selection...
    static bool firstFontSet = false;
    if (!firstFontSet)
    {
        firstFontSet = true; // Set the flag so the announce only happens once
        if (outputSerial)
            Serial.println("First font set, announce sound is not played the first time.");
        return currentFont; // No announce on the first font selection
    }

    // ...otherwise announce the font
    announceFont();

    // Battery Check at every font change
    if (getBatteryVoltage() < cfg.battery.warning_voltage)
        blinkBtnLEDenable = true; // Enable blinking of the button LED

    return currentFont;
}

uint8_t setFirstFont()
{                                            // This function must be called once at the beginning to set the first font, otherwise reading from and storing to EEPROM will not work
    EEPROM.begin(EEPROM_SIZE);               // Initialize EEPROM for the first time
    lastEEPROMmemory = EEPROM.read(0);       // Read the last used font index from EEPROM from register 0
    return setCurrentFont(lastEEPROMmemory); // Set the current font based on the stored index --> function setCurrentFont() will handle the index validation and path building
}

uint8_t saveCurrentFontToEEPROM()
{
    if (currentFont == lastEEPROMmemory) // If the current font is already saved, do nothing
    {
        if (outputSerial)
            Serial.println("Current font index already saved. No EEPROM change.");
        return currentFont;
    }
    EEPROM.write(0, currentFont); // Save the current font index to register 0
    if (outputSerial)
        Serial.print("Current font index saved: "), Serial.println(currentFont);
    if (EEPROM.commit()) lastEEPROMmemory = currentFont;
    return currentFont; // Return the saved font index
}

void announceFont()
{
    if (outputSerial)
        Serial.println("Font announce sound set.");

    wavFiles[WAV_SPECIAL] = filePathAnnounceFont;
    initWavFile(WAV_SPECIAL); // Load the header for the announce sound

    wav[WAV_SPECIAL].volume = cfg.sound.announce_font_volume; // Set the volume for the announce sound
}

void setStartStopSound(bool isStart)
{
    if (isStart)
    {
        if (outputSerial)
            Serial.println("Setting start/stop sound to PowerOn");
        wavFiles[WAV_STARTSTOP] = filePathPowerOn;
    }
    else
    {
        if (outputSerial)
            Serial.println("Setting start/stop sound to PowerOff");
        wavFiles[WAV_STARTSTOP] = filePathPowerOff;
    }
    initWavFile(WAV_STARTSTOP); // Load the header for the start/stop sound
}

uint8_t scanSwingPairs(const char *swingFolderPath)
{
    swingHighFiles.clear();
    swingLowFiles.clear();

    File dir = SD.open(swingFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("Swing folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        String name = entry.name();
        if (name.endsWith("_H.wav"))
            swingHighFiles.push_back(String(swingFolderPath) + "/" + name);
        else if (name.endsWith("_L.wav"))
            swingLowFiles.push_back(String(swingFolderPath) + "/" + name);

        entry.close();
    }
    dir.close();

    // Optional: sort so pairs match up (e.g. SW01_H.wav with SW01_L.wav)
    std::sort(swingHighFiles.begin(), swingHighFiles.end());
    std::sort(swingLowFiles.begin(), swingLowFiles.end());

    if (outputSerial)
        Serial.print("Swing pairs found: "), Serial.println(swingHighFiles.size());

    return swingHighFiles.size();
}

// Sets the current paths for the selected swing pair
uint8_t setCurrentSwingPair(uint8_t idx)
{
    if (idx >= swingHighFiles.size() || idx >= swingLowFiles.size())
        idx = 0; // Fall back to the first swing pair if the index is invalid

    strncpy(filePathSwingH, swingHighFiles[idx].c_str(), sizeof(filePathSwingH));
    strncpy(filePathSwingL, swingLowFiles[idx].c_str(), sizeof(filePathSwingL));
    filePathSwingH[sizeof(filePathSwingH) - 1] = '\0'; // Ensure null termination
    filePathSwingL[sizeof(filePathSwingL) - 1] = '\0'; // Ensure null termination
    wavFiles[WAV_SWING_HIGH] = filePathSwingH;
    wavFiles[WAV_SWING_LOW] = filePathSwingL;
    initWavFile(WAV_SWING_HIGH, false); // Load the header for the high swing sound without starting playback
    initWavFile(WAV_SWING_LOW, false);  // Load the header for the low swing sound without starting playback

    if (outputSerial)
        Serial.print("Swing pair set: "), Serial.println(idx);

    currentSwingPair = idx;
    return currentSwingPair;
}

uint8_t scanHyswing(const char *hyswingFolderPath)
{
    hyswingFiles.clear();

    File dir = SD.open(hyswingFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("Hyswing folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        String name = entry.name();
        if (name.endsWith(".wav"))                        // Only accept .wav files
            hyswingFiles.push_back(String(hyswingFolderPath) + "/" + name); // Collect all hyswing sounds

        entry.close();
    }
    dir.close();
    if (outputSerial)
        Serial.print("Hyswing sounds found: "), Serial.println(hyswingFiles.size());
    return hyswingFiles.size();
}

// Sets the current paths for the selected hyswing sound
uint8_t setCurrentHyswing(uint8_t idx)
{
    if (idx >= hyswingFiles.size())
        return 0;

    strncpy(filePathHyswing, hyswingFiles[idx].c_str(), sizeof(filePathHyswing));
    filePathHyswing[sizeof(filePathHyswing) - 1] = '\0'; // Ensure null termination
    wavFiles[WAV_SPECIAL] = filePathHyswing;
    initWavFile(WAV_SPECIAL);                            // Load the header for the hyswing sound
    wav[WAV_SPECIAL].volume = cfg.sound.hyswing_volume; // Set the hyswing sound volume to the default

    if (outputSerial)
        Serial.println("Hyswing sound set: "), Serial.println(idx);

    currentHyswing = idx;
    return currentHyswing;
}

uint8_t scanBlaster(const char *blasterFolderPath)
{
    blasterFiles.clear();

    File dir = SD.open(blasterFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("Blaster folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        String name = entry.name();

        if (name.endsWith(".wav"))                        // Only accept .wav files
            blasterFiles.push_back(String(blasterFolderPath) + "/" + name); // Collect all blaster sounds

        entry.close();
    }
    dir.close();

    if (outputSerial)
        Serial.print("Blaster sounds found: "), Serial.println(blasterFiles.size());
    return blasterFiles.size();
}

uint8_t setCurrentBlaster(uint8_t idx)
{
    if (idx >= blasterFiles.size())
    {
        if (outputSerial)
            Serial.println("Invalid blaster index! Falling back to default path 0.");
        idx = 0; // Fall back to the first blaster sound
    }

    strncpy(filePathBlaster, blasterFiles[idx].c_str(), sizeof(filePathBlaster));
    filePathBlaster[sizeof(filePathBlaster) - 1] = '\0'; // Ensure null termination
    wavFiles[WAV_SPECIAL] = filePathBlaster;
    initWavFile(WAV_SPECIAL);                            // Load the header for the blaster sound
    wav[WAV_SPECIAL].volume = cfg.sound.blaster_volume; // Set the volume for the blaster sound

    if (outputSerial)
        Serial.print("Blaster sound set: "), Serial.println(idx);

    currentBlaster = idx;
    return currentBlaster;
}

uint8_t scanClashes(const char *clashFolderPath)
{
    clashFiles.clear();

    File dir = SD.open(clashFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("Clash folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        String name = entry.name();

        if (name.endsWith(".wav"))                                    // Only accept .wav files
            clashFiles.push_back(String(clashFolderPath) + "/" + name); // Collect all clash sounds

        entry.close();
    }
    dir.close();

    if (outputSerial)
        Serial.print("Clash sounds found: "), Serial.println(clashFiles.size());
    return clashFiles.size();
}

uint8_t setCurrentClash(uint8_t idx)
{
    if (idx >= clashFiles.size())
    {
        if (outputSerial)
            Serial.println("Invalid clash index! Falling back to default path 0.");
        idx = 0; // Fall back to the first clash sound
    }

    strncpy(filePathClash, clashFiles[idx].c_str(), sizeof(filePathClash));
    filePathClash[sizeof(filePathClash) - 1] = '\0'; // Ensure null termination
    wavFiles[WAV_SPECIAL] = filePathClash;
    initWavFile(WAV_SPECIAL);                          // Load the header for the clash sound
    wav[WAV_SPECIAL].volume = cfg.sound.clash_volume; // Set the volume for the clash sound

    if (outputSerial)
        Serial.print("Clash sound set: "), Serial.println(idx);

    currentClash = idx;
    return currentClash;
}

uint8_t scanStabs(const char *stabFolderPath)
{
    stabFiles.clear();

    File dir = SD.open(stabFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("Stab folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        String name = entry.name();        if (name.endsWith(".wav"))                                  // Only accept .wav files
            stabFiles.push_back(String(stabFolderPath) + "/" + name); // Collect all stab sounds

        entry.close();
    }
    dir.close();

    if (outputSerial)
        Serial.print("Stab sounds found: "), Serial.println(stabFiles.size());
    return stabFiles.size();
}

uint8_t setCurrentStab(uint8_t idx)
{
    if (idx >= stabFiles.size())
    {
        if (outputSerial)
            Serial.println("Invalid stab index! Falling back to default path 0.");
        idx = 0; // Fall back to the first stab sound
    }

    strncpy(filePathStab, stabFiles[idx].c_str(), sizeof(filePathStab));
    filePathStab[sizeof(filePathStab) - 1] = '\0'; // Ensure null termination
    wavFiles[WAV_SPECIAL] = filePathStab;
    initWavFile(WAV_SPECIAL);                         // Load the header for the stab sound
    wav[WAV_SPECIAL].volume = cfg.sound.stab_volume; // Set the volume for the stab sound

    if (outputSerial)
        Serial.print("Stab sound set: "), Serial.println(idx);

    currentStab = idx;
    return currentStab;
}

uint8_t scanLockup(const char *lockupFolderPath)
{
    lockupFiles.clear();

    File dir = SD.open(lockupFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("Lockup folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        String name = entry.name();

        if (name.endsWith(".wav"))                                        // Only accept .wav files
            lockupFiles.push_back(String(lockupFolderPath) + "/" + name); // Collect all lockup sounds

        entry.close();
    }
    dir.close();

    if (outputSerial)
        Serial.print("Lockup sounds found: "), Serial.println(lockupFiles.size());
    return lockupFiles.size();
}

uint8_t setCurrentLockup(uint8_t idx)
{
    if (idx >= lockupFiles.size())
    {
        if (outputSerial)
            Serial.println("Invalid lockup index! Falling back to default path 0.");
        idx = 0; // Fall back to the first lockup sound
    }

    strncpy(filePathLockup, lockupFiles[idx].c_str(), sizeof(filePathLockup));
    filePathLockup[sizeof(filePathLockup) - 1] = '\0'; // Ensure null termination
    wavFiles[WAV_SPECIAL] = filePathLockup;
    initWavFile(WAV_SPECIAL);                           // Load the header for the lockup sound
    wav[WAV_SPECIAL].volume = cfg.sound.lockup_volume; // Set the volume for the lockup sound

    if (outputSerial)
        Serial.print("Lockup sound set: "), Serial.println(idx);

    currentLockup = idx;
    return currentLockup;
}

uint8_t scanTipDrag(const char *tipDragFolderPath)
{
    tipDragFiles.clear();

    File dir = SD.open(tipDragFolderPath);
    if (!dir || !dir.isDirectory())
    {
        if (outputSerial)
            Serial.println("TipDrag folder not found!");
        return 0;
    }

    while (true)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        String name = entry.name();

        if (name.endsWith(".wav"))                        // Only accept .wav files
            tipDragFiles.push_back(String(tipDragFolderPath) + "/" + name); // Collect all tip drag sounds

        entry.close();
    }
    dir.close();

    if (outputSerial)
        Serial.print("TipDrag sounds found: "), Serial.println(tipDragFiles.size());
    return tipDragFiles.size();
}

uint8_t setCurrentTipDrag(uint8_t idx)
{
    if (idx >= tipDragFiles.size())
    {
        if (outputSerial)
            Serial.println("Invalid tip drag index! Falling back to default path 0.");
        idx = 0; // Fall back to the first tip drag sound
    }

    strncpy(filePathTipDrag, tipDragFiles[idx].c_str(), sizeof(filePathTipDrag));
    filePathTipDrag[sizeof(filePathTipDrag) - 1] = '\0'; // Ensure null termination
    wavFiles[WAV_SPECIAL] = filePathTipDrag;
    initWavFile(WAV_SPECIAL);                            // Load the header for the tip drag sound
    wav[WAV_SPECIAL].volume = cfg.sound.tipdrag_volume; // Set the volume for the tip drag sound

    if (outputSerial)
        Serial.print("TipDrag sound set: "), Serial.println(idx);

    currentTipDrag = idx;
    return currentTipDrag;
}
