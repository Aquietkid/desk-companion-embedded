#include "app/desk_companion_app.h"

#include <Wire.h>
#include <math.h>

#include "config/app_config.h"
#include "frames/audio_frame.h"
#include "network/wifi_connect.h"
#include "network/api_client.h"
#include "sensors/sensor_data.h"
#include "servo/servo.h"
#include "nvs_flash.h"
#include <HTTPClient.h>
#include <WiFi.h>

QueueHandle_t audioQueue;
QueueHandle_t sensorQueue;

static constexpr float VOICE_THRESHOLD = 0.05f;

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
      _lastMqttPublish(0),
      _lastListenTrigger(0),
      _faceAnim(_display)
{
    sensorQueue = nullptr;
    audioQueue = nullptr;
}

void DeskCompanionApp::setup()
{
    waveHand(32, 90, 30, 3, 5);

    Serial.begin(115200);
    delay(1000);

    Serial.println("[DEBUG] SSID: \"" + String(WIFI_SSID) + "\"");
    Serial.println("[DEBUG] MQTT Broker: \"" + String(MQTT_BROKER) + "\"");
    Serial.println("[DEBUG] MQTT Port: " + String(MQTT_PORT));
    Serial.println("[DEBUG] MQTT User: \"" + String(MQTT_USER) + "\"");

    // Queues
    sensorQueue = xQueueCreate(1, sizeof(SensorFrame));
    audioQueue = xQueueCreate(10, sizeof(AudioFrame));

    configASSERT(sensorQueue != nullptr);
    configASSERT(audioQueue != nullptr);

    // Peripherals
    Wire.begin(config::pins::SDA, config::pins::SCL);
    _display.begin();
    _faceAnim.setDefaultEmotion("HAPPY");
    _faceAnim.setIdle(true);

    // WiFi
    connectWifi(20000);
    // Serial.printf("[SETUP] Free heap: %u\n", ESP.getFreeHeap());
    // Serial.printf("[SETUP] ESP32 IP:  %s\n", WiFi.localIP().toString().c_str());
    // Serial.printf("[SETUP] Gateway:   %s\n", WiFi.gatewayIP().toString().c_str());

    delay(1000);

    // MQTT
    if (!_mqttClient.begin(MQTT_BROKER, MQTT_PORT, MQTT_USER, MQTT_PASS, MQTT_DEVICE_ID))
    {
        Serial.println("[MQTT] Failed to initialize");
    }
    _mqttClient.setEmotionCallback([this](const String &emotion)
                                   { this->handleEmotionUpdate(emotion); });
    _mqttClient.setServoCallback([this]()
                                 { waveHand(32, 90, 30, 3, 5); });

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
        _volume = audio.volume;

    if (xQueueReceive(sensorQueue, &sensor, 0) == pdTRUE)
        _latestSensor = sensor;

    // Publish sensor data on interval
    if (millis() - _lastMqttPublish >= config::mqtt::PUBLISH_INTERVAL_MS)
    {
        _lastMqttPublish = millis();
        if (_latestSensor.valid)
        {
            _mqttClient.publishTemperature(_latestSensor.temperature);
            _mqttClient.publishHumidity(_latestSensor.humidity);
        }
    }

    // static FaceAnimator anim(_display);
    // anim.setEmotion("HAPPY");
    // anim.setTemperature(22.5f); // drives shiver/sweat effects
    // anim.setIdle(true);         // enables random eye wander
    _faceAnim.update(); // call once per loop — handles clear+send

    _mqttClient.loop();
    // renderDashboard();
    vTaskDelay(1);
}

// ── Task entries ──────────────────────────────────────────────────────────────

void DeskCompanionApp::audioTaskEntry(void *context)
{
    static_cast<DeskCompanionApp *>(context)->runAudioLoop();
}

void DeskCompanionApp::sensorTaskEntry(void *context)
{
    static_cast<DeskCompanionApp *>(context)->runSensorLoop();
}

void DeskCompanionApp::runAudioLoop()
{
    while (true)
    {
        if (shouldTriggerListen())
        {
            Serial.println("[AUDIO] Triggering laptop listen...");
            sendListenRequest();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

bool DeskCompanionApp::shouldTriggerListen()
{
    constexpr uint32_t LISTEN_INTERVAL_MS = 8000;
    if (millis() - _lastListenTrigger >= LISTEN_INTERVAL_MS)
    {
        _lastListenTrigger = millis();
        return true;
    }
    return false;
}

void DeskCompanionApp::sendListenRequest()
{
    // Fire in a separate task so loop() isn't blocked
    xTaskCreatePinnedToCore(
        [](void *arg)
        {
            WiFiClient wifiClient;
            HTTPClient http;

            if (http.begin(wifiClient, "http://" + String(API_HOST) + ":" + API_PORT + API_PATH))
            {
                http.setTimeout(60000);
                int code = http.POST("");

                if (code <= 0)
                {
                    Serial.printf("[AUDIO] POST failed: %s\n",
                                  http.errorToString(code).c_str());
                }
                else
                {
                    Serial.printf("[AUDIO] /listen response: %d\n", code);
                }

                http.end();
            }
            else
            {
                Serial.println("[AUDIO] http.begin() failed");
            }

            vTaskDelete(nullptr); // self-delete when done
        },
        "ListenTask",
        8192,
        nullptr,
        1,
        nullptr,
        0);
}

void DeskCompanionApp::runSensorLoop()
{
    while (true)
    {
        float temperature = 0.0f;
        float humidity = 0.0f;

        mockSensor(22.0f, 55.0f, 1.5f, 3.0f, &temperature, &humidity);

        SensorFrame frame;
        frame.temperature = temperature;
        frame.humidity = humidity;
        frame.valid = true;

        Serial.printf("[SENSOR] (mock) temp=%.1f hum=%.1f\n",
                      frame.temperature, frame.humidity);

        xQueueOverwrite(sensorQueue, &frame);
        vTaskDelay(pdMS_TO_TICKS(AM2302Sensor::MIN_READ_INTERVAL_MS));
    }
}

// ── Display ──────────────────────────────────────────────────────────────────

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

void DeskCompanionApp::handleEmotionUpdate(const String &emotion)
{
    _currentEmotion = emotion;
    _faceAnim.setEmotion(emotion);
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
    return 0;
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
    faces[faceIndex].draw(_display, FACE_X, FACE_Y);
    _display.drawStr(0, 62, _currentEmotion.c_str());

    if (_latestSensor.valid)
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f°C", _latestSensor.temperature);
        _display.drawStr(90, 62, buf);
    }

    _display.sendBuffer();
}