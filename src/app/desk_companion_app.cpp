#include "app/desk_companion_app.h"

#include <Wire.h>
#include <math.h>

#include "config/app_config.h"
#include "frames/audio_frame.h"
#include "freertos/ringbuf.h"
#include "display/robot_faces.h"
#include "network/wifi_connect.h"
#include <audio/audio_stream.h>
#include "nvs_flash.h"

QueueHandle_t audioQueue;
QueueHandle_t sensorQueue;

// Add to private section:
#include "network/api_client.h"
#include <vector>

static constexpr uint32_t AUDIO_RECORD_MS = 3000; // record window
static constexpr float VOICE_THRESHOLD = 0.05f;   // normalized volume to trigger

bool _recording;
uint32_t _recordStart;
std::vector<int32_t> _recordBuf; // accumulates samples during recording window

DeskCompanionApp::DeskCompanionApp()
    : _display(U8G2_R0, U8X8_PIN_NONE),
      _am2302(config::pins::AM2302),
      _sensorService(_am2302),
      _audioTaskHandle(nullptr),
      _sensorTaskHandle(nullptr),
      _audioSamples{},
      _volumeMux(portMUX_INITIALIZER_UNLOCKED),
      _noiseFloor(0.0f),
      _volume(0.0f),
      _currentEmotion("HAPPY"),
      _lastMqttPublish(0)
{
    sensorQueue = nullptr;
    audioQueue = nullptr;
}

void DeskCompanionApp::setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("[DEBUG] SSID: \"" + String(WIFI_SSID) + "\"");
    Serial.println("[DEBUG] MQTT Broker: \"" + String(MQTT_BROKER) + "\"");
    Serial.println("[DEBUG] MQTT Port: " + String(MQTT_PORT));
    Serial.println("[DEBUG] MQTT User: \"" + String(MQTT_USER) + "\"");

    // Queues
    sensorQueue = xQueueCreate(1, sizeof(SensorFrame));
    audioQueue = xQueueCreate(10, sizeof(AudioFrame));
    micRingBuf = xRingbufferCreate(16384, RINGBUF_TYPE_BYTEBUF);
    responseRingBuf = xRingbufferCreate(32768, RINGBUF_TYPE_BYTEBUF);

    configASSERT(sensorQueue != nullptr);
    configASSERT(audioQueue != nullptr);
    configASSERT(micRingBuf != nullptr);
    configASSERT(responseRingBuf != nullptr);

    // Peripherals
    Wire.begin(config::pins::SDA, config::pins::SCL);
    _display.begin();

    if (!initI2S())
    {
        Serial.println("I2S failed. Halting.");
        while (true)
        {
            delay(1000);
        }
    }

    // WiFi
    connectWifi(20000);
    Serial.printf("Free heap: %u\n", ESP.getFreeHeap());

    delay(1000);

    // MQTT
    if (!_mqttClient.begin(MQTT_BROKER, MQTT_PORT, MQTT_USER, MQTT_PASS, MQTT_DEVICE_ID))
    {
        Serial.println("[MQTT] Failed to initialize");
    }
    _mqttClient.setEmotionCallback([this](const String &emotion)
                                   { this->handleEmotionUpdate(emotion); });

    Serial.printf("Free heap: %u\n", ESP.getFreeHeap());

    calibrateMic();

    if (_sensorService.begin())
    {
        Serial.printf("%s ready on GPIO %d\n",
                      _sensorService.sensor().name(), config::pins::AM2302);
    }
    delay(AM2302Sensor::MIN_READ_INTERVAL_MS);

    // Tasks
    xTaskCreatePinnedToCore(audioTaskEntry, "AudioTask", 8192, this, 1, &_audioTaskHandle, 0);
    xTaskCreatePinnedToCore(sensorTaskEntry, "SensorTask", 4096, this, 1, &_sensorTaskHandle, 1);
}

void DeskCompanionApp::loop()
{
    AudioFrame audio;
    SensorFrame sensor;

    if (xQueueReceive(audioQueue, &audio, 0) == pdTRUE)
    {
        _volume = audio.volume;
    }

    if (xQueueReceive(sensorQueue, &sensor, 0) == pdTRUE)
    {
        _latestSensor = sensor;
    }

    // Publish sensor data every 10 seconds
    if (millis() - _lastMqttPublish >= config::mqtt::PUBLISH_INTERVAL_MS)
    {
        _lastMqttPublish = millis();
        if (_latestSensor.valid)
        {
            _mqttClient.publishTemperature(_latestSensor.temperature);
            _mqttClient.publishHumidity(_latestSensor.humidity);
        }
    }

    // Keep MQTT connection alive
    _mqttClient.loop();

    renderDashboard();

    vTaskDelay(1);
}

void DeskCompanionApp::audioTaskEntry(void *context)
{
    static_cast<DeskCompanionApp *>(context)->runAudioLoop();
}

void DeskCompanionApp::sensorTaskEntry(void *context)
{
    static_cast<DeskCompanionApp *>(context)->runSensorLoop();
}

