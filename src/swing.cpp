#include "swing.h"
#include "config.h"
#include "imu.h"
#include "audio.h"
#include "sound_selector.h"
#include "helper_math.h"
#include "Vector.h"
#include "SwingBuffer.h"
#include "FloatBuffer.h"
#include "system.h"

#include <Arduino.h>

// ==== Internal state ====
struct SwingState // Struct for better readability and organization of the code
{
    float swingStrength = 0.0f;                // This will hold the current swing strength.
    float totalRotation = 0.0f;                // This will hold the total rotation for the current swing
    float pitchBoundary = 40 * degToRad;       // This should be set to a value between 10 and 60 degrees in radians --> will be changed later randomly
                                               // Note, that the transition region is often larger than 10 degrees, so if pitchBoundary ends up being close to 10,
                                               // We'll actually start off the swing in the middle of a transition. This is OK. More variation.
    float pitchBoundary2 = pitchBoundary + pi; // This is the second pitch boundary, 180 degrees from the first
    float pitchLerp = 0.0f;                    // This will be used to lerp between the two looping hum pairs, lerping = interpolating between two values
    float pitchLowHiLerp = 0.0f;               // This is the lerp amount between the two sounds in the pair
    float swingHiStart = 0.0f;                 // This is the start of the high sound in the pair
    float swingLowEnd = 1.0f;                  // This is the end of the low sound in the pair
    int swingPair = 0;
    Vector lastGyro;
} swingState; // This will hold the current swing state

// SwingState swingState; // This will hold the current swing state

// ==== Helper functions ====
float computePitchLerp(float wrappedAngle, float boundary, float halfZoneAngle, bool invert = false)
{
    float angleToZone = signedAngleBetween(wrappedAngle, boundary);
    if (fabs(angleToZone) < halfZoneAngle)
    {
        float percent = (angleToZone + halfZoneAngle) / (2.0f * halfZoneAngle);
        return invert ? (1.0f - percent) : percent;
    }
    return -1.0f; // invalid
}

// ==== Debug functions ====
// Total Debug Output of both following functions is:
// angularVelocity, dt, totalRotation, wrappedRotation, lerp1, lerp2, swingStrength, highWeight, lowWeight, pitchLerp, pitchLowHiLerp, idleWeight
// static bool debugEnabled = true; // Set to true to enable debug output
void debugSmoothSwing(float debugMsgs[], uint8_t debugMsgCount)
{
    // Output Weight and Strength data for further analysis in excel, etc.
    // Format is (seperated with ,): swingStrength, highWeight, lowWeight, pitchLerp, pitchLowHiLerp, idleWeight

    for (uint8_t i = 0; i < debugMsgCount; i++)
    {
        Serial.print(debugMsgs[i]);
        Serial.print(",");
    }
    Serial.println(); // New line at the end for better readability
}

void debugSmoothSwingExtended(float debugMsgs[], uint8_t debugMsgCount)
{
    // Output debug messages for further analysis in excel, etc.
    // Format is (seperated with ,): angularVelocity, dt, totalRotation, wrappedRotation, lerp1, lerp2
    for (uint8_t i = 0; i < debugMsgCount; i++)
    {
        Serial.print(debugMsgs[i]);
        Serial.print(",");
    }
}

// ==== Main logic ====

// Main function for the swing calculation
bool handleSmoothSwing(float &dt) // return value is only to identify a Twist which will skip the rest of the main loop-if-statement
{
    if (!imu.Read())  // Read IMU data
        return false; // If the IMU read fails, we can't proceed

    // IMU data
    float gx = imu.gyro_x_radps(); // x-axis points along the shorter side of the PCB (positive towards IMU chip)
    float gy = imu.gyro_y_radps(); // y-axis points along the blade (positive towards hilt)
    float gz = imu.gyro_z_radps(); // z-axis points out chip (positive towards the PCB top side)
    float ax = imu.accel_x_mps2();
    float ay = imu.accel_y_mps2();
    float az = imu.accel_z_mps2();

    if (checkTwist(gy))
    {
        turnSaberOff();
        return true; // If a twist is detected, turn off the saber and exit the function
    }

    // Vector with the gyro values
    Vector gyro;
    gyro.set(gx, gy, gz);

    // Total angular velocity
    float totalAngularVel = gyro.magnitude(); // Magnitude of the gyro vector gives us the total angular velocity

    // Smooth totalAngularVel (box filter)
    static FloatBuffer smoothedTotalAngularVel(cfg.filters.angular_vel_buffer_size);
    static int lastBufferSize = cfg.filters.angular_vel_buffer_size;
    if (cfg.filters.angular_vel_buffer_size != lastBufferSize) // Check whether the buffer size has changed
    {
        smoothedTotalAngularVel.resize(cfg.filters.angular_vel_buffer_size); // Reinitialize
        lastBufferSize = cfg.filters.angular_vel_buffer_size;                // Update the stored size
    }
    smoothedTotalAngularVel.addValue(totalAngularVel);
    totalAngularVel = smoothedTotalAngularVel.getAverage();

    // Calculate the swingStrength
    swingState.swingStrength = std::min(1.0f, totalAngularVel / cfg.motion.smooth_swing_sensitivity); // clip to 1.0f --> this value can be changed to allow a larger swing strength

    if (swingState.swingStrength < cfg.motion.swing_threshold) // If swingStrength is smaller than swingThresh, then it is no swing and swingStrength is set to 0
        swingState.swingStrength = 0.0f;

    calculateSwingWeights(gyro, totalAngularVel, dt);
    updateSwingVolumes();

    // Clash Detection
    if (cfg.effects.clash_flash)
    {
        Vector accel;
        accel.set(ax, ay, az);
        handleClash(accel); // Handle clash detection based on the accelerometer data
    }
    // Stab Detection
    if (cfg.effects.stab_enable)
        handleStab(ay); // Handle stab detection based on the y-axis acceleration

    return false;
}

