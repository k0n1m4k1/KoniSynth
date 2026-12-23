// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// Filtro de formantes: 5 formantes (F1-F5) de la tabla de formantes cantados del manual de Csound, Appendix D (csound.com/docs/
// manual/MiscFormants.html; comprobada contra la página el 2026-12-19): Male = "bass", Female = "soprano".
// Estructura: la rama paralela del sintetizador de formantes de Klatt (D. H. Klatt, "Software for a cascade/parallel formant
// synthesizer", JASA 67(3), 1980): resonadores de dos polos y = A·x + B·y1 + C·y2 (A = 1 - B - C), F2-F5 alimentados con la
// primera diferencia de la entrada y signos alternos (+ - + - +). Con 3 pasa-banda del mismo signo (hasta la 1.2.1) las bandas
// vecinas se restaban entre los picos y los valles eran demasiado hondos; faltaba F4-F5 (2,4-3,9 kHz: el "formante del
// cantante"); y los graves caían: medidas de scratchpad/formant_klatt.py sobre las 10 vocales (calculado):
//   error de los picos frente a la tabla: 12,5 dB -> < 1 dB en los picos por encima de -35 dB (F5 a -40/-60 dB queda bajo
//   las faldas de las otras ramas: inalcanzable); valle medio -21,4 -> -17,6 dB (la cascada física da -20,0); 130 Hz respecto
//   a F1: -25,4 -> -16,6 dB (cascada -19,1).
// Ganancias de rama: las de la tabla, corregidas por iteración (prepare) para que el pico de cada formante quede en su nivel
// pese a la suma de las faldas de las demás; corrección acotada a ±12 dB. Vocal continua 0..4 (A E I O U): F se interpola en
// log2, ganancia en dB y BW linealmente entre las vocales vecinas. Shift multiplica F y BW por 2^(st/12). Morph: LFO seno que
// barre ±Depth vocales alrededor de Vowel. Compensación ×5,7 (+15,1 dB): mismo nivel medio que el filtro anterior con una
// sierra (C3-C4 bass, C4-C6 soprano; scratchpad/formant_comp.py). Coeficientes recalculados cada 32 muestras.
// Tune F1 (formantTune): afinación de resonancias de las sopranos (Henrich, Smith y Wolfe, JASA 129(2), 2011; Joliveau, Smith
// y Wolfe, Nature 427, 2004): R1 cerca de f0 cuando f0 supera la R1 del habla, y la mayoría a la vez R2 cerca de 2f0; con f0
// algo por debajo de la resonancia (Titze 1988, 2008, citado ahí). Aquí, si k·f0 supera F1: F1 = k·f0 y F2 = max(F2, 2k·f0),
// k = 1,1 [E]: con k = 1 el fundamental cae en la cresta de F1 (BW 40-60 Hz) y la nota afinada salta 9-19 dB sobre sus
// vecinas; con 1,1 el nivel sigue la curva natural (O femenina, G4-C6: -8,9 / -8,4 / -10,2 / -11,6 / -14,0 dB; modelo del
// filtro, scratchpad/tune_model.py). F3-F5, como mínimo en el anterior. f0: la nota más aguda que suena (procesador,
// lowestSynthHz), suavizada con un polo de 20 ms [E]; al soltar todo se conserva la última. Sin afinar, la tabla tal cual.
// La más grave y no la más aguda: el filtro es uno para todo el acorde y con la aguda (E5 en un acorde E4-E5) F1 subía a
// 725 Hz y F2 a 1450 Hz, la plantilla de una A, para todas las notas; con la grave la vocal se conserva y una nota sola o una
// línea melódica se afinan igual.
// Model = Tract: los F1-F5 y sus anchos de banda salen del tracto vocal de Story (2008, funciones de área por resonancia
// magnética) con un modelo de línea de transmisión con pérdidas (TractFormants.h, generado por tools/gen_tract_formants.py;
// error medio 2,6 % frente a los formantes que calcula Story). Ocho resonadores de Klatt (F1-F8) en CASCADA, cada uno con ganancia 1
// en continua: los niveles relativos de los formantes salen solos del modelo, como en la rama en cascada de Klatt (1980), sin
// tabla de ganancias. F6-F8 hacen de corrección de polos superiores (Klatt 1980): con solo F1-F5 la salida caía 14-45 dB
// por encima de 4 kHz frente a Table (medido, Vowel Morph Pad) y sonaba apagada con un silbido. Female: tracto 0,85 veces más corto, formantes ×1/0,85 [E: proporción típica mujer/hombre, sin fuente
// verificada]. Compensación de nivel: tractComp (medida, abajo).
#include "TractFormants.h"
struct FormantFilter
{
    static constexpr int numFormants = 5, maxResonators = TractFormants::numFormants;
    struct Vowel { float f[numFormants], a[numFormants], bw[numFormants]; };
    static constexpr Vowel table[2][5] = {
        { { { 600, 1040, 2250, 2450, 2750 }, { 0, -7, -9, -9, -20 },    { 60, 70, 110, 120, 130 } },    // bass A (Table D.6)
          { { 400, 1620, 2400, 2800, 3100 }, { 0, -12, -9, -12, -18 },  { 40, 80, 100, 120, 120 } },    // E (D.7)
          { { 250, 1750, 2600, 3050, 3340 }, { 0, -30, -16, -22, -28 }, { 60, 90, 100, 120, 120 } },    // I (D.8)
          { { 400, 750, 2400, 2600, 2900 },  { 0, -11, -21, -20, -40 }, { 40, 80, 100, 120, 120 } },    // O (D.9)
          { { 350, 600, 2400, 2675, 2950 },  { 0, -20, -32, -28, -36 }, { 40, 80, 100, 120, 120 } } },  // U (D.10)
        { { { 800, 1150, 2900, 3900, 4950 }, { 0, -6, -32, -20, -50 },  { 80, 90, 120, 130, 140 } },    // soprano A (D.16)
          { { 350, 2000, 2800, 3600, 4950 }, { 0, -20, -15, -40, -56 }, { 60, 100, 120, 150, 200 } },   // E (D.17)
          { { 270, 2140, 2950, 3900, 4950 }, { 0, -12, -26, -26, -44 }, { 60, 90, 100, 120, 120 } },    // I (D.18)
          { { 450, 800, 2830, 3800, 4950 },  { 0, -11, -22, -22, -50 }, { 40, 80, 100, 120, 120 } },    // O (D.19)
          { { 325, 700, 2700, 3800, 4950 },  { 0, -16, -35, -40, -60 }, { 50, 60, 170, 180, 200 } } },  // U (D.20)
    };

