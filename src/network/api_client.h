#pragma once
#include <stdint.h>
#include <stddef.h>

/**
 * Sends PCM audio samples as a WAV file to the configured REST API.
 *
 * @param samples     Pointer to int32_t I2S samples (raw, right-shifted by 8 internally)
 * @param sampleCount Number of int32_t samples
 * @param sampleRate  Sample rate in Hz (e.g. 16000)
 * @return            HTTP status code, or -1 on connection failure
 */
int sendAudioToApi(const int16_t* samples, size_t sampleCount, uint32_t sampleRate);