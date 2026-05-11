#pragma once
#include "sensor_iface.h"
#include <SimpleDHT.h>

// ─── AM2302Sensor ─────────────────────────────────────────────────────────────
//
// Concrete ISensor for the ASAIR AM2302 (electrically identical to DHT22).
// Uses SimpleDHT library for better interrupt handling on FreeRTOS systems.
//
// Wiring assumed:
//   VCC  → V5
//   DATA → GPIO_PIN (27 by default)
//   GND  → GND
//   (Internal 10kΩ pull-up on DATA is provided by the module board.)
//
// Usage:
//   AM2302Sensor sensor(27);
//   sensor.begin();
//   SensorReading r = sensor.read();
//   if (r.valid) Serial.println(r.temperatureAs(TemperatureUnit::Fahrenheit));

class AM2302Sensor : public ISensor
{
public:
    explicit AM2302Sensor(uint8_t pin)
        : _dht(pin), _pin(pin) {}

    bool begin() override
    {
        return true;
    }

    SensorReading read() override
    {
        SensorReading result{};
        float temperature = 0.0f;
        float humidity = 0.0f;

        int err = SimpleDHTErrNoPin;
        for (int i = 0; i < 3; ++i)
        {
            err = _dht.read2(&temperature, &humidity, nullptr);
            if (err == SimpleDHTErrSuccess)
                break;
            delay(50);
        }

        if (err != SimpleDHTErrSuccess)
        {
            result.valid = false;
            return result;
        }

        result.temperature = temperature;
        result.humidity = humidity;
        result.valid = true;
        return result;
    }

    const char *name() const override { return "AM2302 (DHT22)"; }

    // ── AM2302-specific extras ───────────────────────────────────────────────

    // Minimum safe interval between reads for this sensor family (ms).
    static constexpr uint32_t MIN_READ_INTERVAL_MS = 1000;

    uint8_t pin() const { return _pin; }

private:
    SimpleDHT22 _dht;
    uint8_t _pin;
};
