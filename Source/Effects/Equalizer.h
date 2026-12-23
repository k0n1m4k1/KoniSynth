// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación; usa las declaraciones previas de
// KoniSynth.cpp (JUCE, Params). No es una cabecera independiente.
#pragma once

//==============================================================================
// Ecualizador paramétrico de 6 etapas (tras la válvula, antes de la modulación: el sitio del EQ de un ampli; la reverb y el
// eco reciben el tono ya ecualizado). Etapas, en este orden:
//   Low Cut (paso alto Butterworth de 12/24/48 dB/oct o de un polo, 6 dB/oct) · Low (estante, pendiente S = 1, o campana con
//   su Q: Low Shape) · Mid 1 y Mid 2
//   (picos con Q) · High (estante, S = 1) · High Cut (paso bajo Butterworth 12/24/48 dB/oct o de un polo) · Output (dB).
// 6 dB/oct es el HPF de un polo del Juno-60 (placa de chorus, IC5: C29/C28/C27 = 0,022/0,01/0,0047 µF contra R66 470 kΩ ∥
// R69 33 kΩ, que entra en la entrada en corriente del VCA µPC1252H2; Service Notes, 1983, p. 11): posiciones 1-3 a 235, 516 y
// 1098 Hz, calculado (la tolerancia de los condensadores no está medida). La 0 es plana.
// Coeficientes del "Audio EQ Cookbook" de R. Bristow-Johnson (fórmulas estándar; transformada bilineal con frecuencia
// prewarpeada en cada etapa, así la frecuencia central es exacta). Butterworth de orden 2N: N secciones con
// Q_k = 1 / (2·cos((2k-1)·π / (4N))) (12 dB: 0,7071; 24 dB: 0,5412 y 1,3066).
// Sin zipper: cada parámetro se suaviza (frecuencias en escala logarítmica, ganancias en dB) con constante de 20 ms y los
// coeficientes se recalculan cada 32 muestras. Estructura transpuesta de forma directa II (estable con cambios lentos).
// Coste: 10 biquads × 2 canales como máximo = ~200 operaciones por muestra estéreo. Latencia: 0.
namespace Eq
{
struct Coeffs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

inline Coeffs normalise (double b0, double b1, double b2, double a0, double a1, double a2)
{
    return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
}

inline double w0Of (double f, double fs) { return juce::MathConstants<double>::twoPi * juce::jlimit (5.0, 0.49 * fs, f) / fs; }

inline Coeffs peak (double f, double gainDb, double q, double fs)
{
    const auto a = std::pow (10.0, gainDb / 40.0), w = w0Of (f, fs), alpha = std::sin (w) / (2.0 * q), c = std::cos (w);
    return normalise (1 + alpha * a, -2 * c, 1 - alpha * a, 1 + alpha / a, -2 * c, 1 - alpha / a);
}

inline Coeffs lowShelf (double f, double gainDb, double fs)
{
    const auto a = std::pow (10.0, gainDb / 40.0), w = w0Of (f, fs), c = std::cos (w);
    const auto beta = 2.0 * std::sqrt (a) * std::sin (w) / 2.0 * std::sqrt (2.0); // 2·√A·α con S = 1
    return normalise (a * ((a + 1) - (a - 1) * c + beta), 2 * a * ((a - 1) - (a + 1) * c), a * ((a + 1) - (a - 1) * c - beta),
                      (a + 1) + (a - 1) * c + beta, -2 * ((a - 1) + (a + 1) * c), (a + 1) + (a - 1) * c - beta);
}

inline Coeffs highShelf (double f, double gainDb, double fs)
{
    const auto a = std::pow (10.0, gainDb / 40.0), w = w0Of (f, fs), c = std::cos (w);
    const auto beta = 2.0 * std::sqrt (a) * std::sin (w) / 2.0 * std::sqrt (2.0);
    return normalise (a * ((a + 1) + (a - 1) * c + beta), -2 * a * ((a - 1) + (a + 1) * c), a * ((a + 1) + (a - 1) * c - beta),
                      (a + 1) - (a - 1) * c + beta, 2 * ((a - 1) - (a + 1) * c), (a + 1) - (a - 1) * c - beta);
}

inline Coeffs highPass (double f, double q, double fs)
{
    const auto w = w0Of (f, fs), alpha = std::sin (w) / (2.0 * q), c = std::cos (w);
    return normalise ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + alpha, -2 * c, 1 - alpha);
}

