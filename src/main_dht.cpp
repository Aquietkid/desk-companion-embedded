// #include <Arduino.h>
// #include "am2302_sensor.h"

// // ─── Pin assignments ──────────────────────────────────────────────────────────

// static constexpr uint8_t PIN_AM2302 = 27;

// // ─── Sensor instance ──────────────────────────────────────────────────────────
// //
// // The rest of the sketch only sees ISensor* — swapping to a BME280 or SHT31
// // later means changing this one line, nothing else.

// static AM2302Sensor am2302(PIN_AM2302);
// static ISensor &sensor = am2302;

// // ─── Helpers ─────────────────────────────────────────────────────────────────

// static void printReading(const SensorReading &r,
//                          TemperatureUnit tUnit = TemperatureUnit::Celsius,
//                          HumidityUnit hUnit = HumidityUnit::RelativePercent)
// {
//     if (!r.valid)
//     {
//         Serial.printf("[%s] Read failed — check wiring and retry after %ums\n",
//                       sensor.name(), AM2302Sensor::MIN_READ_INTERVAL_MS);
//         return;
//     }

//     const char *tLabel = "";
//     switch (tUnit)
//     {
//     case TemperatureUnit::Celsius:
//         tLabel = "°C";
//         break;
//     case TemperatureUnit::Fahrenheit:
//         tLabel = "°F";
//         break;
//     case TemperatureUnit::Kelvin:
//         tLabel = " K";
//         break;
//     }

//     Serial.printf("[%s]  Temp: %.2f%s   Humidity: %.2f%%\n",
//                   sensor.name(),
//                   r.temperatureAs(tUnit),
//                   tLabel,
//                   r.humidityAs(hUnit));
// }

// // ─── Setup / loop ─────────────────────────────────────────────────────────────

// void setup()
// {
//     Serial.begin(115200);
//     delay(500);

//     if (!sensor.begin())
//     {
//         Serial.printf("Failed to initialise %s\n", sensor.name());
//     }
//     else
//     {
//         Serial.printf("%s ready on GPIO %d\n", sensor.name(), PIN_AM2302);
//     }

//     // Allow sensor to stabilise after power-on
//     delay(AM2302Sensor::MIN_READ_INTERVAL_MS);
// }

// void loop()
// {
//     SensorReading r = sensor.read();

//     // ── Raw values (always Celsius / relative %) ─────────────────────────────
//     if (r.valid)
//     {
//         Serial.printf("  Raw  →  %.2f °C  /  %.2f %%RH\n",
//                       r.temperature, r.humidity);
//     }

//     // ── Converted values ─────────────────────────────────────────────────────
//     printReading(r, TemperatureUnit::Celsius);
//     printReading(r, TemperatureUnit::Fahrenheit);
//     printReading(r, TemperatureUnit::Kelvin);

//     Serial.println("---");

//     // Respect the AM2302's 2-second minimum between reads
//     delay(AM2302Sensor::MIN_READ_INTERVAL_MS);
// }