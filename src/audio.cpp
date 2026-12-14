#include "audio.h"

#include "config.h"
#include "i2s_config.h"
#include "sdcard.h"

WavData wav[NUM_WAVS]; // Array containing the WavData objects

// Prints a WAV error including the file name
static void printWavError(const char *fileName, const char *Message)
{
    if (fileName && *fileName)
    {
        Serial.print(fileName);
        Serial.print(": ");
    }
    Serial.println(Message);
}

// Finds the offset and size of the 'data' chunk by walking the RIFF chunk list.
// This also works for files with additional chunks (LIST/INFO/METADATA ...) whose
// audio data does not start at offset 44. Returns false if no 'data' chunk is found.
static bool findDataChunk(File &wavFile, uint32_t &dataOffset, uint32_t &dataSize)
{
    wavFile.seek(12); // The chunk list starts right after the 12-byte RIFF/WAVE header

    while (wavFile.available() >= 8)
    {
        char chunkID[4];
        uint32_t chunkSize;

        if (wavFile.read((byte *)chunkID, 4) != 4)
            return false;
        if (wavFile.read((byte *)&chunkSize, 4) != 4)
            return false;

        if (memcmp(chunkID, "data", 4) == 0)
        {
            // Clamp chunkSize to the actual file length (some encoders write oversized values)
            uint32_t position = wavFile.position();
            uint32_t remaining = (position < wavFile.size()) ? (wavFile.size() - position) : 0;
            dataOffset = position;
            dataSize = (chunkSize < remaining) ? chunkSize : remaining;
            wavFile.seek(dataOffset); // position the file pointer at the audio data
            return true;
        }

        // Skip the chunk (chunks are padded to even byte boundaries)
        wavFile.seek(wavFile.position() + chunkSize + (chunkSize & 1));
    }

    return false;
}

// Rewinds to the start of the audio data (repeat) or stops playback.
// Returns true = playback continues, false = stopped.
static bool rewindOrStop(WavData *wav)
{
    if (wav->repeat && wav->dataSize > 0 && wav->wavFile.seek(wav->dataOffset))
    {
        wav->totalBytesRead = 0;
        wav->lastNumBytesRead = 0;
        return true;
    }

    wav->playing = false; // no repeat, no data or failed seek --> stop cleanly
    wav->lastNumBytesRead = 0; // a stopped channel must not define the I2S output length
    return false;
}

void restartWav(uint8_t wavIndex, bool startPlaying)
{
    if (wavIndex >= NUM_WAVS)
    {
        Serial.println("Invalid WAV index.");
        return;
    }

    wav[wavIndex].totalBytesRead = 0;
    wav[wavIndex].lastNumBytesRead = 0;
    wav[wavIndex].wavFile.seek(wav[wavIndex].dataOffset); // position the file pointer at the start of the audio data
    if (startPlaying)
        wav[wavIndex].playing = true; // Restart playback
    else
        wav[wavIndex].playing = false; // Stop playback
}

void closeAllWavFiles()
{
    for (int i = 0; i < NUM_WAVS; i++)
    {
        if (wav[i].wavFile)
        {                            // Check whether the file is open
            wav[i].wavFile.close(); // Close the file
            // A closed file must never keep the playing flag set: the mixer would keep
            // looping the stale content of the RAM buffer (constant lastNumBytesRead)
            // as an endless hum, because nothing re-opens this channel until the next
            // state change. Stop the channel and clear its counters instead.
            wav[i].playing = false;
            wav[i].lastNumBytesRead = 0;
            wav[i].totalBytesRead = 0;
            Serial.print("WAV file closed: index ");
            Serial.println(i);
        }
    }
}

// ==== Audio diagnostics (enable via debugAudioInstrumentation in config.h) ====
// Non-intrusive counters for the crackle hunt: SD read jitter (short reads, max read
// duration, period between mixer cycles), loop wraps and clipping events. The counter
// increments are cheap; Serial output only happens if BOTH debugAudioInstrumentation and
// outputSerial are true, one line every 2 s. Note: the Serial print itself inflates
// exactly one mixer cycle, so a single max outlier per log line is expected.
static uint32_t diagWraps = 0;      // seamless loop wrap refills executed
static uint32_t diagShortReads = 0; // SD reads returning fewer bytes than requested (jitter indicator!)
static uint32_t diagReadFail = 0;   // SD read errors (channel stopped)
static uint32_t diagClips = 0;      // mixed samples clamped at full scale (after master volume)
static uint32_t diagGates = 0;      // swing channel on/off gate flips (potential clicks at swing start/end)

void audioDiagGateFlip() { diagGates++; }

