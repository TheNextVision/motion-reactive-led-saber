#pragma once

#include "config.h"

#include "driver/i2s.h"

 const i2s_port_t i2s_num = I2S_NUM_0;

//  I2S configuration
const i2s_config_t i2s_config =
    {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = WAV_SAMPLE_RATE, // Must match the WAV format of the sound files (config.h / docs/SD_CARD.md)
                                        // The validation in audio.cpp rejects non-conforming files at load time
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = (i2s_comm_format_t)(I2S_COMM_FORMAT_STAND_I2S),
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1, // high interrupt priority
        .dma_buf_count = 12,                      // 12 buffers x 1024 bytes (256 stereo frames, 16 bit) = ~140 ms total.
        .dma_buf_len = 256,                       // 256 frames = 1024 bytes per buffer = ~11.6 ms each.
                                                  // The chain runs essentially full in steady state (it doubles as the
                                                  // audio latency for newly triggered sounds), so the count IS the stall
                                                  // budget: SD pair changes stall the loop for up to ~127 ms ([AudioDiag]
                                                  // periodMax) and slow fill phases up to ~33 ms exceed one buffer's
                                                  // 11.6 ms - with 8 buffers (~93 ms) both were borderline and audible as
                                                  // clicks/crackle. 12 buffers give ~140 ms headroom for both.
        .use_apll = 0,
        .tx_desc_auto_clear = true,
        .fixed_mclk = -1};

// These are the physical wiring connections to our I2S decoder board/chip from the esp32, there are other connections
// required for the chips mentioned at the top (but not to the ESP32), please visit the page mentioned at the top for
// further information regarding these other connections.
const i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK_AMP,       // The bit clock connectiom, goes to pin 27 of ESP32
    .ws_io_num = I2S_WS_AMP,         // Word select, also known as word select or left right clock
    .data_out_num = I2S_SD_AMP,      // Data out from the ESP32, connect to DIN on 38357A
    .data_in_num = I2S_PIN_NO_CHANGE // we are not interested in I2S data into the ESP32
};