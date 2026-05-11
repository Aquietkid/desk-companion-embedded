// wav_writer.h
#pragma once
#include <stdint.h>

struct WAVHeader
{
    // RIFF chunk
    char riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t chunkSize = 0xFFFFFFFF; // unknown size for streaming
    char wave[4] = {'W', 'A', 'V', 'E'};
    // fmt chunk
    char fmt[4] = {'f', 'm', 't', ' '};
    uint32_t fmtSize = 16;
    uint16_t audioFormat = 1;    // PCM
    uint16_t numChannels = 1;    // mono
    uint32_t sampleRate = 16000; // your mic rate
    uint32_t byteRate = 32000;   // sampleRate * numChannels * bitsPerSample/8
    uint16_t blockAlign = 2;     // numChannels * bitsPerSample/8
    uint16_t bitsPerSample = 16;
    // data chunk
    char data[4] = {'d', 'a', 't', 'a'};
    uint32_t dataSize = 0xFFFFFFFF; // unknown size for streaming
} __attribute__((packed));