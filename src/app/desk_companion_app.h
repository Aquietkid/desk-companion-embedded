#pragma once

#include <Arduino.h>
#include <U8g2lib.h>
#include <stdint.h>
#include <driver/i2s.h>

#include "sensors/am2302_sensor.h"
#include "config/app_config.h"
#include "sensors/sensor_service.h"
#include "network/mqtt_client.h"
#include "display/robot_faces.h"

class DeskCompanionApp
{
public:
    DeskCompanionApp();
    void setup();
    void loop();

private:
    static void audioTaskEntry(void *context);
    static void sensorTaskEntry(void *context);
    void runAudioLoop();
    void sendListenRequest();
    void runSensorLoop();
    bool initI2S() const;
    void calibrateMic();
    void renderDashboard();
    float volumeLevel() const;
    void handleEmotionUpdate(const String &emotion);
    int8_t emotionToFaceIndex(const String &emotion);
    bool shouldTriggerListen();
    uint32_t _lastListenTrigger = 0;

    U8G2_SH1106_128X64_NONAME_F_HW_I2C _display;
    
    FaceAnimator _faceAnim;

    SensorFrame _latestSensor;

    AM2302Sensor _am2302;
    SensorService _sensorService;
    MQTTClient _mqttClient;
    String _currentEmotion;
    uint32_t _lastMqttPublish;

    TaskHandle_t _audioTaskHandle;
    TaskHandle_t _sensorTaskHandle;
    int32_t _audioSamples[config::audio::BUFFER_SAMPLES];
    mutable portMUX_TYPE _volumeMux;
    float _noiseFloor;
    float _volume;
};
