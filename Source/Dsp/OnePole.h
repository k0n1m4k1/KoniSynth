// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Filtros de un polo de las cajas de ritmos. Se incluye desde KoniSynth.cpp antes de los motores que los usan.
#pragma once

#include <cmath>

//==============================================================================
// Paso bajo de un polo (transformada bilineal de un RC)
struct OnePoleLp
{
    double b0 = 1.0, a1 = 0.0, x1 = 0.0, y1 = 0.0;
    void set (double f, double sr)
    {
        const auto k = std::tan (juce::MathConstants<double>::pi * juce::jlimit (1.0, 0.45 * sr, f) / sr);
        b0 = k / (1.0 + k);
        a1 = (k - 1.0) / (k + 1.0);
    }
    double process (double x)
    {
        const auto y = b0 * (x + x1) - a1 * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

// Paso alto de un polo (transformada bilineal de un RC)
struct OnePoleHp
{
    double b0 = 1.0, a1 = 0.0, x1 = 0.0, y1 = 0.0;
    void set (double f, double sr)
    {
        const auto k = std::tan (juce::MathConstants<double>::pi * f / sr);
        b0 = 1.0 / (1.0 + k);
        a1 = (k - 1.0) / (k + 1.0);
    }
    double process (double x)
    {
        const auto y = b0 * (x - x1) - a1 * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};
