#include "sensors/sensor_service.h"
#include "sensor_service.h"

SensorService::SensorService(ISensor &sensor)
    : _sensor(sensor), _readingMutex(portMUX_INITIALIZER_UNLOCKED), _latestReading{}
{
}

bool SensorService::begin()
{
    const bool ready = _sensor.begin();
    if (!ready)
    {
        Serial.printf("Failed to initialise %s\n", _sensor.name());
    }
    return ready;
}

void SensorService::refresh()
{
    const SensorReading reading = _sensor.read();

    portENTER_CRITICAL(&_readingMutex);
    _latestReading = reading;
    portEXIT_CRITICAL(&_readingMutex);
}

SensorFrame SensorService::sample()
{
    SensorReading r = _sensor.read();

    SensorFrame frame;
    frame.temperature = r.temperature;
    frame.humidity = r.humidity;
    frame.valid = r.valid;

    return frame;
}

SensorReading SensorService::latestReading() const
{
    SensorReading reading{};

    portENTER_CRITICAL(&_readingMutex);
    reading = _latestReading;
    portEXIT_CRITICAL(&_readingMutex);

    return reading;
}

const ISensor &SensorService::sensor() const
{
    return _sensor;
}
