#include "audio/spectrum_analyzer.h"

#include <Arduino.h>
#include <esp_dsp.h>

#include <math.h>
#include <string.h>

SpectrumAnalyzer::SpectrumAnalyzer()
{
    memset(_binEdges, 0, sizeof(_binEdges));
    memset(_barLevels, 0, sizeof(_barLevels));
    memset(_fftBuffer, 0, sizeof(_fftBuffer));
    memset(_window, 0, sizeof(_window));
}

void SpectrumAnalyzer::begin()
{
    ESP_ERROR_CHECK(dsps_fft2r_init_fc32(NULL, config::spectrum::FFT_SAMPLES));
    dsps_wind_hann_f32(_window, config::spectrum::FFT_SAMPLES);
    initBarBins();
}

void SpectrumAnalyzer::process(const int32_t *samples, int count)
{
    const int n = (count < config::spectrum::FFT_SAMPLES) ? count : config::spectrum::FFT_SAMPLES;

    double mean = 0;
    for (int i = 0; i < n; i++)
    {
        mean += static_cast<double>(samples[i] >> 8);
    }
    mean /= n;

    for (int i = 0; i < n; i++)
    {
        const float sample = static_cast<float>((samples[i] >> 8) - static_cast<int32_t>(mean)) * _window[i];
        _fftBuffer[2 * i] = sample;
        _fftBuffer[2 * i + 1] = 0.0f;
    }

    for (int i = n; i < config::spectrum::FFT_SAMPLES; i++)
    {
        _fftBuffer[2 * i] = 0.0f;
        _fftBuffer[2 * i + 1] = 0.0f;
    }

    dsps_fft2r_fc32(_fftBuffer, config::spectrum::FFT_SAMPLES);
    dsps_bit_rev_fc32(_fftBuffer, config::spectrum::FFT_SAMPLES);

    float magnitude[config::spectrum::FFT_SAMPLES / 2];
    for (int k = 0; k < config::spectrum::FFT_SAMPLES / 2; k++)
    {
        const float re = _fftBuffer[2 * k];
        const float im = _fftBuffer[2 * k + 1];
        magnitude[k] = sqrtf(re * re + im * im);
    }

    for (int bar = 0; bar < config::display::NUM_BARS; bar++)
    {
        float sum = 0.0f;
        int countBins = 0;

        for (int k = _binEdges[bar]; k < _binEdges[bar + 1]; k++)
        {
            sum += magnitude[k];
            countBins++;
        }

        const float avgMagnitude = (countBins > 0) ? (sum / countBins) : 0.0f;

        float normalized = avgMagnitude / (config::spectrum::FFT_SAMPLES * 8388608.0f * 0.5f);
        if (normalized < 1e-7f)
        {
            normalized = 1e-7f;
        }

        const float db = 20.0f * log10f(normalized);
        float level = (db - config::spectrum::NOISE_DB) / (config::spectrum::MAX_DB - config::spectrum::NOISE_DB);
        level = constrain(level, 0.0f, 1.0f);

        const float alpha = (level > _barLevels[bar]) ? 0.6f : 0.25f;
        _barLevels[bar] += alpha * (level - _barLevels[bar]);
    }
}

const float *SpectrumAnalyzer::levels() const
{
    return _barLevels;
}

void SpectrumAnalyzer::initBarBins()
{
    constexpr float lowFreq = 80.0f;
    constexpr float highFreq = 7000.0f;

    for (int i = 0; i <= config::display::NUM_BARS; i++)
    {
        const float freq = lowFreq * powf(highFreq / lowFreq, static_cast<float>(i) / config::display::NUM_BARS);
        int bin = static_cast<int>(freq * config::spectrum::FFT_SAMPLES / config::audio::SAMPLE_RATE);
        bin = constrain(bin, 1, config::spectrum::FFT_SAMPLES / 2 - 1);
        _binEdges[i] = bin;
    }
}
