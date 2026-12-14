#pragma once

#include <Arduino.h>

// General constants
constexpr double pi = 3.14159265358979323846;
constexpr float degToRad = pi / 180.0f; // to convert degrees to radians multiply by this value

// Battery Analog Input Pin
#define BATTERY_ADC_PIN 13       // GPIO13 = ADC2_CH4; unavailable while Wi-Fi is active
// ESP32: ADC1 covers GPIO32-39, every other ADC pin belongs to ADC2.
#define BATTERY_ADC_IS_ADC1 (BATTERY_ADC_PIN >= 32)
#define BATTERY_DIVIDER_R1 10000 // 10kOhm
#define BATTERY_DIVIDER_R2 3000  // 3kOhm

// Button and ENABLE
#define Btn_PIN 33    // GPIO33 --> must be configured as INPUT_PULLUP
#define ENABLE_PIN 14 // GPIO14 --> must be configured as OUTPUT, pulls the buck converter ENABLE pin high
#define BtnLED_PIN 32

// WLED LED for debugging
#define WLED_NUM_LEDS 1
#define WLED_DATA_PIN 21 // GPIO21
// Information for Debugging WLED:
// Dim Cyan: WLAN access point ready (error colors below take priority)
// Solid Red: Blade Task Stack almost overflowing
// Solid Orange: Error initializing SD Card
// Solid Blue: Error initializing IMU
// Solid Purple: Error initializing sample Rate Divider (SRD) for IMU

// WLED Blade Strip
#define BLADE_NUM_LEDS 130 // Number of LEDs in the blade
#define BLADE_DATA_PIN 15  // GPIO15

// I2C
#define I2C_SDA 16 // GPIO16
#define I2C_SCL 17 // GPIO17

// SD Card
#define SD_MOSI 23
#define SD_MISO 19
#define SD_SCK 18
#define SD_CS 5 // SD Card chip select

// I2S
// MAX98357A amplifier
#define I2S_WS_AMP 26  // LRC
#define I2S_SD_AMP 25  // DOUT --> goes to DIN of amlifier
#define I2S_SCK_AMP 27 // BCLK
                       // GAIN -> 100k to GND for 15dB gain; directly to GND for 12dB gain; unconnected for 9dB gain; ...
#define I2S_NUM 0      // i2s port number

// Unified WAV target format: used by both the I2S configuration (i2s_config.h) and the WAV validation
// (audio.cpp). All sound files on the SD card must match this format (see docs/SD_CARD.md).
#define WAV_SAMPLE_RATE 22050      // Hz, all WAV files must have this sample rate
#define WAV_PCM_BITS_PER_SAMPLE 16 // bits per sample
#define WAV_PCM_CHANNELS 2         // stereo

enum
{
    WAV_IDLE = 0,       // 0 (Idle Sound)
    WAV_SWING_HIGH = 1, // 1 (High Swing Sound)
    WAV_SWING_LOW = 2,  // 2 (Low Swing Sound)
    WAV_STARTSTOP = 3,  // 3 (Start/Stop Sound)
    WAV_SPECIAL = 4,    // 4 (Special Sounds: used for Blaster)
};

struct SaberConfig
{
    String profile_name;

    struct
    {
        int startup_time;                        // ms, time the blade takes to fully iluminate after ignition
        int startup_firststep_time;              // ms, time the first step of the startup takes
        float startup_firststep_progress_target; // 0.0-1.0, progress target for the first step of the startup  [only used when ignition_2step is configured true]
        int delay_between_steps;                 // ms, delay between the steps of the startup  [only used when ignition_2step is configured true]
        int idle_fadein_time;                    // ms, time to fade in idle sound
        int stop_time;                           // ms, time the blade takes to fully turn off after deactivation
        int idle_fadeout_time;                   // ms, time to fade out idle sound
        uint16_t clash_dead_time;                // ms, time to wait before allowing another clash sound to play after a clash has been detected
        uint16_t stab_dead_time;                 // ms, time to wait before allowing another stab sound to play after a stab has been detected
        uint16_t swing_change_dead_time;         // ms, minimum time between swing changes, prevents multiple swings from being detected in quick succession
        uint16_t hyswing_dead_time;              // ms, time to wait before allowing another hyswing sound to play after a hyswing has been detected
        uint16_t twist_dead_time;                // ms, time to wait before allowing another twist recognition after a twist has been detected
        uint16_t ignition_dead_time;             // ms, time to wait after saber deactivation before allowing another ignition
    } timing;