inline Coeffs lowPass (double f, double q, double fs)
{
    const auto w = w0Of (f, fs), alpha = std::sin (w) / (2.0 * q), c = std::cos (w);
    return normalise ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + alpha, -2 * c, 1 - alpha);
}

// Primer orden (6 dB/oct, un polo, -3 dB exactos en f): bilineal con K = tan(w/2) prewarpeada. HP: (1 - z^-1)/(1+K + (K-1)z^-1);
// LP: K·(1 + z^-1)/(1+K + (K-1)z^-1)
inline Coeffs highPass1 (double f, double fs)
{
    const auto k = std::tan (0.5 * w0Of (f, fs));
    return normalise (1.0, -1.0, 0.0, 1.0 + k, k - 1.0, 0.0);
}

inline Coeffs lowPass1 (double f, double fs)
{
    const auto k = std::tan (0.5 * w0Of (f, fs));
    return normalise (k, k, 0.0, 1.0 + k, k - 1.0, 0.0);
}

// Q de la sección k (0..n-1) de un Butterworth de orden 2n
inline double butterQ (int k, int n) { return 1.0 / (2.0 * std::cos ((2.0 * k + 1.0) * juce::MathConstants<double>::pi / (4.0 * n))); }

// Ajustes de un instante (valores reales de los parámetros)
struct Settings
{
    double lowCut = 20, highCut = 20000, lowFreq = 100, lowGain = 0, mid1Freq = 400, mid1Gain = 0, mid1Q = 1,
           mid2Freq = 2500, mid2Gain = 0, mid2Q = 1, highFreq = 8000, highGain = 0, outputDb = 0;
    int lowCutOrder = 1, highCutOrder = 1; // secciones de 2.º orden: 1 = 12 dB/oct, 2 = 24, 4 = 48; 0 = una de 1.er orden (6 dB/oct)
    bool lowBell = false; double lowQ = 1;  // banda Low: estante (por defecto) o campana con Q
};

// Bypass por etapa (0 Low Cut, 1 Low, 2 Mid 1, 3 Mid 2, 4 High, 5 High Cut): una etapa apagada pasa a su valor neutro
// (ganancia 0 dB, corte en el extremo). El audio llega a él con el suavizado de 20 ms de los ajustes: sin clic al conmutar
inline void bypass (Settings& s, const std::array<bool, 6>& on)
{
    if (! on[0]) s.lowCut = 20.0;
    if (! on[1]) s.lowGain = 0.0;
    if (! on[2]) s.mid1Gain = 0.0;
    if (! on[3]) s.mid2Gain = 0.0;
    if (! on[4]) s.highGain = 0.0;
    if (! on[5]) s.highCut = 20000.0;
}

// Secciones en 12 posiciones fijas (0-3 Low Cut, 4 Low, 5 Mid 1, 6 Mid 2, 7 High, 8-11 High Cut). Las inactivas (ganancia
// 0 dB, corte en el extremo o sección de un orden menor) son la identidad: en posiciones fijas el estado de cada filtro
// no cambia de sitio al activarse otra etapa, así que no hay que vaciarlo (vaciarlo provocaría un clic)
inline bool identity (const Coeffs& c) { return c.b0 == 1.0 && c.b1 == 0.0 && c.b2 == 0.0 && c.a1 == 0.0 && c.a2 == 0.0; }

inline int sections (const Settings& s, double fs, std::array<Coeffs, 12>& out)
{
    out.fill (Coeffs {});
    if (s.lowCut > 20.5)
    {
        if (s.lowCutOrder == 0) out[0] = highPass1 (s.lowCut, fs);
        for (int k = 0; k < s.lowCutOrder; ++k) out[(size_t) k] = highPass (s.lowCut, butterQ (k, s.lowCutOrder), fs);
    }
    if (std::abs (s.lowGain) > 0.01)  out[4] = s.lowBell ? peak (s.lowFreq, s.lowGain, s.lowQ, fs) : lowShelf (s.lowFreq, s.lowGain, fs);
    if (std::abs (s.mid1Gain) > 0.01) out[5] = peak (s.mid1Freq, s.mid1Gain, s.mid1Q, fs);
    if (std::abs (s.mid2Gain) > 0.01) out[6] = peak (s.mid2Freq, s.mid2Gain, s.mid2Q, fs);
    if (std::abs (s.highGain) > 0.01) out[7] = highShelf (s.highFreq, s.highGain, fs);
    if (s.highCut < 19900.0 && s.highCut < 0.49 * fs)
    {
        if (s.highCutOrder == 0) out[8] = lowPass1 (s.highCut, fs);
        for (int k = 0; k < s.highCutOrder; ++k) out[(size_t) (8 + k)] = lowPass (s.highCut, butterQ (k, s.highCutOrder), fs);
    }
    return 12;
}

