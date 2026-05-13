#include <Arduino.h>

/**
 * Mocks a temperature/humidity sensor reading.
 *
 * @param baseTemp      Base temperature to fluctuate around (°C)
 * @param baseHumidity  Base humidity to fluctuate around (%)
 * @param tempVariance  Max random swing ± from baseTemp
 * @param humidVariance Max random swing ± from baseHumidity
 * @param outTemp       Pointer to store the resulting temperature
 * @param outHumidity   Pointer to store the resulting humidity
 */
void mockSensor(float baseTemp = 22.0,
                float baseHumidity = 55.0,
                float tempVariance = 1.5,
                float humidVariance = 3.0,
                float *outTemp = nullptr,
                float *outHumidity = nullptr)
{
    // Generate small random drift: map 0–1023 to -1.0 – +1.0
    float tempOffset = ((float)random(0, 1000) / 500.0) - 1.0;
    float humidOffset = ((float)random(0, 1000) / 500.0) - 1.0;

    float temp = baseTemp + tempOffset * tempVariance;
    float humidity = baseHumidity + humidOffset * humidVariance;

    // Clamp humidity to valid range
    humidity = constrain(humidity, 0.0, 100.0);

    if (outTemp)
        *outTemp = temp;
    if (outHumidity)
        *outHumidity = humidity;
}