    void prepare (double sr)
    {
        sampleRate = sr;
        for (int v = 0; v < 2; ++v)
            for (int k = 0; k < 5; ++k)
                solveGains (table[v][k], gainDb[v][k]);
        reset();
    }
    void reset() { state = {}; lfoPhase = 0.0; countdown = 0; trackHz = 0.0; }

    // f0Hz: nota más grave que suena con Tune F1 (0 = sin afinación o sin notas)
    void process (juce::AudioBuffer<float>& buffer, const Params& p, double f0Hz)
    {
        const auto smooth = 1.0 - std::exp (-32.0 / (0.020 * sampleRate)); // 20 ms, por paso de 32 muestras
        const auto voice = juce::jlimit (0, 1, (int) p.formantVoice->load());
        const auto shift = std::exp2 (p.formantShift->load() / 12.0f);
        const auto mix = p.formantMix->load();
        const auto lfoInc = p.formantRate->load() / sampleRate;
        const auto depth = p.formantDepth->load();
        const auto tract = p.formantModel->load() > 0.5f;
        const auto channels = juce::jmin (2, buffer.getNumChannels());

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            if (--countdown <= 0)
            {
                countdown = 32;
                const auto vowel = juce::jlimit (0.0f, 4.0f, p.formantVowel->load() + depth * (float) std::sin (juce::MathConstants<double>::twoPi * lfoPhase));
                if (f0Hz > 0.0)
                    trackHz = trackHz > 0.0 ? trackHz + smooth * (f0Hz - trackHz) : f0Hz;
                else if (p.formantTune->load() < 0.5f)
                    trackHz = 0.0;
                if (tract)
                    setTract (voice, vowel, shift, trackHz);
                else
                    setVowel (voice, vowel, shift, trackHz);
            }
            lfoPhase += lfoInc;
            if (lfoPhase >= 1.0) lfoPhase -= 1.0;

            for (int ch = 0; ch < channels; ++ch)
            {
                const auto x = buffer.getSample (ch, i);
                auto& s = state[(size_t) ch];
                const auto dx = x - s.x1; // primera diferencia (F2-F5)
                s.x1 = x;
                float wet = 0.0f;
                if (tract) // cascada: cada resonador alimenta al siguiente
                {
                    auto y = x;
                    for (int b = 0; b < maxResonators; ++b)
                    {
                        auto& z = s.r[(size_t) b];
                        const auto& c = coef[(size_t) b];
                        y = c.a * y + c.b * z.y1 + c.c * z.y2;
                        z.y2 = z.y1;
                        z.y1 = y;
                    }
                    buffer.setSample (ch, i, x + mix * (tractComp * y - x));
                    continue;
                }
                for (int b = 0; b < numFormants; ++b)
                {
                    auto& z = s.r[(size_t) b];
                    const auto& c = coef[(size_t) b];
                    const auto y = c.a * (b == 0 ? x : dx) + c.b * z.y1 + c.c * z.y2;
                    z.y2 = z.y1;
                    z.y1 = y;
                    wet += c.gain * y; // ganancia de rama con su signo, ya normalizada al pico
                }
                buffer.setSample (ch, i, x + mix * (5.7f * wet - x));
            }
        }
    }

