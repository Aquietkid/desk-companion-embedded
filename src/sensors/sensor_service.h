#pragma once

#include <Arduino.h>

#include "sensor_iface.h"
#include "frames/sensor_frame.h"

class SensorService
{
public:
    explicit SensorService(ISensor &sensor);
    bool begin();
    void refresh();
    SensorFrame sample();
    SensorReading latestReading() const;
    const ISensor &sensor() const;

private:
    ISensor &_sensor;
    mutable portMUX_TYPE _readingMutex;
    SensorReading _latestReading;
};
