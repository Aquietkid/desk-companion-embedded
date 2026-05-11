#pragma once

#include <U8g2lib.h>

#include "config/app_config.h"

class SpectrumRenderer
{
public:
    explicit SpectrumRenderer(U8G2 &display);
    void render(const float *levels);

private:
    U8G2 &_display;
    float _barPeaks[config::display::NUM_BARS];
    unsigned long _peakHeldAt[config::display::NUM_BARS];
    unsigned long _lastDrawAt;
};