private:
    struct Coef { float a = 0.0f, b = 0.0f, c = 0.0f, gain = 0.0f; };
    struct Res { float y1 = 0.0f, y2 = 0.0f; };
    struct Channel { float x1 = 0.0f; std::array<Res, maxResonators> r {}; };

    // Resonador de Klatt para F y BW (Hz): coeficientes y módulo de su respuesta en F (con la primera diferencia si diff)
    struct Klatt { double a, b, c, peak; };
    Klatt klatt (double f, double bw, bool diff) const
    {
        const auto t = 1.0 / sampleRate;
        const auto c = -std::exp (-juce::MathConstants<double>::twoPi * bw * t);
        const auto b = 2.0 * std::exp (-juce::MathConstants<double>::pi * bw * t) * std::cos (juce::MathConstants<double>::twoPi * f * t);
        const auto a = 1.0 - b - c;
        const auto w = juce::MathConstants<double>::twoPi * f * t;
        const std::complex<double> e1 = std::polar (1.0, -w), e2 = std::polar (1.0, -2.0 * w);
        auto h = a / (1.0 - b * e1 - c * e2);
        if (diff) h *= 1.0 - e1;
        return { a, b, c, std::abs (h) };
    }

    // Respuesta compleja de una rama (normalizada a su pico) en la frecuencia fr
    std::complex<double> branchAt (double f, double bw, bool diff, double fr) const
    {
        const auto k = klatt (f, bw, diff);
        const auto w = juce::MathConstants<double>::twoPi * fr / sampleRate;
        const std::complex<double> e1 = std::polar (1.0, -w), e2 = std::polar (1.0, -2.0 * w);
        auto h = k.a / (1.0 - k.b * e1 - k.c * e2);
        if (diff) h *= 1.0 - e1;
        return h / k.peak;
    }

    // Ganancias de rama (dB, relativas a F1) que dejan el pico de cada formante en su nivel de la tabla: 30 pasos de punto
    // fijo g *= (objetivo / medido)^0,7 sobre la suma con signos alternos, con g dentro de ±12 dB de la tabla (scratchpad/
    // formant_solve2.py; mismo resultado)
    void solveGains (const Vowel& v, float (&outDb)[numFormants]) const
    {
        double g[numFormants], target[numFormants];
        std::complex<double> h[numFormants][numFormants]; // h[rama][formante]
        for (int i = 0; i < numFormants; ++i)
        {
            target[i] = juce::Decibels::decibelsToGain ((double) v.a[i]);
            g[i] = target[i];
            for (int j = 0; j < numFormants; ++j)
                h[i][j] = branchAt (v.f[i], v.bw[i], i > 0, v.f[j]);
        }
        for (int it = 0; it < 30; ++it)
        {
            double m[numFormants];
            for (int j = 0; j < numFormants; ++j)
            {
                std::complex<double> sum {};
                for (int i = 0; i < numFormants; ++i)
                    sum += (i % 2 == 0 ? 1.0 : -1.0) * g[i] * h[i][j];
                m[j] = std::abs (sum);
            }
            for (int j = 0; j < numFormants; ++j)
            {
                const auto rel = m[j] / juce::jmax (m[0], 1.0e-12);
                g[j] *= std::pow (target[j] / juce::jmax (rel, 1.0e-12), 0.7);
            }
            const auto g0 = g[0];
            for (int j = 0; j < numFormants; ++j)
                g[j] = juce::jlimit (target[j] * 0.251189, target[j] * 3.981072, g[j] / g0); // ±12 dB
        }
        for (int j = 0; j < numFormants; ++j)
            outDb[j] = (float) juce::Decibels::gainToDecibels (g[j], -200.0);
    }

    // Coeficientes de la cascada del tracto (Model = Tract) en la vocal v (0..4), con Female, Shift y Tune F1
    void setTract (int voice, float v, float shift, double tuneHz)
    {
        const auto pos = juce::jlimit (0.0f, (float) (TractFormants::numPoints - 1), v * (float) TractFormants::stepsPerVowel);
        const auto i = juce::jmin ((int) pos, TractFormants::numPoints - 2);
        const auto t = pos - (float) i;
        const auto scale = (double) shift * (voice == 1 ? 1.0 / 0.85 : 1.0);
        const auto fAt = [&] (int b) { return scale * std::exp2 ((1.0f - t) * std::log2 (TractFormants::freq[i][b]) + t * std::log2 (TractFormants::freq[i + 1][b])); };
        const auto tuned = 1.1 * tuneHz > fAt (0);
        auto fPrev = 0.0;
        for (int b = 0; b < maxResonators; ++b)
        {
            const auto fTuned = ! tuned ? fAt (b) : b == 0 ? 1.1 * tuneHz : b == 1 ? std::max (fAt (b), 2.2 * tuneHz) : std::max (fAt (b), fPrev);
            const auto f = juce::jlimit (30.0, 0.45 * sampleRate, fTuned);
            fPrev = f;
            const auto bw = scale * ((1.0f - t) * TractFormants::bw[i][b] + t * TractFormants::bw[i + 1][b]);
            const auto k = klatt (f, bw, false);
            auto& c = coef[(size_t) b];
            c.a = (float) k.a;
            c.b = (float) k.b;
            c.c = (float) k.c;
            c.gain = 1.0f;
        }
    }

    void setVowel (int voice, float v, float shift, double tuneHz)
    {
        const auto i = juce::jmin (3, (int) v);
        const auto t = v - (float) i;
        const auto& lo = table[voice][i];
        const auto& hi = table[voice][i + 1];
        const auto fAt = [&] (int b) { return (double) shift * std::exp2 ((1.0f - t) * std::log2 (lo.f[b]) + t * std::log2 (hi.f[b])); };
        const auto tuned = 1.1 * tuneHz > fAt (0); // Tune F1: R1 = 1,1·f0 y R2 >= 2,2·f0 si la nota supera F1
        auto fPrev = 0.0;
        for (int b = 0; b < numFormants; ++b)
        {
            const auto fTuned = ! tuned ? fAt (b) : b == 0 ? 1.1 * tuneHz : b == 1 ? std::max (fAt (b), 2.2 * tuneHz) : std::max (fAt (b), fPrev);
            const auto f = juce::jlimit (30.0, 0.45 * sampleRate, fTuned);
            fPrev = f;
            const auto bw = (double) shift * ((1.0f - t) * lo.bw[b] + t * hi.bw[b]);
            const auto gDb = (1.0f - t) * gainDb[voice][i][b] + t * gainDb[voice][i + 1][b];
            const auto k = klatt (f, bw, b > 0);
            auto& c = coef[(size_t) b];
            c.a = (float) k.a;
            c.b = (float) k.b;
            c.c = (float) k.c;
            c.gain = (float) ((b % 2 == 0 ? 1.0 : -1.0) * juce::Decibels::decibelsToGain ((double) gDb, -200.0) / k.peak);
        }
    }

    double sampleRate = 44100.0, lfoPhase = 0.0, trackHz = 0.0;
    static constexpr float tractComp = 1.0f; // nivel de Tract frente a Table (pendiente de medir)
    int countdown = 0;
    float gainDb[2][5][numFormants] {};
    std::array<Coef, maxResonators> coef {};
    std::array<Channel, 2> state {};
};
