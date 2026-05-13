#pragma once
#include <stdint.h>

// ─── Units ────────────────────────────────────────────────────────────────────

enum class TemperatureUnit { Celsius, Fahrenheit, Kelvin };
enum class HumidityUnit    { RelativePercent };   // extensible: AbsoluteGramsPerM3, etc.

// ─── Reading ──────────────────────────────────────────────────────────────────

struct SensorReading {
    float temperature;   // always stored in Celsius internally
    float humidity;      // always stored as relative % internally
    bool  valid;         // false if the last read failed

    // ── Temperature conversions ──────────────────────────────────────────────

    float temperatureAs(TemperatureUnit unit) const {
        switch (unit) {
            case TemperatureUnit::Celsius:    return temperature;
            case TemperatureUnit::Fahrenheit: return temperature * 9.0f / 5.0f + 32.0f;
            case TemperatureUnit::Kelvin:     return temperature + 273.15f;
            default:                          return temperature;
        }
    }

    // ── Humidity conversions ─────────────────────────────────────────────────

    float humidityAs(HumidityUnit unit) const {
        switch (unit) {
            case HumidityUnit::RelativePercent: return humidity;
            default:                            return humidity;
        }
    }
};

// ─── Abstract sensor interface ────────────────────────────────────────────────
//
// Any environmental sensor (DHT, SHT, BME280, …) should inherit from this.
// The presentation layer only ever depends on ISensor — never on a concrete type.

class ISensor {
public:
    virtual ~ISensor() = default;

    // One-time hardware setup. Returns true on success.
    virtual bool begin() = 0;

    // Trigger a new measurement and return the result.
    // On failure, reading.valid == false and the values are undefined.
    virtual SensorReading read() = 0;

    // Human-readable sensor name for logging / display.
    virtual const char* name() const = 0;
};