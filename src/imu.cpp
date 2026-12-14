#include "imu.h"

#include <Arduino.h>
#include "mpu6500.h"

#include "config.h"
#include "error.h"

bfs::Mpu6500 imu;

void imuSetup()
{
    imu.Config(&Wire, bfs::Mpu6500::I2C_ADDR_PRIM); // I2C_ADDR_PRIM: 0x68   |   I2C_ADDR_SEC: 0x69
    // Initialize and configure IMU
    if (!imu.Begin()) // default Parameters: +/-16g, +/-2000dps, Sampling 1kHz, LowPassFilter 184Hz
    {
        Serial.print("Error initializing communication with IMU ");
        wledSetSolid(RgbColor(0, 0, 255)); // Display blue solid light to indicate error with IMU
        while (1)
        {
            handleErrorShutdown(); // Check for button press to shut down the system
            Serial.print(".");
            delay(100);
        } // Endless loop to halt execution
    }
    Serial.println("IMU initialized.");
    /*
    Set the sample rate divider
    Formula for sample rate (in Hz) = 1kHz / (1 + srd)
    With bool ConfigSrd(const uint8_t srd)
    */
    if (!imu.ConfigSrd(19)) // 1kHz / (1 + 19) = 50Hz
    {
        Serial.println("Error configuring SRD ");
        wledSetSolid(RgbColor(255, 0, 255)); // Display purple solid light to indicate error with SRD
        while (1)
        {
            handleErrorShutdown(); // Check for button press to shut down the system
            Serial.print(".");
            delay(100);
        } // Endless loop -> program will restart because of watchdog timer
    }
    Serial.println("SRD configured.");
}

void randomSeedIMU()
{
    if (!imu.Read())
    {
        Serial.println("Error reading IMU for random seed");
    }

    // Mix in esp_random() (hardware RNG): with the saber lying still, all gyro values
    // can be ~0 and an IMU-only seed would be deterministic (tracking [14]). The gyro
    // noise still contributes, esp_random() guarantees non-determinism - also when the
    // IMU read fails and all values are stale/zero.
    long seed = (long)((imu.gyro_x_radps() + imu.gyro_y_radps() + imu.gyro_z_radps()) * 1000000) ^ (long)esp_random();
    Serial.print("Random seed: ");
    Serial.println(seed);
    randomSeed(seed);
}

// ==== TWIST ====
// This function is called to check whether the saber is rotated fast around the axis pointing towards the blade
bool checkTwist(float twistGyro) // twistGyro given in rad/s
{
    static bool lastResult = false;          // this memory variable ensures the checkTwist function is only triggered once per swing
    static unsigned long lastSwitchTime = 0; // Timestamp of the last successful switch

    unsigned long currentTime = millis(); // Current time in milliseconds

    if (fabs(twistGyro) > cfg.motion.twist_threshold)
    {
        if (lastResult == true || currentTime - lastSwitchTime < cfg.timing.twist_dead_time)
            return false; // Only trigger on the rising edge and after the dead time

        // set memory if gyro is high / above threshold
        lastSwitchTime = currentTime;
        lastResult = true;
        return true;
    }

    // reset memory if gyro is low again
    lastResult = false;
    return false;
}

// ==== FORWARD MOTION ====
// This function checks if the saber is moved forward (acceleration along the blade direction) to ignite the saber.
bool checkForwardMotion(float accel) // accel is the acceleration given in m/s^2
{
    if (accel > cfg.motion.forward_motion_threshold)
    {
        if (outputSerial)
            Serial.println("Forward motion detected.");
        return true; // Forward motion detected
    }
    return false; // No forward motion detected
}