// This calls DoNewSwing (actually, it calls one of several swing algos, depending on how I've configured the saber)
void calculateSwingWeights(const Vector &gyro, float angularVelocity, float &dt)
{
    // Integrate the angular velocity to obtain the total rotation
    swingState.totalRotation += angularVelocity * dt;

    // Clamp the total rotation to the range [-pi, pi]
    float wrappedRotation = wrapRotation(swingState.totalRotation);

    // Check whether the angle is inside the first transition zone
    static float lerp1;
    lerp1 = computePitchLerp(wrappedRotation, swingState.pitchBoundary, cfg.motion.half_transition1_angle, false);
    if (lerp1 >= 0.0f)
        swingState.pitchLerp = lerp1; // Only set lerp value if we are in the transition zone

    // Pitch boundary 2 is only for spins. If you've gone at least 180 past the pitch boundary, assume it's a spin.
    // In the second pitch boundary, attenuate the swing strength and change the pitch lerp back to 0 so that the next time
    // through the pitch boundary produces yet another pitch shift. Attenuation hides the instant change in the pitch lerp.
    // Attenuation = reducing the volume or intensity of a sound

    // Check whether the angle is inside the second transition zone
    static float lerp2;
    lerp2 = computePitchLerp(wrappedRotation, swingState.pitchBoundary2, cfg.motion.half_transition2_angle, true);
    if (lerp2 >= 0.0f)
        swingState.pitchLerp = lerp2; // Only set lerp value if we are in the transition zone

    // Adjust the lerp value to account for the swing high/low order
    swingState.pitchLowHiLerp = swingState.swingHiStart * (1.0f - swingState.pitchLerp) + swingState.swingLowEnd * swingState.pitchLerp;

    // Calculate the swing acceleration
    Vector swingAccel;
    swingAccel = gyro - swingState.lastGyro; // Calculate the swing acceleration vector
    swingState.lastGyro = gyro;

    // Only use the direction of the acceleration to determine the swing direction
    swingAccel.normalizeInPlace(); // Normalize the vector to get the direction

    // Optional: smooth the swing acceleration
    // NOTE: intentionally kept as a local buffer with get-before-add for now!
    // A persistent buffer + add-before-get would ACTIVATE the direction-change branch
    // below (with the original fresh/empty buffer, getAverage() returns (0,0,0) and
    // similarity is always 0, so that branch never fires). Once active, every noise
    // fluctuation can trigger setNewSwingParams() -> randomSwingPair() -> SD card I/O
    // with no rate limit - starving the loop and stuttering the audio (field-tested).
    // Proper rework needs a rate-limited direction-change branch; see tracking [8].
    SwingBuffer smoothedSwingBuffer(cfg.filters.swing_buffer_size); // Create a SwingBuffer with the configured size
    static int lastSwingBufferSize = cfg.filters.swing_buffer_size;
    if (cfg.filters.swing_buffer_size != lastSwingBufferSize) // Check if the buffer size has changed
    {
        smoothedSwingBuffer.resize(cfg.filters.swing_buffer_size); // Reinitialize the buffer with the new size
        lastSwingBufferSize = cfg.filters.swing_buffer_size;       // Update the stored size
    }
    Vector smoothedAccel;
    smoothedAccel = smoothedSwingBuffer.getAverage();
    smoothedSwingBuffer.addVector(swingAccel);

    // Determine if we've changed directions. We do this for cases where we may not actually go below our strength threshold, but have changed motion enough to warrant a new swing.
    // In order to change acceleration direction, we'll need to have approached a zero velocity at least along the projection of the dot product between the two accel vector changes.
    float similarity = smoothedAccel.dot(swingAccel);

    // Either of two conditions for new swing
    // 1) The "sameness" of the direction of our acceleration is below a certain threshold --> a direction change has occurred
    // 2) We're not moving much --> swingStrength is below a certain threshold

    // ============================ FUTURE WORK ============================
    // Mid-swing direction-change reattack (deliberately DISABLED, was never
    // functional in the original code either - see below for why).
    //
    // Original code was effectively dead: with a fresh empty buffer and get-before-add,
    // getAverage() always returned (0,0,0), so similarity was always 0 and this branch
    // never fired. Field-tested reactivations (2026-09-28):
    //  - Round 1 (config gate + dead time + full setNewSwingParams()): audible micro-
    //    glitches every swing_change_dead_time (500 ms). Cause: setNewSwingParams() ->
    //    randomSwingPair() -> setCurrentSwingPair() -> initWavFile() closes and re-opens
    //    BOTH swing files on the SD card synchronously inside the mixer loop and restarts
    //    them at sample 0 (hard cut) - loop stall + click while the channels are playing.
    //  - Round 2 (RAM-only motion reroll, no SD I/O): clean audio, but the reattack keeps
    //    the old sound pair - which makes the effect feel arbitrary/pointless.
    // Conclusion: a meaningful reattack needs a NEW sound pair without mid-swing SD I/O.
    // Prerequisites (tracking file, item [8] roadmap): sound pair precaching (e.g. two
    // pairs double-buffered in RAM) or a faster SD interface (SDMMC/SDIO). Only then
    // activate, in this order: (a) rate-limit this branch with timing.swing_change_dead_time,
    // (b) static SwingBuffer with add-before-get (instead of get-before-add) plus an idle
    // reset (swingStrength == 0 -> buffer.reset()) so the first swing after a pause is
    // never compared against a stale direction. WITHOUT add-before-get a persistent buffer
    // still yields similarity == 0 (dead branch); WITHOUT the rate limit it fires a
    // setNewSwingParams() SD storm on every gyro noise fluctuation (massive stuttering,
    // field-tested). Also required: a config gate (default false) for opt-in testing and
    // a [-1..1] clamp for motion.same_swing_dir_threshold (unitless cosine, NOT degrees;
    // 0.0 = every reversal, recommended start -0.3 for hard reversals only).
    // =====================================================================
    // 1)
    if (false && similarity < cfg.motion.same_swing_dir_threshold) // DISABLED: see FUTURE WORK block above
    {
        // if (outputSerial)
        //     Serial.println("NEW SWING PARAMS --- REASON:  DIRECTION CHANGE.");
        setNewSwingParams();
        return;
    }

    // 2)
    static unsigned long lastSwingChange = 0;

    // Check whether the saber is idle (no swing) and enough time has elapsed
    bool swinging = (wav[WAV_SWING_HIGH].playing || wav[WAV_SWING_LOW].playing);
    if (!swinging && (millis() - lastSwingChange > cfg.timing.swing_change_dead_time))
    {
        // if (outputSerial)
        //     Serial.println("NEW SWING PARAMS --- REASON:  SABER IS STILL.");
        setNewSwingParams();
        lastSwingChange = millis(); // Update the last swing change time
    }

    // if (debugEnabled)
    // {
    //     float debugMsgs[6] = {angularVelocity, dt, swingState.totalRotation, wrappedRotation, lerp1, lerp2};
    //     uint8_t debugMsgCount = sizeof(debugMsgs) / sizeof(debugMsgs[0]);
    //     debugSmoothSwingExtended(debugMsgs, debugMsgCount);
    // }
}

