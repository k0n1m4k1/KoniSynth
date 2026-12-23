// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación. No depende de nada más que de <cmath>.
#pragma once

//==============================================================================
// Plegador del Buchla 259 (Complex Waveform Generator, 1970): cinco celdas en paralelo con la vía directa.
// Fuente: Esqueda, Pöntynen, Välimäki y Parker, "Virtual Analog Buchla 259 Wavefolder", DAFx-17 (Edimburgo, 2017), ecuaciones
// (9) y (13)-(20) y tabla 1. Sin los mandos Symmetry y Order del original, que el artículo no estudia (Symmetry es aquí una
// tensión continua a la entrada, como en el plegador senoidal).
// Cada celda es 0 hasta su umbral y recta después: V_k = g_k·(|V| - θ_k)·signo, con θ_k = 6 V·R1/R2 y
// g_k = R2·R3 / (R1·R3 + R2·R3 + R1·R2). Sumadas con la ganancia del mezclador, w_k = c_k·g_k:
//  celda     1        4        2         5        3
//  θ (V)     0,6      1,8      2,994     4,08     5,46
//  w        -10      10,13514 -10,46602  9,72132  -6,06183     directa: 5
namespace Buchla259
{
constexpr int numCells = 5;
constexpr double threshold[numCells] { 0.6, 1.8, 2.994, 4.08, 5.46 };
constexpr double weight[numCells] { -10.0, 10.13514, -10.46602, 9.72132, -6.06183 };
constexpr double direct = 5.0;
constexpr double filterHz = 1326.3; // paso bajo de un polo de la salida: 1 / (2π·1,2 MΩ·100 pF)

inline double shape (double v)
{
    const auto a = std::abs (v);
    auto y = direct * a;
    for (int k = 0; k < numCells; ++k)
        if (a > threshold[k]) y += weight[k] * (a - threshold[k]);
    return v < 0.0 ? -y : y;
}

inline double integral (double v) // primitiva de shape (par)
{
    const auto a = std::abs (v);
    auto y = 0.5 * direct * a * a;
    for (int k = 0; k < numCells; ++k)
        if (a > threshold[k]) y += 0.5 * weight[k] * (a - threshold[k]) * (a - threshold[k]);
    return y;
}

// Antialiasing por primitiva (ADAA de primer orden) de las esquinas. Medido en réplica a 2·fs = 96 kHz, seno de 4186 Hz y 6 V:
// aliasing / señal -15,5 dB sin él, -51,1 dB con él (262 Hz: -61,5 y -88,7 dB)
inline double process (double v, double& previous)
{
    const auto d = v - previous;
    const auto y = std::abs (d) > 1.0e-4 ? (integral (v) - integral (previous)) / d : shape (0.5 * (v + previous));
    previous = v;
    return y;
}
} // namespace Buchla259