// void DeskCompanionApp::runAudioLoop()
// {
//     while (true)
//     {
//         size_t bytesRead = 0;
//         i2s_read(config::audio::I2S_PORT, _audioSamples, sizeof(_audioSamples), &bytesRead, 10 / portTICK_PERIOD_MS);

//         const int count = bytesRead / sizeof(int32_t);
//         if (count > 0)
//         {
//             int64_t sumSquares = 0;
//             for (int i = 0; i < count; i++)
//             {
//                 const int32_t sample = _audioSamples[i] >> 8;
//                 sumSquares += static_cast<int64_t>(sample) * sample;
//             }

//             const float rms = sqrt(static_cast<float>(sumSquares) / count);
//             float signal = rms - _noiseFloor;
//             if (signal < 0.0f)
//             {
//                 signal = 0.0f;
//             }

//             float normalized = signal / 1000000.0f;
//             normalized = constrain(normalized, 0.0f, 1.0f);

//             portENTER_CRITICAL(&_volumeMux);
//             _volume = 0.85f * _volume + 0.15f * normalized;
//             portEXIT_CRITICAL(&_volumeMux);
//         }

//         vTaskDelay(pdMS_TO_TICKS(5));
//     }
// }

// void DeskCompanionApp::runAudioLoop()
// {
//     while (true)
//     {
//         size_t bytesRead = 0;

//         i2s_read(config::audio::I2S_PORT_MIC,
//                  _audioSamples,
//                  sizeof(_audioSamples),
//                  &bytesRead,
//                  10 / portTICK_PERIOD_MS);

//         int count = bytesRead / sizeof(int32_t);

//         if (count > 0)
//         {
//             // Volume calculation
//             int64_t sumSquares = 0;
//             for (int i = 0; i < count; i++)
//             {
//                 int32_t sample = _audioSamples[i] >> 8;
//                 sumSquares += (int64_t)sample * sample;
//             }

//             float rms = sqrt((float)sumSquares / count);
//             float normalized = constrain(rms / 1000000.0f, 0.0f, 1.0f);
//             AudioFrame frame = {normalized};
//             xQueueSend(audioQueue, &frame, 0);
//         }

//         vTaskDelay(pdMS_TO_TICKS(5));
//     }
// }

