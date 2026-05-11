#include "display/spectrum_renderer.h"

#include <Arduino.h>

#include <string.h>

SpectrumRenderer::SpectrumRenderer(U8G2 &display)
    : _display(display), _lastDrawAt(0)
{
    memset(_barPeaks, 0, sizeof(_barPeaks));
    memset(_peakHeldAt, 0, sizeof(_peakHeldAt));
}

void SpectrumRenderer::render(const float *levels)
{
    const unsigned long now = millis();
    const float dt = (_lastDrawAt == 0) ? 0.0f : (now - _lastDrawAt) / 1000.0f;
    _lastDrawAt = now;

    _display.clearBuffer();

    const int totalWidth = config::display::NUM_BARS * config::display::BAR_WIDTH +
                           (config::display::NUM_BARS - 1) * config::display::BAR_GAP;
    const int xStart = (config::display::WIDTH - totalWidth) / 2;
    const int yBase = config::display::HEIGHT - 2;

    for (int bar = 0; bar < config::display::NUM_BARS; bar++)
    {
        const int x = xStart + bar * (config::display::BAR_WIDTH + config::display::BAR_GAP);
        const float level = levels[bar];

        if (level >= _barPeaks[bar])
        {
            _barPeaks[bar] = level;
            _peakHeldAt[bar] = now;
        }
        else if (now - _peakHeldAt[bar] > config::render::PEAK_HOLD_MS)
        {
            _barPeaks[bar] -= config::render::PEAK_DECAY_PER_SECOND * dt;
            if (_barPeaks[bar] < level)
            {
                _barPeaks[bar] = level;
            }
            if (_barPeaks[bar] < 0.0f)
            {
                _barPeaks[bar] = 0.0f;
            }
        }

        const int barHeight = static_cast<int>(level * config::display::BAR_MAX_HEIGHT);
        const int yBar = yBase - barHeight;
        const int yPeak = yBase - static_cast<int>(_barPeaks[bar] * config::display::BAR_MAX_HEIGHT);

        if (barHeight > 0)
        {
            _display.drawBox(x, yBar, config::display::BAR_WIDTH, barHeight);
        }
        _display.drawHLine(x, yPeak - 1, config::display::BAR_WIDTH);
    }

    _display.sendBuffer();
}