// Respuesta en dB a la frecuencia f (para la curva de la UI): producto de |H(e^{jw})| de cada sección
inline double responseDb (const Settings& s, double fs, double f)
{
    std::array<Coeffs, 12> c;
    const auto n = sections (s, fs, c);
    const std::complex<double> z1 = std::polar (1.0, -juce::MathConstants<double>::twoPi * f / fs), z2 = z1 * z1;
    double mag = std::pow (10.0, s.outputDb / 20.0);
    for (int i = 0; i < n; ++i)
    {
        const auto& k = c[(size_t) i];
        mag *= std::abs ((k.b0 + k.b1 * z1 + k.b2 * z2) / (1.0 + k.a1 * z1 + k.a2 * z2));
    }
    return 20.0 * std::log10 (std::max (mag, 1e-9));
}
} // namespace Eq

struct Equalizer
{
    void prepare (double sr)
    {
        fs = sr;
        reset();
    }

    void reset()
    {
        for (auto& ch : state) for (auto& z : ch) z = { 0.0, 0.0 };
        primed = false;
    }

    void process (juce::AudioBuffer<float>& buffer, const Eq::Settings& target)
    {
        if (! primed) { current = target; primed = true; }
        const auto chans = juce::jmin (2, buffer.getNumChannels());
        const auto n = buffer.getNumSamples();
        constexpr int chunk = 32;
        for (int start = 0; start < n; start += chunk)
        {
            // Constante de 20 ms con la longitud real del tramo: con bloques de menos de 32 muestras (o el último trozo) un
            // k fijo de 32 aceleraba la transición (τ = 10 ms con bloques de 16)
            const auto len = juce::jmin (chunk, n - start);
            smooth (target, 1.0 - std::exp (-(double) len / (0.020 * fs)));
            std::array<Eq::Coeffs, 12> c;
            const auto ns = Eq::sections (current, fs, c);
            std::array<bool, 12> active {};
            for (int sct = 0; sct < ns; ++sct) active[(size_t) sct] = ! Eq::identity (c[(size_t) sct]);
            const auto gain = std::pow (10.0, current.outputDb / 20.0);
            for (int ch = 0; ch < chans; ++ch)
            {
                auto* x = buffer.getWritePointer (ch, start);
                auto& st = state[(size_t) ch];
                for (int i = 0; i < len; ++i)
                {
                    double v = x[i];
                    for (int s = 0; s < ns; ++s)
                    {
                        if (! active[(size_t) s]) continue;
                        const auto& q = c[(size_t) s];
                        auto& z = st[(size_t) s];
                        const auto y = q.b0 * v + z.first;
                        z.first = q.b1 * v - q.a1 * y + z.second;
                        z.second = q.b2 * v - q.a2 * y;
                        v = y;
                    }
                    x[i] = (float) (v * gain);
                }
            }
        }
    }

private:
    void smooth (const Eq::Settings& t, double k)
    {
        auto lin = [k] (double& c, double v) { c += (v - c) * k; };
        auto logf = [k] (double& c, double v) { c = std::exp (std::log (c) + (std::log (v) - std::log (c)) * k); };
        logf (current.lowCut, t.lowCut); logf (current.highCut, t.highCut); logf (current.lowFreq, t.lowFreq);
        logf (current.mid1Freq, t.mid1Freq); logf (current.mid2Freq, t.mid2Freq); logf (current.highFreq, t.highFreq);
        logf (current.mid1Q, t.mid1Q); logf (current.mid2Q, t.mid2Q); logf (current.lowQ, t.lowQ);
        lin (current.lowGain, t.lowGain); lin (current.mid1Gain, t.mid1Gain); lin (current.mid2Gain, t.mid2Gain);
        lin (current.highGain, t.highGain); lin (current.outputDb, t.outputDb);
        current.lowCutOrder = t.lowCutOrder; current.highCutOrder = t.highCutOrder; // discretos: al instante
        current.lowBell = t.lowBell;
    }

    double fs = 48000.0;
    Eq::Settings current;
    bool primed = false;
    std::array<std::array<std::pair<double, double>, 12>, 2> state {};
};