static void audioDiagReadPhase(uint32_t durationUs)
{
    static uint32_t cycles = 0, sumUs = 0, maxUs = 0, maxPeriodUs = 0, lastEnd = 0, lastPrint = 0;

    uint32_t now = micros();
    if (lastEnd != 0)
    {
        uint32_t period = now - lastEnd;
        if (period > maxPeriodUs)
            maxPeriodUs = period;
    }
    lastEnd = now;

    cycles++;
    sumUs += durationUs;
    if (durationUs > maxUs)
        maxUs = durationUs;

    if (debugAudioInstrumentation && outputSerial && now - lastPrint > 2000000UL)
    {
        lastPrint = now;
        Serial.printf("[AudioDiag] cyc=%u rdMax=%uus rdAvg=%uus periodMax=%uus wraps=%u short=%u fail=%u clips=%u gates=%u\n",
                      cycles, maxUs, cycles ? sumUs / cycles : 0, maxPeriodUs,
                      diagWraps, diagShortReads, diagReadFail, diagClips, diagGates);
        cycles = 0;
        sumUs = 0;
        maxUs = 0;
        maxPeriodUs = 0;
        diagWraps = 0;
        diagShortReads = 0;
        diagReadFail = 0;
        diagClips = 0;
        diagGates = 0;
    }
}

void playWavs()
{
    static bool readingFile = true;                   // True if reading files from SD. false if filling I2S buffer
    static byte samples[NUM_BYTES_TO_READ_FROM_FILE]; // Memory allocated to store the data read in from the wav files
    static uint16_t bytesReadFromFile;                // Bytes produced by the mixer for this block

    if (readingFile) // Read next chunk of data in from files
    {
        uint32_t phaseStart = micros();
        readFiles(); // Read data into the wavs own buffers
        bytesReadFromFile = mixWavs(samples, NUM_BYTES_TO_READ_FROM_FILE); // Mix the samples together (always a full block, padding is silence)
        audioDiagReadPhase(micros() - phaseStart);
        readingFile = false; // Switch to sending the buffer to the I2S
    }
    else
        readingFile = fillI2SBuffer(samples, bytesReadFromFile); // We keep calling this routine until it returns true, at which point
                                                                 // this will swap us back to Reading the next block of data from the file.
                                                                 // Reading true means it has managed to push all the data to the I2S
                                                                 // Handler, false means there still more to do and you should call this
                                                                 // routine again and again until it returns true.
}