// OnNewSwing is pretty straight-forward.
// It just resets the values and picks a new pair of looping hums.
void setNewSwingParams()
{
    // Select a new random swing pair
    swingState.swingPair = randomSwingPair(); // This function should return a random swing pair index

    // Randomly set the swing high/low order
    if (rand() % 100 > 50) // 50% chance to start with high sound
    {
        swingState.swingHiStart = 1.0f;
        swingState.swingLowEnd = 0.0f;
    }
    else
    {
        swingState.swingHiStart = 0.0f;
        swingState.swingLowEnd = 1.0f;
    }

    // reset the lerp/interpolation values
    swingState.pitchLerp = 0.0f;
    swingState.totalRotation = 0.0f;

    // Randomly define the center of the HL transition:
    swingState.pitchBoundary = randomFloat(cfg.motion.min_pitch_boundary, cfg.motion.max_pitch_boundary); // randomFloat is a function that returns a random float between the two given values

    // The second pitch boundary is 180 degrees away from the first. This is only useful for spins, where we are at least 180 degrees
    // away from the first pitch boundary without changing direction.
    swingState.pitchBoundary2 = wrapRotation(swingState.pitchBoundary + pi);
}

// Finally, code that handles setting the volumes for the swings.
void updateSwingVolumes()
{
    // Non-linear swing strength for swing volume/ducking
    swingState.swingStrength = powf(swingState.swingStrength, cfg.motion.swing_strength_exponent); // Exponentially scale the swing strength

    float highWeight = cfg.sound.hl_swing_volume * swingState.swingStrength * swingState.pitchLowHiLerp;
    float lowWeight = cfg.sound.hl_swing_volume * swingState.swingStrength * (1.0f - swingState.pitchLowHiLerp);
    float idleWeight = cfg.sound.idle_volume * (1.0f - swingState.swingStrength * cfg.sound.max_hum_ducking); // Idle volume is reduced by the swing strength, but never below (1 - maxHumDucking)

    wav[WAV_SWING_HIGH].volume = highWeight; // Set the volume for the high swing sound
    wav[WAV_SWING_LOW].volume = lowWeight;   // Set the volume for the low swing sound
    wav[WAV_IDLE].volume = idleWeight;       // sets idle volume according to swingStrength, which is non-linear (maxHumDucking is a constant that defines the maximum hum ducking volume)

    // Play the swing sounds only when the volume is greater than volumeThresh
    bool highWasPlaying = wav[WAV_SWING_HIGH].playing;
    bool lowWasPlaying = wav[WAV_SWING_LOW].playing;
    wav[WAV_SWING_HIGH].playing = (highWeight > cfg.sound.volume_threshold);
    wav[WAV_SWING_LOW].playing = (lowWeight > cfg.sound.volume_threshold);
    // Audio diagnostics: hard on/off gate transitions are potential click sources
    if (wav[WAV_SWING_HIGH].playing != highWasPlaying || wav[WAV_SWING_LOW].playing != lowWasPlaying)
        audioDiagGateFlip();

    // Debug output
    // if (debugEnabled)
    // {
    //     float debugMsgs[6] = {swingState.swingStrength, highWeight, lowWeight, swingState.pitchLerp, swingState.pitchLowHiLerp, idleWeight};
    //     uint8_t debugMsgCount = sizeof(debugMsgs) / sizeof(debugMsgs[0]);
    //     debugSmoothSwing(debugMsgs, debugMsgCount);
    // }
}

