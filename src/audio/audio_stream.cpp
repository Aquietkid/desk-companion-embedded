#include "audio_stream.h"
#include "wav_writer.h"
#include "config/app_config.h"
#include "driver/i2s.h"
#include <WiFi.h>

RingbufHandle_t micRingBuf = nullptr;
RingbufHandle_t responseRingBuf = nullptr;
volatile bool isPlayingResponse = false;

void sendChunk(WiFiClient &client, uint8_t *data, size_t len)
{
    client.printf("%X\r\n", len);
    client.write(data, len);
    client.println();
}

void streamAudioToAPI()
{
    WiFiClient client;

    if (!client.connect(API_HOST, API_PORT))
    {
        Serial.println("[HTTP] Connection failed");
        return;
    }

    // ── Send HTTP headers ────────────────────────────
    client.println("POST " + String(API_PATH) + " HTTP/1.1");
    client.println("Host: " + String(API_HOST));
    client.println("Content-Type: audio/wav");
    client.println("Transfer-Encoding: chunked");
    client.println("Connection: keep-alive");
    client.println();

    // ── Send WAV header as first chunk ───────────────
    WAVHeader header;
    header.sampleRate = config::audio::SAMPLE_RATE;
    header.byteRate = config::audio::SAMPLE_RATE * 2; // 16-bit mono
    header.numChannels = 1;
    header.bitsPerSample = 16;
    header.blockAlign = 2; // 1 channel * 16-bit / 8

    sendChunk(client, (uint8_t *)&header, sizeof(WAVHeader));
    Serial.println("[HTTP] WAV header sent");

    // ── Stream PCM chunks ────────────────────────────
    static int32_t rawSamples[config::audio::BUFFER_SAMPLES];
    static int16_t pcmBuf[config::audio::BUFFER_SAMPLES];

    constexpr int STREAM_SECONDS = 5;
    constexpr int totalChunks = (config::audio::SAMPLE_RATE * STREAM_SECONDS) / config::audio::BUFFER_SAMPLES;

    for (int c = 0; c < totalChunks && client.connected(); c++)
    {
        size_t bytesRead = 0;
        i2s_read(config::audio::I2S_PORT_MIC,
                 rawSamples,
                 sizeof(rawSamples),
                 &bytesRead,
                 portMAX_DELAY);

        int count = bytesRead / sizeof(int32_t);
        if (count <= 0)
            continue;

        // Convert 32-bit → 16-bit, left channel only
        for (int i = 0; i < count; i += 2)
        {
            // Shift right by 16 bits to convert 32-bit to 16-bit
            int32_t sample32 = rawSamples[i];
            int16_t sample16 = (int16_t)(sample32 >> 16);
            pcmBuf[i / 2] = sample16;
        }

        int pcmBytes = (count / 2) * sizeof(int16_t);
        sendChunk(client, (uint8_t *)pcmBuf, pcmBytes);

        Serial.printf("[HTTP] Sent chunk %d/%d (%d bytes)\n", c + 1, totalChunks, pcmBytes);
    }

    // ── End chunked transfer ─────────────────────────
    client.println("0\r\n");
    client.flush();

    if (!client.connected())
    {
        Serial.println("[HTTP] Connection closed unexpectedly");
    }
    else
    {
        Serial.println("[HTTP] Stream complete");
    }

    client.stop();
}

void receiveAudioResponse(WiFiClient &client)
{
    // skip HTTP headers
    while (client.connected())
    {
        String line = client.readStringUntil('\n');
        if (line == "\r")
            break;
    }

    // skip WAV header
    constexpr int WAV_HEADER_SIZE = 44;
    uint8_t wavHeader[WAV_HEADER_SIZE];
    int headerRead = 0;
    while (headerRead < WAV_HEADER_SIZE && client.connected())
    {
        if (client.available())
            wavHeader[headerRead++] = client.read();
    }

    if (memcmp(wavHeader, "RIFF", 4) != 0 ||
        memcmp(wavHeader + 8, "WAVE", 4) != 0)
    {
        Serial.println("[WAV] Invalid response");
        return;
    }

    uint16_t channels = *(uint16_t *)(wavHeader + 22);
    uint32_t sampleRate = *(uint32_t *)(wavHeader + 24);
    uint16_t bitsPerSample = *(uint16_t *)(wavHeader + 34);
    Serial.printf("[WAV] ch=%d rate=%d bits=%d\n",
                  channels, sampleRate, bitsPerSample);

    static uint8_t pcmChunk[512];
    isPlayingResponse = true;

    while (client.connected() || client.available())
    {
        if (!client.available())
        {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        int bytesRead = client.readBytes(pcmChunk, sizeof(pcmChunk));
        if (bytesRead > 0)
            xRingbufferSend(responseRingBuf, pcmChunk,
                            bytesRead, pdMS_TO_TICKS(100));
    }

    client.stop();

    // wait for drain
    size_t remaining = 0;
    do
    {
        vRingbufferGetInfo(responseRingBuf, nullptr, nullptr,
                           nullptr, nullptr, &remaining);
        vTaskDelay(pdMS_TO_TICKS(10));
    } while (remaining > 0);

    isPlayingResponse = false;
}

void sendAndReceiveAudio()
{
    WiFiClient client;
    if (!client.connect(API_HOST, API_PORT))
    {
        Serial.println("[HTTP] Connection failed");
        return;
    }

    client.println("POST " + String(API_PATH) + " HTTP/1.1");
    client.println("Host: " + String(API_HOST));
    client.println("Content-Type: audio/wav");
    client.println("Transfer-Encoding: chunked");
    client.println("Connection: keep-alive");
    client.println();

    WAVHeader header;
    header.sampleRate = config::audio::SAMPLE_RATE;
    header.byteRate = config::audio::SAMPLE_RATE * 2;
    header.numChannels = 1;
    header.bitsPerSample = 16;
    header.blockAlign = 2;

    sendChunk(client, (uint8_t *)&header, sizeof(WAVHeader));
    Serial.println("[HTTP] WAV header sent");

    static int32_t rawSamples[config::audio::BUFFER_SAMPLES];
    static int16_t pcmBuf[config::audio::BUFFER_SAMPLES];

    constexpr int STREAM_SECONDS = 5;
    constexpr int totalChunks = (config::audio::SAMPLE_RATE * STREAM_SECONDS) / config::audio::BUFFER_SAMPLES;

    for (int c = 0; c < totalChunks && client.connected(); c++)
    {
        size_t bytesRead = 0;
        i2s_read(config::audio::I2S_PORT_MIC,
                 rawSamples,
                 sizeof(rawSamples),
                 &bytesRead,
                 portMAX_DELAY);

        int count = bytesRead / sizeof(int32_t);
        if (count <= 0)
            continue;

        for (int i = 0; i < count; i += 2)
        {
            int32_t sample32 = rawSamples[i];
            int16_t sample16 = (int16_t)(sample32 >> 16);
            pcmBuf[i / 2] = sample16;
        }

        int pcmBytes = (count / 2) * sizeof(int16_t);
        sendChunk(client, (uint8_t *)pcmBuf, pcmBytes);

        Serial.printf("[HTTP] Sent chunk %d/%d (%d bytes)\n", c + 1, totalChunks, pcmBytes);
    }

    client.println("0\r\n");
    client.flush();

    if (client.connected())
    {
        Serial.println("[HTTP] Receiving response...");
        receiveAudioResponse(client);
    }
    else
    {
        Serial.println("[HTTP] Connection closed before receiving response");
        client.stop();
    }
}