uint16_t mixWavs(byte *samples, uint16_t bufferBytes)
{
    // Mix all playing wavs together. ALWAYS returns a full block of bufferBytes
    // (silence-padded): identical block sizes on every channel and every I2S write
    // aligned to whole DMA buffers.

    uint16_t wavIdx[NUM_WAVS] = {0};
    float sample;
    uint16_t i = 0;
    uint16_t mixedBytes = 0;

    // Output length is derived from PLAYING channels only: lastNumBytesRead of stopped
    // channels is stale and must never define how much data goes to the I2S. (It used
    // to: after the last channel stopped, the mixer kept sending maxBytesInBuffer bytes
    // per cycle with only the first sample zeroed - the remainder was stale RAM content,
    // a faint endless loop of the final mix that stayed audible until the next font
    // change closed the files. Previously masked by the removed global-volume second
    // pass, which multiplied the stale bytes towards zero on every cycle.)
    for (int w = 0; w < NUM_WAVS; w++)
        if (wav[w].playing && wav[w].lastNumBytesRead > mixedBytes)
            mixedBytes = wav[w].lastNumBytesRead;

    if (mixedBytes == 0)
    {
        // Nothing is playing: feed a full block of digital silence. The I2S DMA
        // recirculates the last sent buffers, so without this the last real mix would
        // keep looping audibly after the final channel stops.
        memset(samples, 0, bufferBytes);
        return bufferBytes;
    }

    // Clamp the mixed region to the output buffer, then zero the rest so the block
    // always ends in clean silence instead of stale data.
    uint16_t maxBytesInBuffer = mixedBytes;
    if (maxBytesInBuffer > bufferBytes)
        maxBytesInBuffer = bufferBytes;
    memset(samples, 0, bufferBytes);

    // Snap the start volume of every (re)started channel to zero: a freshly started
    // channel is ramped up from silence, not from whatever volume it had in its
    // previous incarnation (e.g. after a hard gate-off).
    for (int w = 0; w < NUM_WAVS; w++)
    {
        if (wav[w].playing && !wav[w].wasPlaying)
            wav[w].prevVolume = 0.0f;
        wav[w].wasPlaying = wav[w].playing;
    }

    while (true)
    {
        bool anyActive = false;
        float progress = (float)i / (float)maxBytesInBuffer;
        sample = 0.0f;

        for (int w = 0; w < NUM_WAVS; w++)
        {
            if (wav[w].playing && wavIdx[w] < wav[w].lastNumBytesRead)
            {
                // Linear volume ramp across the whole block. Volume changes between
                // blocks (the swing volume moves every cycle) and the final block of a
                // one-shot sound otherwise produce amplitude steps at block boundaries
                // - audible as zipper-style crackling whenever the swing volume moves
                // quickly (font-dependent, since it depends on the loudness of the
                // swing files). Ramp targets: 0 for the final block of a non-repeating
                // sound (smooth fade-out at EOF), the channel volume otherwise.
                bool finalBlock = (wav[w].totalBytesRead >= wav[w].dataSize) && !wav[w].repeat;
                float targetVolume = finalBlock ? 0.0f : wav[w].volume;
                float channelVolume = wav[w].prevVolume + (targetVolume - wav[w].prevVolume) * progress;

                // Accumulate in the float domain: per-channel volumes are floats anyway,
                // and this keeps the headroom until AFTER the master volume is applied.
                sample += (float)(*((int16_t *)(wav[w].samples + wavIdx[w]))) * channelVolume;
                wavIdx[w] += 2;
                anyActive = true;
            }
        }

        // Master volume BEFORE saturation: with the previous order (saturate the channel
        // sum, then apply global_volume in a second pass) any overflow was hard-clipped
        // at full scale regardless of the configured master volume, so lowering the
        // volume could not remove the resulting distortion (audible as crackling on
        // loudly mastered fonts during loud passages).
        sample *= cfg.sound.global_volume;

        int32_t mixed = (int32_t)sample;
        if (mixed > 32767)
        {
            mixed = 32767;
            diagClips++;
        }
        else if (mixed < -32768)
        {
            mixed = -32768;
            diagClips++;
        }

        *((int16_t *)(samples + i)) = (int16_t)mixed;
        i += 2;

        if (!anyActive || i >= maxBytesInBuffer)
            break;
    }

    // The ramp ends exactly at each channel's target: the volume for still-playing
    // channels, 0 for channels that ended within this block (final-block fade).
    for (int w = 0; w < NUM_WAVS; w++)
        wav[w].prevVolume = wav[w].playing ? wav[w].volume : 0.0f;

    return bufferBytes; // always a full, silence-padded block
}

bool initWavFile(uint8_t type, bool startPlaying) // as type the WAV_XXX enums are used
{
    if (!loadWavFileHeader(wavFiles[type], &wav[type]))
    {
        if (outputSerial)
            Serial.print("\nError loading wav file: "), Serial.println(wavFiles[type]);
        return false;
    }
    else if (outputSerial)
        Serial.print("Loaded: "), Serial.println(wavFiles[type]); // Debug output to see which files are loaded

    restartWav(type, startPlaying); // reset the wav file to start from the beginning
    return true;
}

void readFiles()
{
    for (int i = 0; i < NUM_WAVS; ++i)
        if (wav[i].playing)
            readFile(&wav[i]);
}