    struct
    {
        // volume notation: 0.0 = silent, 0.5 = half volume, 1.0 = default volume, 2 = double volume
        float global_volume;           // volume constant multiplied on all wav files
                                       // for individual wav volume control, see WavData::volume
        float idle_volume;             // volume for idle sound
        float idle_startup_volume;     // volume idle starts with when igniting the saber
        float hl_swing_volume;         // volume for high/low swing sounds
        float special_volume;          // volume for special sound
        float hyswing_volume;          // multiplied by special_volume | volume for hysteresis swing sound
        float blaster_volume;          // multiplied by special_volume | volume for blaster sound
        float clash_volume;            // multiplied by special_volume | volume for clash sound
        float stab_volume;             // multiplied by special_volume | volume for stab sound
        float lockup_volume;           // multiplied by special_volume | volume for lockup sound
        float tipdrag_volume;          // multiplied by special_volume | volume for tip drag sound
        float announce_font_volume;    // multiplied by special_volume | volume for announce font sound
        float volume_threshold;        // Minimum volume threshold for swing sounds to play, below this value the sound will not play
        float max_hum_ducking = 0.75f; // Maximum hum ducking volume, idle volume during swings will always be at least (1 - max_hum_ducking)
    } sound;

    struct
    {
        struct
        { // Color in RGB format
            uint8_t r;
            uint8_t g;
            uint8_t b;
        } color;

        uint8_t brightness; // Default brightness of the blade | redundant?
        // Pulse Effect
        uint8_t pulse_min_brightness;       // Minimum brightness
        uint8_t pulse_max_brightness;       // Maximum brightness
        uint16_t pulse_interval;            // Speed of the change resp. delay between changes [ms]
        uint16_t pulse_mu;                  // Average centre of the Gaussian curve (moment of maximum brightness) [ms]
        uint16_t pulse_mu_max_variation;    // Maximum deviation from the average centre during randomization
        uint16_t pulse_sigma;               // Average width of the Gaussian curve (how fast the effect falls off) --> +-sigma contains 68% of all values of the curve
        uint16_t pulse_sigma_max_variation; // Maximum deviation from the average width during randomization
        // Sparkle Effect
        uint8_t sparkle_min_brightness; // Minimum brightness
        uint8_t sparkle_max_brightness; // Maximum brightness
        uint8_t sparkle_chance;         // Probability that a pixel sparkles
        uint8_t super_sparkle_chance;   // Probability that a pixel lights up white
        uint16_t sparkle_interval;      // Speed of the change resp. delay between changes

    } blade;

    struct
    {
        // Thresholds always go from last lowest Threshold to this Threshold: lastThreshold+1 ... currentThreshold
        // Consequently, shotPressThreshold must be the lowest threshold, mediuPressThreshold must be higher than shortPressThreshold, and longPressThreshold must be higher than mediumPressThreshold.

        uint32_t short_press;  // threshold for short press
        uint32_t medium_press; // threshold for medium press
        uint32_t long_press;   // threshold for long press
    } buttons;

    struct
    {
        float twist_threshold;          // Threshold for identifying a twist around the sabers axis along the blade, in rad/s
        float forward_motion_threshold; // Threshold for identifying simple forward motion for saber ignition, in m/s^2
        float swing_threshold;          // Threshold for identifying a swing, values under swingThresh are not considered swings, in rad/s
        float hyswing_threshold;        // Threshold for hysteresis swing detection, in rad/s, this is the minimum angular velocity required to trigger a hysteresis swing sound
        float clash_threshold;          // Threshold for clash detection, in m/s^2, this is the minimum acceleration required to trigger a clash sound
        float stab_threshold;           // Threshold for stab detection, in m/s^2, this is the minimum acceleration required to trigger a stab sound
        float smooth_swing_sensitivity; // Max swing angular velocity = angular velocity for maximum swing volume, in rad/s
        float swing_strength_exponent;  // Exponent for swing strength, controls how linear/exponential the swing volume is with respect to the swing strength
        float same_swing_dir_threshold; // Threshold for how similar the direction of the swing acceleration must be to consider it a new swing, in rad/s
        // Angle limits of the transition zones
        float min_pitch_boundary;     // Minimum pitch boundary in radians, e.g 10 degrees
        float max_pitch_boundary;     // Maximum pitch boundary in radians, e.g 60 degrees
        float half_transition1_angle; // Half angle of the first transition zone in radians, e.g 45/2 degrees
        float half_transition2_angle; // Half angle of the second transition zone in radians, e.g 150/2 degrees
    } motion;

    struct
    {
        uint8_t blaster_radius; // Radius of the blaster deflection effect in pixels
        uint8_t clash_radius;   // Radius of the clash effect in pixels
        // enable/disable effects
        bool smooth_swing;
        bool clash_flash;
        bool blaster_deflect;
        bool stab_enable;
        bool hyswing_enable;
        bool ignition_2step; // if true, the ignition will be done in two steps: igniting a bit, waiting, igniting fully
        uint8_t idle_effect; // 0 = no effect, 1 = pulse,
    } effects;

    struct
    {
        int swing_buffer_size;
        int angular_vel_buffer_size;
    } filters;

    struct
    {
        float warning_voltage; // Voltage threshold for battery warning, below this value the saber will warn the user
    } battery;
};

extern SaberConfig cfg; // Global configuration object

// Other global constants
constexpr bool outputSerial = false;              // If true, serial output is enabled, otherwise it is disabled
constexpr bool debugAudioInstrumentation = false; // If true, audio diagnostics ([AudioDiag] every 2 s over serial: SD read jitter, loop wraps, clipping events) are logged; requires outputSerial = true
