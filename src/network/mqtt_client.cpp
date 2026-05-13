#include "mqtt_client.h"
#include "config/app_config.h"

MQTTClient *MQTTClient::_instance = nullptr;

MQTTClient::MQTTClient()
    : _mqttClient(_wifiClient),
      _lastReconnect(0)
{
    _instance = this;
}

bool MQTTClient::begin(const char *broker, uint16_t port, const char *username,
                       const char *password, const char *deviceId)
{
    _deviceId = deviceId;
    _username = username;
    _password = password;
    _clientId = String("desk_companion_") + String(random(0xffff), HEX);

    _wifiClient.setInsecure();

    _mqttClient.setServer(broker, port);
    _mqttClient.setCallback(_staticMessageHandler);

    Serial.printf("[MQTT] Initialized. Client ID: %s\n", _clientId.c_str());

    return _ensureConnected();
}

bool MQTTClient::isConnected() const
{
    return _mqttClient.connected();
}

bool MQTTClient::publishTemperature(float temp)
{
    if (!_ensureConnected())
        return false;

    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f", temp);
    bool result = _mqttClient.publish(config::mqtt::TOPIC_TEMP, buf);

    if (result)
    {
        Serial.printf("[MQTT] Published temp: %s to %s\n", buf, config::mqtt::TOPIC_TEMP);
    }
    else
    {
        Serial.println("[MQTT] Failed to publish temperature");
    }

    return result;
}

bool MQTTClient::publishHumidity(float humidity)
{
    if (!_ensureConnected())
        return false;

    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f", humidity);
    bool result = _mqttClient.publish(config::mqtt::TOPIC_HUMIDITY, buf);

    if (result)
    {
        Serial.printf("[MQTT] Published humidity: %s to %s\n", buf, config::mqtt::TOPIC_HUMIDITY);
    }
    else
    {
        Serial.println("[MQTT] Failed to publish humidity");
    }

    return result;
}

void MQTTClient::setEmotionCallback(EmotionCallback callback)
{
    _emotionCallback = callback;
}

void MQTTClient::setServoCallback(ServoCallback callback)
{
    _servoCallback = callback;
}

void MQTTClient::loop()
{
    _ensureConnected();
    _mqttClient.loop();
}

bool MQTTClient::_ensureConnected()
{
    if (_mqttClient.connected())
        return true;

    uint32_t now = millis();
    if (now - _lastReconnect < config::mqtt::RECONNECT_INTERVAL_MS)
        return false;

    _lastReconnect = now;

    Serial.printf("[MQTT] Attempting to connect as %s...\n", _clientId.c_str());

    if (_mqttClient.connect(_clientId.c_str(), _username.c_str(), _password.c_str()))
    {
        Serial.println("[MQTT] Connected!");

        _mqttClient.subscribe(config::mqtt::TOPIC_EMOTION);
        Serial.printf("[MQTT] Subscribed to %s\n", config::mqtt::TOPIC_EMOTION);

        _mqttClient.subscribe(config::mqtt::TOPIC_SERVO);
        Serial.printf("[MQTT] Subscribed to %s\n", config::mqtt::TOPIC_SERVO);

        return true;
    }
    else
    {
        Serial.printf("[MQTT] Failed, rc=%d\n", _mqttClient.state());
        return false;
    }
}

void MQTTClient::_onMessageReceived(char *topic, byte *payload, unsigned int length)
{
    String topicStr(topic);
    String message;

    for (unsigned int i = 0; i < length; i++)
    {
        message += (char)payload[i];
    }

    Serial.printf("[MQTT] Received [%s]: %s\n", topic, message.c_str());

    if (topicStr == config::mqtt::TOPIC_EMOTION)
    {
        if (_emotionCallback)
        {
            _emotionCallback(message);
        }
    }

    if (topicStr == config::mqtt::TOPIC_SERVO)
    {
        if (message == "WAVE" && _servoCallback)
            _servoCallback();
    }
}

void MQTTClient::_staticMessageHandler(char *topic, byte *payload, unsigned int length)
{
    if (_instance != nullptr)
    {
        _instance->_onMessageReceived(topic, payload, length);
    }
}