void readFile(WavData *wav)
{
    // Called exactly once per mix cycle and refills the buffer every time.
    // The buffer is consumed in mixWavs() (wavIdx advances up to lastNumBytesRead).

    if (wav == nullptr || wav->wavFile == false) // invalid struct/file
    {
        // Stop the channel and drop the stale byte count: with playing=true and a
        // non-zero lastNumBytesRead the mixer would loop the outdated RAM buffer
        // content forever (constant hum) because nothing re-opens this file.
        if (wav != nullptr)
        {
            wav->playing = false;
            wav->lastNumBytesRead = 0;
        }
        return;
    }

    if (wav->totalBytesRead >= wav->dataSize) // all data played --> loop or stop
    {
        if (!rewindOrStop(wav))
            return;
    }

    uint32_t bytesRemaining = wav->dataSize - wav->totalBytesRead;
    uint16_t numBytesToRead = (bytesRemaining < (uint32_t)NUM_BYTES_TO_READ_FROM_FILE)
                                  ? (uint16_t)bytesRemaining
                                  : (uint16_t)NUM_BYTES_TO_READ_FROM_FILE;

    if (numBytesToRead == 0) // file contains no valid audio data
    {
        rewindOrStop(wav);
        return;
    }

    // Keep reading until the block is full, the file ends or the card errors out.
    // A single short read (the SD controller returning fewer bytes than requested
    // WITHOUT being at the end of the file) used to be accepted as-is: the mixer then
    // produced a short block and this channel dropped out for the remainder of the
    // block - an audible gap with an abrupt amplitude step (a click). During swings
    // three channels are read per cycle instead of one, tripling the SD load exactly
    // when crackling was heard. Retrying here turns a controller hiccup into a
    // slightly longer read instead (tracking [42]).
    uint16_t filled = 0;
    while (filled < numBytesToRead)
    {
        int bytesRead = wav->wavFile.read(wav->samples + filled, numBytesToRead - filled);

        if (bytesRead <= 0) // read error (e.g. card removed/too slow) --> stop cleanly instead of stalling/endless loop
        {
            if (filled == 0)
            {
                wav->playing = false;
                wav->lastNumBytesRead = 0;
                diagReadFail++;
                if (outputSerial)
                    printWavError(nullptr, "WAV read error - playback stopped.");
                return;
            }
            diagShortReads++; // delivered less than requested: SD read jitter indicator
            break;            // keep what we have (tail is zeroed in mixWavs)
        }

        if (bytesRead < (int)(numBytesToRead - filled))
            diagShortReads++; // delivered less than requested: SD read jitter indicator

        filled += (uint16_t)bytesRead;
    }

    // Only the bytes actually read are valid (short reads at EOF included):
    // this prevents the mixer from blending garbage from stale buffer contents.
    wav->lastNumBytesRead = filled;
    wav->totalBytesRead += (uint32_t)filled;

    // Seamless loop wrap: repeating files (idle/hum + both swing channels) whose length
    // is not a multiple of the block size used to deliver a short remainder block once
    // per loop pass. The mixer fills the rest of that block from the other channels
    // only, so this channel dropped out for up to ~10 ms with an abrupt amplitude step
    // - a periodic click/crackle, most audible in the loud swing loops. For repeating
    // files, fill the remainder of the block directly from the start of the loop so
    // every delivered block is full and the loop point stays sample-continuous.
    if (wav->repeat && filled < NUM_BYTES_TO_READ_FROM_FILE)
    {
        while (filled < NUM_BYTES_TO_READ_FROM_FILE)
        {
            if (!wav->wavFile.seek(wav->dataOffset)) // seek to the loop start failed
                break;                               // deliver what we have (short block, as before)

            uint16_t need = NUM_BYTES_TO_READ_FROM_FILE - filled;
            uint16_t toRead = (wav->dataSize < (uint32_t)need) ? (uint16_t)wav->dataSize : need;
            if (toRead == 0)
                break;

            int wrapped = wav->wavFile.read(wav->samples + filled, toRead);
            if (wrapped <= 0)
                break; // read error at the loop point: deliver what we have

            if ((uint16_t)wrapped < toRead)
                diagShortReads++;

            filled += (uint16_t)wrapped;
            wav->totalBytesRead = (uint32_t)wrapped; // position inside the NEW loop pass
        }
        wav->lastNumBytesRead = filled;
        diagWraps++;
    }
}

bool loadWavFileHeader(const String &fileName, WavData *wav)
{
    // Close the old file if it is still open
    if (wav->wavFile)
        wav->wavFile.close();

    WavHeaderData wavHeader = {}; // zeroed so truncated/corrupt files do not validate garbage

    wav->wavFile = SD.open(fileName); // Open the wav file
    if (wav->wavFile == false)
    {
        Serial.print("Could not open :");
        Serial.println(fileName);
        return false;
    }

    wav->wavFile.read((byte *)&wavHeader, 44); // read the RIFF header + 'fmt ' chunk (for format validation only)

    if (!validWavData(&wavHeader, fileName.c_str()))
    {
        wav->wavFile.close(); // do not leave an invalid file open
        return false;
    }

    // Determine the position of the 'data' chunk (not every WAV has an exact 44-byte header)
    uint32_t dataOffset = 0;
    uint32_t dataSize = 0;
    if (!findDataChunk(wav->wavFile, dataOffset, dataSize))
    {
        printWavError(fileName.c_str(), "Invalid data - data chunk not found");
        wav->wavFile.close();
        return false;
    }

    wav->dataOffset = dataOffset; // remember the offset so seek() returns here when looping
    wav->dataSize = dataSize;
    return true;
}

