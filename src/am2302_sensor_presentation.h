#include "am2302_sensor.h"

void printReading(const SensorReading &r,
                  ISensor &sensor,
                  TemperatureUnit tUnit = TemperatureUnit::Celsius,
                  HumidityUnit hUnit = HumidityUnit::RelativePercent)
{
    if (!r.valid)
    {
        Serial.printf("[%s] Read failed — check wiring and retry after %ums\n",
                      sensor.name(), AM2302Sensor::MIN_READ_INTERVAL_MS);
        return;
    }

    const char *tLabel = "";
    switch (tUnit)
    {
    case TemperatureUnit::Celsius:
        tLabel = "°C";
        break;
    case TemperatureUnit::Fahrenheit:
        tLabel = "°F";
        break;
    case TemperatureUnit::Kelvin:
        tLabel = " K";
        break;
    }

    Serial.printf("[%s]  Temp: %.2f%s   Humidity: %.2f%%\n",
                  sensor.name(),
                  r.temperatureAs(tUnit),
                  tLabel,
                  r.humidityAs(hUnit));
}