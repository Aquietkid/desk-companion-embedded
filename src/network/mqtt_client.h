#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <functional>

class MQTTClient
{
public:
    using EmotionCallback = std::function<void(const String &)>;
    using ServoCallback = std::function<void()>;

    MQTTClient();

    bool begin(const char *broker, uint16_t port, const char *username,
               const char *password, const char *deviceId);
    bool isConnected() const;

    bool publishTemperature(float temp);
    bool publishHumidity(float humidity);

    void setEmotionCallback(EmotionCallback callback);
    void setServoCallback(ServoCallback callback);
    void loop();

private:
    WiFiClientSecure _wifiClient;
    mutable PubSubClient _mqttClient;
    String _deviceId;
    String _clientId;
    String _username;
    String _password;
    EmotionCallback _emotionCallback;
    ServoCallback _servoCallback;
    uint32_t _lastReconnect;

    bool _ensureConnected();
    void _onMessageReceived(char *topic, byte *payload, unsigned int length);

    static MQTTClient *_instance;
    static void _staticMessageHandler(char *topic, byte *payload, unsigned int length);
};