bool fillI2SBuffer(byte *samples, uint16_t bytesInBuffer)
{
    // Writes bytes to buffer, returns true if all bytes sent else false, keeps track itself of how many left
    // to write, so just keep calling this routine until returns true to know they've all been written, then
    // you can re-fill the buffer

    size_t bytesWritten;           // Returned by the I2S write routine,
    static uint16_t bufferIdx = 0; // Current pos of buffer to output next
    uint8_t *dataPtr;              // Point to next data to send to I2S
    uint16_t bytesToSend;          // Number of bytes to send to I2S

    // To make the code eaier to understand I'm using to variables to some calculations, normally I'd write this calcs
    // directly into the line of code where they belong, but this make it easier to understand what's happening

    dataPtr = samples + bufferIdx;                              // Set address to next byte in buffer to send out
    bytesToSend = bytesInBuffer - bufferIdx;                    // This is amount to send (total less what we've already sent)
    i2s_write(i2s_num, dataPtr, bytesToSend, &bytesWritten, 1); // Send the bytes, wait 1 RTOS tick to complete
    bufferIdx += bytesWritten;                                  // increasue by number of bytes actually written

    if (bufferIdx >= bytesInBuffer)
    {
        // sent out all bytes in buffer, reset and return true to indicate this
        bufferIdx = 0;
        return true;
    }
    else
        return false; // Still more data to send to I2S so return false to indicate this
}

bool validWavData(WavHeaderData *wav, const char *fileName)
{
    // The format is strictly enforced: WAV PCM 16-bit, 22050 Hz, stereo.
    // Non-conforming files are rejected at load time --> no wrong-speed audio, no crackling.

    if (memcmp(wav->riffSectionID, "RIFF", 4) != 0)
    {
        printWavError(fileName, "Invalid data - Not RIFF format");
        return false;
    }
    if (memcmp(wav->riffFormat, "WAVE", 4) != 0)
    {
        printWavError(fileName, "Invalid data - Not Wave file");
        return false;
    }
    if (memcmp(wav->formatSectionID, "fmt", 3) != 0)
    {
        printWavError(fileName, "Invalid data - No format section found");
        return false;
    }
    if (wav->formatID != 1)
    {
        printWavError(fileName, "Invalid data - format Id must be 1 (uncompressed PCM)");
        return false;
    }
    if (wav->formatSize < 16)
    {
        printWavError(fileName, "Invalid data - format section size must be at least 16.");
        return false;
    }
    if (wav->numChannels != WAV_PCM_CHANNELS)
    {
        printWavError(fileName, "Invalid data - only stereo (2 channels) permitted.");
        return false;
    }
    if (wav->sampleRate != WAV_SAMPLE_RATE)
    {
        printWavError(fileName, "Invalid data - sample rate must be 22050 Hz.");
        return false;
    }
    if (wav->bitsPerSample != WAV_PCM_BITS_PER_SAMPLE)
    {
        printWavError(fileName, "Invalid data - only 16 bits per sample permitted.");
        return false;
    }
    // The 'data' chunk is located separately via the chunk walk (findDataChunk), because in files
    // with extra chunks (LIST/INFO/...) it does NOT directly follow the fmt block.
    return true;
}

void dumpWavHeader(WavHeaderData *wav)
{
    if (memcmp(wav->riffSectionID, "RIFF", 4) != 0)
    {
        Serial.print("Not a RIFF format file - ");
        printData(wav->riffSectionID, 4);
        return;
    }
    if (memcmp(wav->riffFormat, "WAVE", 4) != 0)
    {
        Serial.print("Not a WAVE file - ");
        printData(wav->riffFormat, 4);
        return;
    }
    if (memcmp(wav->formatSectionID, "fmt", 3) != 0)
    {
        Serial.print("fmt ID not present - ");
        printData(wav->formatSectionID, 3);
        return;
    }
    if (memcmp(wav->dataSectionID, "data", 4) != 0)
    {
        Serial.print("data ID not present - ");
        printData(wav->dataSectionID, 4);
        return;
    }
    // All looks good, dump the data
    Serial.print("Total size :");
    Serial.println(wav->Size);
    Serial.print("Format section size :");
    Serial.println(wav->formatSize);
    Serial.print("Wave format :");
    Serial.println(wav->formatID);
    Serial.print("Channels :");
    Serial.println(wav->numChannels);
    Serial.print("Sample Rate :");
    Serial.println(wav->sampleRate);
    Serial.print("Byte Rate :");
    Serial.println(wav->byteRate);
    Serial.print("Block Align :");
    Serial.println(wav->blockAlign);
    Serial.print("Bits Per Sample :");
    Serial.println(wav->bitsPerSample);
    Serial.print("Data Size :");
    Serial.println(wav->dataSize);
}

void printData(const char *Data, uint8_t numBytes)
{
    for (uint8_t i = 0; i < numBytes; i++)
        Serial.print(Data[i]);
    Serial.println();
}