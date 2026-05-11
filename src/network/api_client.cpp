#include "network/api_client.h"
#include "config/app_config.h"

#include <Arduino.h>
#include <esp_http_client.h>
#include <string.h>
#include <stdlib.h>

// ---------------------------------------------------------------------------
// WAV header
// ---------------------------------------------------------------------------
static void buildWavHeader(uint8_t *header, uint32_t numSamples, uint32_t sampleRate)
{
    const uint16_t numChannels = 1;
    const uint16_t bitsPerSample = 16;
    const uint32_t byteRate = sampleRate * numChannels * (bitsPerSample / 8);
    const uint16_t blockAlign = numChannels * (bitsPerSample / 8);
    const uint32_t dataSize = numSamples * sizeof(int16_t);
    const uint32_t chunkSize = 36 + dataSize;

    auto writeU16 = [&](int o, uint16_t v)
    { header[o]=v&0xFF; header[o+1]=(v>>8)&0xFF; };
    auto writeU32 = [&](int o, uint32_t v)
    { header[o]=v&0xFF; header[o+1]=(v>>8)&0xFF;
                                               header[o+2]=(v>>16)&0xFF; header[o+3]=(v>>24)&0xFF; };

    memcpy(header, "RIFF", 4);
    writeU32(4, chunkSize);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);
    writeU32(16, 16);
    writeU16(20, 1); // PCM
    writeU16(22, numChannels);
    writeU32(24, sampleRate);
    writeU32(28, byteRate);
    writeU16(32, blockAlign);
    writeU16(34, bitsPerSample);
    memcpy(header + 36, "data", 4);
    writeU32(40, dataSize);
}

// ---------------------------------------------------------------------------
// Multipart helpers
// ---------------------------------------------------------------------------
static const char *BOUNDARY = "----ESP32Boundary";

// Returns heap-allocated multipart body and its size via outSize.
// Caller must free().
static uint8_t *buildMultipart(const uint8_t *wavData, size_t wavSize, size_t *outSize)
{
    // Part headers
    char partHeader[256];
    int partHeaderLen = snprintf(partHeader, sizeof(partHeader),
                                 "--%s\r\n"
                                 "Content-Disposition: form-data; name=\"audio_file\"; filename=\"audio.wav\"\r\n"
                                 "Content-Type: audio/wav\r\n"
                                 "\r\n",
                                 BOUNDARY);

    // Closing boundary
    char closing[64];
    int closingLen = snprintf(closing, sizeof(closing), "\r\n--%s--\r\n", BOUNDARY);

    *outSize = partHeaderLen + wavSize + closingLen;
    uint8_t *body = static_cast<uint8_t *>(malloc(*outSize));
    if (!body)
        return nullptr;

    size_t offset = 0;
    memcpy(body + offset, partHeader, partHeaderLen);
    offset += partHeaderLen;
    memcpy(body + offset, wavData, wavSize);
    offset += wavSize;
    memcpy(body + offset, closing, closingLen);

    return body;
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------
int sendAudioToApi(const int16_t *samples, size_t sampleCount, uint32_t sampleRate)
{
    constexpr size_t WAV_HEADER_SIZE = 44;

    const size_t wavSize = WAV_HEADER_SIZE + sampleCount * sizeof(int16_t);
    uint8_t *wavBuf = static_cast<uint8_t *>(malloc(wavSize));
    if (!wavBuf)
    {
        Serial.println("[API] malloc failed (WAV)");
        return -1;
    }

    buildWavHeader(wavBuf, sampleCount, sampleRate);

    // Samples are already int16 — just memcpy
    memcpy(wavBuf + WAV_HEADER_SIZE, samples, sampleCount * sizeof(int16_t));

    int16_t *pcm = reinterpret_cast<int16_t *>(wavBuf + WAV_HEADER_SIZE);
    for (size_t i = 0; i < sampleCount; i++)
        pcm[i] = static_cast<int16_t>(samples[i] >> 16);

    // ── 2. Wrap in multipart/form-data ──────────────────────────────────────
    size_t bodySize = 0;
    uint8_t *body = buildMultipart(wavBuf, wavSize, &bodySize);
    free(wavBuf); // WAV bytes are now copied into body
    if (!body)
    {
        Serial.println("[API] malloc failed (multipart)");
        return -1;
    }

    // ── 3. HTTP POST ────────────────────────────────────────────────────────
    char url[128];
    snprintf(url, sizeof(url), "http://%s:%d%s", API_HOST, API_PORT, API_PATH);

    char contentType[80];
    snprintf(contentType, sizeof(contentType),
             "multipart/form-data; boundary=%s", BOUNDARY);

    esp_http_client_config_t cfg = {};
    cfg.url = url;
    cfg.method = HTTP_METHOD_POST;
    cfg.timeout_ms = 15000; // TTS on server can be slow

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client)
    {
        Serial.println("[API] client init failed");
        free(body);
        return -1;
    }

    esp_http_client_set_header(client, "Content-Type", contentType);
    esp_http_client_set_post_field(client,
                                   reinterpret_cast<const char *>(body),
                                   bodySize);

    esp_err_t err = esp_http_client_perform(client);
    int statusCode = -1;

    if (err == ESP_OK)
    {
        statusCode = esp_http_client_get_status_code(client);
        Serial.printf("[API] HTTP %d\n", statusCode);
    }
    else
    {
        Serial.printf("[API] request failed: %s\n", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    free(body);
    return statusCode;
}