#pragma once

#include <Arduino.h>
#include <SD.h>

// wav File reading
// How many bytes to read from each wav file per mixer cycle (= the mix block sent to
// the I2S). Keep this a whole multiple of the DMA buffer size (dma_buf_len frames *
// 4 bytes stereo 16-bit = 1024 bytes, see i2s_config.h): the I2S driver consumes whole
// DMA buffers, and every channel must deliver the same block the mixer sends - a
// channel running dry mid-block drops out audibly. 2048 bytes = 2 DMA buffers =
// ~46.4 ms per cycle: halves the SD load frequency and doubles the loop-stall reserve
// ([AudioDiag] showed SD/mix phases of 20-33 ms with only ~23 ms per DMA buffer).
#define NUM_BYTES_TO_READ_FROM_FILE 2048
// Unified WAV target format constants (WAV_SAMPLE_RATE, WAV_PCM_BITS_PER_SAMPLE, WAV_PCM_CHANNELS): see config.h

#define NUM_WAVS 5

struct WavHeaderData
{
    //   RIFF Section
    char riffSectionID[4]; // Letters "RIFF"
    uint32_t Size;         // Size of entire file less 8
    char riffFormat[4];    // Letters "WAVE"

    //   Format Section
    char formatSectionID[4]; // letters "fmt"
    uint32_t formatSize;     // Size of format section less 8
    uint16_t formatID;       // 1=uncompressed PCM
    uint16_t numChannels;    // 1=mono,2=stereo
    uint32_t sampleRate;     // 44100, 16000, 8000 etc.
    uint32_t byteRate;       // =sampleRate * Channels * (bitsPerSample/8)
    uint16_t blockAlign;     // =Channels * (bitsPerSample/8)
    uint16_t bitsPerSample;  // 8,16,24 or 32

    // Data Section
    char dataSectionID[4]; // The letters "data"
    uint32_t dataSize;     // Size of the data that follows
};

// The data for one particular wav file
struct WavData
{
    File wavFile;                              // Object for accessing the opened wavfile
    uint32_t dataOffset = 44;                  // Offset of the 'data' chunk (determined by chunk walk, not fixed 44)
    uint32_t dataSize;                         // Size of wav file data
    bool playing = false;                      // Is file playing
    bool repeat = false;                       // If true, when wav ends, it will auto start again
    byte samples[NUM_BYTES_TO_READ_FROM_FILE]; // Buffer to store data red from file
    uint32_t totalBytesRead = 0;               // Number of bytes read from file so far
    uint16_t lastNumBytesRead = 0;             // Num bytes actually read from the wav file which will either be
                                               // NUM_BYTES_TO_READ_FROM_FILE or less than this if we are very
                                               // near the end of the file. i.e. we can't read beyond the file.
    float volume = 1.0;                        // volume level
    float prevVolume = 0.0f;                   // volume target of the last mixed block (start value for the per-block volume ramp)
    bool wasPlaying = false;                   // playing state during the last mixed block (detects channel (re)starts for the ramp)
};

extern WavData wav[NUM_WAVS];

// Prototype functions
bool initWavFile(uint8_t type, bool startPlaying = true);
void readFiles();
void readFile(WavData *wav);
bool loadWavFileHeader(const String &fileName, WavData *wav);
bool validWavData(WavHeaderData *wav, const char *fileName = nullptr);
void dumpWavHeader(WavHeaderData *wav);
void printData(const char *Data, uint8_t numBytes);
uint16_t mixWavs(byte *samples, uint16_t bufferBytes);
bool fillI2SBuffer(byte *samples, uint16_t bytesInBuffer);
void playWavs();
void audioDiagGateFlip(); // count a swing on/off gate flip (audio diagnostics)
void restartWav(uint8_t wavIndex, bool startPlaying = true);
void closeAllWavFiles(); // Close all wav files to free resources
void readFile(WavData *wav);
void readFiles();