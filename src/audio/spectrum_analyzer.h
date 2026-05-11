#pragma once

#include <stdint.h>

#include "config/app_config.h"

class SpectrumAnalyzer
{
public:
    SpectrumAnalyzer();
    void begin();
    void process(const int32_t *samples, int count);
    const float *levels() const;

private:
    void initBarBins();

    int _binEdges[config::display::NUM_BARS + 1];
    float _barLevels[config::display::NUM_BARS];
    float _fftBuffer[config::spectrum::FFT_SAMPLES * 2];
    float _window[config::spectrum::FFT_SAMPLES];
};
