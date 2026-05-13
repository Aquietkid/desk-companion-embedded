#pragma once

#include <stdint.h>
#include <driver/i2s.h>

namespace config
{
    namespace display
    {
        static constexpr int WIDTH = 128;
        static constexpr int HEIGHT = 64;
        static constexpr int NUM_BARS = 8;
        static constexpr int BAR_WIDTH = 14;
        static constexpr int BAR_GAP = 2;
        static constexpr int BAR_MAX_HEIGHT = 56;
    } // namespace display

    namespace spectrum
    {
        static constexpr int FFT_SAMPLES = 512; // Must be a power of two.
        static constexpr float NOISE_DB = -55.0f;
        static constexpr float MAX_DB = -10.0f;
    } // namespace spectrum

    namespace render
    {
        static constexpr unsigned long PEAK_HOLD_MS = 800;
        static constexpr float PEAK_DECAY_PER_SECOND = 1.2f;
    } // namespace render

    namespace pins
    {
        // Display
        static constexpr uint8_t SDA = 23;
        static constexpr uint8_t SCL = 22;

        // Temp/Humidity Sensor
        static constexpr uint8_t AM2302 = 27;

        // Microphone
        static constexpr int I2S_WS = 25;
        static constexpr int I2S_SCK = 26;
        static constexpr int I2S_SD = 33;
    } // namespace pins

    namespace audio
    {
        static constexpr i2s_port_t I2S_PORT_MIC = I2S_NUM_0;
        static constexpr i2s_port_t I2S_PORT_SPK = I2S_NUM_1;
        static constexpr int SAMPLE_RATE = 16000;
        static constexpr int BUFFER_SAMPLES = 1024;

    } // namespace audio

    namespace mqtt
    {
        static constexpr const char* TOPIC_TEMP = "fastnu/companion/sensors/temp";
        static constexpr const char* TOPIC_HUMIDITY = "fastnu/companion/sensors/humidity";
        static constexpr const char* TOPIC_EMOTION = "fastnu/companion/display/emotion";
        static constexpr const char* TOPIC_SERVO = "fastnu/companion/control/servo";
        static constexpr int RECONNECT_INTERVAL_MS = 5000;
        static constexpr int PUBLISH_INTERVAL_MS = 10000;
    } // namespace mqtt
} // namespace config
