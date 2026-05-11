#include <WiFi.h>
#include <WiFiClient.h>

void receiveAudioResponse(WiFiClient &client)
{
    // ── Read HTTP response headers ───────────────────
    while (client.connected())
    {
        String line = client.readStringUntil('\n');
        if (line == "\r")
            break;            // end of headers
        Serial.println(line); // optional: log headers
    }

    // ── Skip WAV header (44 bytes for standard PCM WAV) ──
    constexpr int WAV_HEADER_SIZE = 44;
    uint8_t wavHeader[WAV_HEADER_SIZE];
    int headerRead = 0;

    while (headerRead < WAV_HEADER_SIZE && client.connected())
    {
        if (client.available())
        {
            wavHeader[headerRead++] = client.read();
        }
    }

    // ── Validate it's actually a WAV ─────────────────
    if (memcmp(wavHeader, "RIFF", 4) != 0 ||
        memcmp(wavHeader + 8, "WAVE", 4) != 0)
    {
        Serial.println("[WAV] Invalid WAV response");
        return;
    }

    // ── Extract WAV metadata from header ─────────────
    uint16_t channels = *(uint16_t *)(wavHeader + 22);
    uint32_t sampleRate = *(uint32_t *)(wavHeader + 24);
    uint16_t bitsPerSample = *(uint16_t *)(wavHeader + 34);

    Serial.printf("[WAV] channels=%d  sampleRate=%d  bits=%d\n",
                  channels, sampleRate, bitsPerSample);

    // ── Stream PCM into response ring buffer ─────────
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
        {
            // Block until there's space — backpressure
            xRingbufferSend(responseRingBuf,
                            pcmChunk,
                            bytesRead,
                            pdMS_TO_TICKS(100));
        }
    }

    client.stop();
    Serial.println("[WAV] Response buffered");

    // Wait until ring buffer is drained before clearing flag
    size_t remaining = 0;
    do
    {
        vRingbufferGetInfo(responseRingBuf, nullptr, nullptr,
                           nullptr, nullptr, &remaining);
        vTaskDelay(pdMS_TO_TICKS(10));
    } while (remaining > 0);

    isPlayingResponse = false;
}