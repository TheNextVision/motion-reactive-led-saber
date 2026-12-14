/*
This is the complete code for the lightsaber.
Core elements are:
  - SmoothSwing
  - I2S audio mixing
  - SD card support
  - IMU sensor evaluation
  - WLED light control
  - Power saving management.

[UNDER DEVELOPMENT] - This code is still under development. Not all features are implemented yet.
*/

// ==== INCLUDES ====
#include <Arduino.h>    // Standard Arduino library
#include <Wire.h>       // I2C library
#include "mpu6500.h"    // MPU6500 library
#include "SD.h"         // SD Card library, usually part of the standard install
#include "driver/i2s.h" // Library of I2S routines, comes with ESP32 standard install
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// ==== OWN INCLUDES ====
#include "config.h"
#include "error.h"
#include "system.h"
#include "i2s_config.h"
#include "imu.h"
#include "audio.h"
#include "mixer_control.h"
#include "sdcard.h"
#include "sound_selector.h"
#include "swing.h"
#include "button_actions.h"
#include "blade_control.h"
#include "app_mode.h"
#include "app_profiles.h"
#include "runtime_diagnostics.h"

// === Multicore / Task Handling ===
TaskHandle_t taskBladeHandle = NULL;
// TaskHandle_t task2_handle = NULL;

// ==== INTERRUPT ====
volatile bool btnHeld = false;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// ISR for the button
void IRAM_ATTR handleButtonInterrupt()
{
  static uint32_t lastInterruptTime = 0;
  uint32_t now = xTaskGetTickCountFromISR();
  if (now - lastInterruptTime > 100)
  { // 100 ticks = 100 ms debounce time (1 kHz FreeRTOS tick)
    portENTER_CRITICAL_ISR(&mux);
    btnHeld = true;
    portEXIT_CRITICAL_ISR(&mux);
    lastInterruptTime = now;
  }
}

// ==== GLOBAL VARIABLES AND OBJECTS ====
// mostly saved in config files and in files where needed

// ==== Main logic ====
// ==== SETUP ====
void setup()
{
  pinMode(ENABLE_PIN, OUTPUT);    // Pin to enable the buck converter
  digitalWrite(ENABLE_PIN, HIGH); // Enable the buck converter immediately after program start
  runtimeDiagnosticsBegin(); // Power latch is secured before reading diagnostics.
  turnSystemOn();                 // Enable the system by setting ENABLE_PIN to HIGH

  // Debug-WLED initialization
  initDebugWLED();

  Wire.begin(I2C_SDA, I2C_SCL); // Start the I2C bus
  Wire.setClock(400000);
  imuSetup(); // Setup the IMU

  runtimeDiagnosticsMark(2);
  sdCardInit();
  runtimeDiagnosticsMark(3);

  i2s_driver_install(i2s_num, &i2s_config, 0, NULL);
  i2s_set_pin(i2s_num, &pin_config);

  scanFonts(DEFAULT_PATH); // Scan the SD card for available sound fonts
  appProfilesBegin();     // Optional app overrides; legacy font configs remain untouched
  setFirstFont();          // Build the initial paths for the wav files
  appModeSetup();

  wav[WAV_STARTSTOP].volume = 0.5; // Start/Stop volume
  wav[WAV_IDLE].repeat = true;     // Idle loop
  wav[WAV_IDLE].playing = false;   // Idle starts only after startup
  wav[WAV_SWING_HIGH].repeat = true;
  wav[WAV_SWING_HIGH].playing = false;
  wav[WAV_SWING_LOW].repeat = true;
  wav[WAV_SWING_LOW].playing = false;
  wav[WAV_SPECIAL].volume = cfg.sound.special_volume;

  startupTime = millis();

  randomSeedIMU(); // Use IMU data to seed the random number generator

  // Enable the button interrupt
  attachInterrupt(digitalPinToInterrupt(Btn_PIN), handleButtonInterrupt, FALLING);

  // Serial.println("CPU-Frequency: " + String(ESP.getCpuFreqMHz()) + " MHz");
  // setCpuFrequencyMhz(240); // Set CPU frequency to 240 MHz

  // Create the blade task and pin it to core 0
  xTaskCreatePinnedToCore(
      taskBlade,         // Task function
      "Blade Task",       // Name of the task
      4096,               // Stack size in BYTES (ESP-IDF expects bytes, not words)
      NULL,               // Task parameters
      1,                  // Priority (the higher the more important, 1 is the lowest priority)
      &taskBladeHandle, // Pointer to the task handle
      0                   // Core-ID (0 = Core 0, 1 = Core 1)
  );

  Serial.println("Setup completed, starting main loop...");
}

// ==== MAIN LOOP (running on Core 1) ====
void loop()
{
  handleButtonEvent();      // Check if the button is pressed
  handleBtnPressDuration(); // Handle the button press duration

  static unsigned long lastMicros = 0;
  unsigned long nowMicros = micros(); // Get the current time in microseconds

  float dt = (nowMicros - lastMicros) / 1e6f; // time difference in seconds
  lastMicros = nowMicros;

  // Clamp dt: on the very first loop iteration lastMicros is 0 (dt = uptime), and after
  // any stall (e.g. blocking i2s_write or slow SD access) dt would be huge. Integrating
  // such a dt into the total rotation would make the pitch transition logic jump.
  // A normal loop cycle takes a few milliseconds; anything above 0.1 s is a stall, not motion.
  if (dt > 0.1f)
      dt = 0.1f;

  appModeLoop();
  if (appModeActive())
  {
    // Preserve the existing audio pump; stopped channels produce silence.
    // Gestures and font switching stay paused until the network task has stopped.
    playWavs();
    vTaskDelay(pdMS_TO_TICKS(1));
    return;
  }

  switch (saberActive)
  {
  case true:
    if (cfg.effects.smooth_swing)
      if (handleSmoothSwing(dt)) // Calculate the smooth swing audio
        break;                   // If a twist is detected, skip the rest of the loop
    handleIdleStart();
    handleIdleFadeIn();
    break;
  case false:
    if (blinkBtnLEDenable)
      blinkButtonLED();
    if (!appModeBlocksGestures() && imu.Read())
      if (checkTwist(imu.gyro_y_radps())) // when twisting the saber...
      {
        if (digitalRead(Btn_PIN) == LOW) // ...if the button is pressed..
          previousFont();                // ..go to the previous font
        else                             // if the button is not pressed..
          nextFont();                    // ..go to the next font
      }
      else if (digitalRead(Btn_PIN) == HIGH && checkForwardMotion(imu.accel_y_mps2())) // Do not ignite during a held-button app activation.
      {
        turnSaberOn();
        break;
      }

    handleStopAndIdleFadeOut();
    handleIdleFadeOut();
    break;
  }

  playWavs();
}