void DeskCompanionApp::runAudioLoop()
{
    constexpr uint32_t SAMPLE_RATE = 16000;
    constexpr float VOICE_THRESHOLD = 0.05f;
    constexpr uint32_t RECORD_MS = 3000;
    // int16 samples for the full window
    constexpr size_t MAX_PCM_SAMPLES = SAMPLE_RATE * (RECORD_MS / 1000); // 48000
    constexpr size_t PCM_BUF_BYTES = MAX_PCM_SAMPLES * sizeof(int16_t);  // 96KB

    bool recording = false;
    uint32_t recordStart = 0;
    int16_t *pcmBuf = nullptr; // allocated once on voice trigger
    size_t pcmWritten = 0;     // samples written so far

    while (true)
    {
        size_t bytesRead = 0;
        i2s_read(config::audio::I2S_PORT_MIC,
                 _audioSamples,
                 sizeof(_audioSamples),
                 &bytesRead,
                 pdMS_TO_TICKS(10));

        const int count = bytesRead / sizeof(int32_t);
        if (count <= 0)
        {
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }

        // ── Volume ──────────────────────────────────────────────────
        int64_t sumSq = 0;
        for (int i = 0; i < count; i++)
        {
            int32_t s = _audioSamples[i] >> 8;
            sumSq += (int64_t)s * s;
        }
        const float rms = sqrtf((float)sumSq / count);
        const float normalized = constrain(rms / 1000000.0f, 0.0f, 1.0f);

        AudioFrame frame = {normalized};
        xQueueSend(audioQueue, &frame, 0);

        // ── Voice trigger ────────────────────────────────────────────
        if (!recording && normalized > VOICE_THRESHOLD)
        {
            pcmBuf = static_cast<int16_t *>(malloc(PCM_BUF_BYTES));
            if (!pcmBuf)
            {
                Serial.printf("[AUDIO] malloc failed for %u bytes – skipping\n", PCM_BUF_BYTES);
                vTaskDelay(pdMS_TO_TICKS(5));
                continue;
            }
            recording = true;
            recordStart = millis();
            pcmWritten = 0;
            Serial.printf("[AUDIO] Recording started (buf=%u bytes)\n", PCM_BUF_BYTES);
        }

        // ── Capture ──────────────────────────────────────────────────
        if (recording)
        {
            // Convert int32 → int16 directly into pcmBuf
            for (int i = 0; i < count && pcmWritten < MAX_PCM_SAMPLES; i++)
                pcmBuf[pcmWritten++] = static_cast<int16_t>(_audioSamples[i] >> 16);

            const bool bufFull = pcmWritten >= MAX_PCM_SAMPLES;
            const bool timeExpired = (millis() - recordStart) >= RECORD_MS;

            if (bufFull || timeExpired)
            {
                recording = false;
                Serial.printf("[AUDIO] Captured %u samples (%.1f s) – posting\n",
                              pcmWritten, (float)pcmWritten / SAMPLE_RATE);

                sendAudioToApi(pcmBuf, pcmWritten, SAMPLE_RATE);

                free(pcmBuf);
                pcmBuf = nullptr;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void DeskCompanionApp::runSensorLoop()
{
    // vTaskDelay(pdMS_TO_TICKS(5000));

    while (true)
    {
        SensorFrame frame = _sensorService.sample();

        // Add this:
        Serial.printf("[SENSOR] valid=%d temp=%.1f hum=%.1f\n",
                      frame.valid, frame.temperature, frame.humidity);

        xQueueOverwrite(sensorQueue, &frame);

        vTaskDelay(pdMS_TO_TICKS(AM2302Sensor::MIN_READ_INTERVAL_MS));
    }
}

bool DeskCompanionApp::initI2S() const
{
    const i2s_config_t i2sConfig = {
        .mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = 16000, // must match A2DP
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = config::audio::BUFFER_SAMPLES,
        .use_apll = true, // enables more accurate clock for 44100 when true
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0};

    const i2s_pin_config_t pins = {
        .bck_io_num = config::pins::I2S_SCK,
        .ws_io_num = config::pins::I2S_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = config::pins::I2S_SD};

    esp_err_t err = i2s_driver_install(config::audio::I2S_PORT_MIC, &i2sConfig, 0, nullptr);

    if (err != ESP_OK)
    {
        Serial.printf("I2S install failed: %s\n", esp_err_to_name(err));
        return false;
    }

    err = i2s_set_pin(config::audio::I2S_PORT_MIC, &pins);

    if (err != ESP_OK)
    {
        Serial.printf("I2S set pin failed: %s\n", esp_err_to_name(err));
        return false;
    }

    return true;
}

void DeskCompanionApp::calibrateMic()
{
    Serial.println("Calibrating... (stay quiet)");

    double accumulator = 0.0;
    constexpr int calibrationPasses = 50;

    for (int i = 0; i < calibrationPasses; i++)
    {
        size_t bytesRead = 0;
        i2s_read(config::audio::I2S_PORT_MIC, _audioSamples, sizeof(_audioSamples), &bytesRead, portMAX_DELAY);
        const int count = bytesRead / sizeof(int32_t);
        if (count <= 0)
        {
            continue;
        }

        int64_t sumSquares = 0;
        for (int j = 0; j < count; j++)
        {
            const int32_t sample = _audioSamples[j] >> 8;
            sumSquares += static_cast<int64_t>(sample) * sample;
        }

        accumulator += sqrt(static_cast<double>(sumSquares) / count);
        delay(20);
    }

    _noiseFloor = accumulator / calibrationPasses;
    Serial.print("Noise floor (RMS): ");
    Serial.println(_noiseFloor);
}

float DeskCompanionApp::volumeLevel() const
{
    float level = 0.0f;
    portENTER_CRITICAL(&_volumeMux);
    level = _volume;
    portEXIT_CRITICAL(&_volumeMux);
    return level;
}

typedef void (*FaceFunc)(U8G2 &, uint8_t, uint8_t);

struct FaceEntry
{
    FaceFunc draw;
    const char *label;
};

static const FaceEntry faces[] = {
    {drawFaceHappy, "Happy"},
    {drawFaceSad, "Sad"},
    {drawFaceWorried, "Worried"},
    {drawFaceBlessed, "Blessed"},
    {drawFaceAngry, "Angry"},
    {drawFaceSurprised, "Surprised"},
    {drawFaceSleepy, "Sleepy"},
    {drawFaceThinking, "Thinking"},
    {drawFaceCool, "Cool"},
};
static const uint8_t FACE_COUNT = sizeof(faces) / sizeof(faces[0]);

void DeskCompanionApp::handleEmotionUpdate(const String &emotion)
{
    _currentEmotion = emotion;
    Serial.printf("[EMOTION] Updated to: %s\n", emotion.c_str());
}

int8_t DeskCompanionApp::emotionToFaceIndex(const String &emotion)
{
    if (emotion == "HAPPY")
        return 0;
    if (emotion == "SAD")
        return 1;
    if (emotion == "THINKING")
        return 7;
    if (emotion == "ALERT")
        return 4;
    return 0; // Default to Happy
}

void DeskCompanionApp::renderDashboard()
{
    static uint32_t lastRender = 0;
    if (millis() - lastRender < 50)
        return;
    lastRender = millis();

    int8_t faceIndex = emotionToFaceIndex(_currentEmotion);

    _display.clearBuffer();
    _display.setFont(u8g2_font_6x10_tr);

    // Draw face
    faces[faceIndex].draw(_display, FACE_X, FACE_Y);

    // Draw emotion label
    _display.drawStr(0, 62, _currentEmotion.c_str());

    // Draw sensor data
    if (_latestSensor.valid)
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f°C", _latestSensor.temperature);
        _display.drawStr(90, 62, buf);
    }

    _display.sendBuffer();
}