// ==== CLASH ====
// This function handles the clash sound, which is played when the saber collides with something.
// Clash recognition is based on the acceleration of the saber.
void handleClash(const Vector &accel)
{
    static unsigned long lastClashTime = 0; // Timestamp of the last clash
    unsigned long currentTime = millis();   // Current time in milliseconds

    float totalAccel = accel.magnitude(); // Compute the total acceleration
    if (totalAccel > cfg.motion.clash_threshold && (currentTime - lastClashTime) > cfg.timing.clash_dead_time)
    {
        // When the acceleration exceeds the threshold and enough time has passed since the last clash
        if (outputSerial)
            Serial.println("Clash detected.");

        randomClash(); // Play a random clash sound
        // restartWav(WAV_SPECIAL); // Restarts the start/stop sound
        clash = true;

        lastClashTime = currentTime; // Update the timestamp of the last clash
    }
}

// ==== STAB ====
// This function handles the stab sound, which is played when the saber is accelerated along the blade direction.
// Stab recognition is based on the acceleration along the blade (y-axis) of the saber.
void handleStab(float accel_y) // accel_y is the acceleration along the blade, given in m/s^2
{
    static unsigned long lastTriggerTime = 0;
    unsigned long currentTime = millis();

    if (accel_y >= cfg.motion.stab_threshold && (currentTime - lastTriggerTime) >= cfg.timing.stab_dead_time)
    {
        // When the y-acceleration exceeds the threshold and enough time has passed since the last stab
        if (outputSerial)
            Serial.println("Stab detected.");

        randomStab(); // Choose a different sound

        lastTriggerTime = currentTime;
    }
}

// ==== Hyswing / ACCENT SWING ====
// This function handles the hysteresis swing sound, which is played when the saber is swung with a certain threshold.
// Hyswing recognition is based on the gyro data of the saber.
void handleAccentSwing(float gyro_deg)
{
    static unsigned long lastTriggerTime = 0;
    unsigned long currentTime = millis();

    if (gyro_deg >= cfg.motion.hyswing_threshold && (currentTime - lastTriggerTime) >= cfg.timing.hyswing_dead_time)
    {
        // When the gyro rotation exceeds the threshold and enough time has passed since the last hyswing
        if (outputSerial)
            Serial.println("Hyswing detected.");

        randomHyswing(); // Choose a different sound

        lastTriggerTime = currentTime;
    }
}
