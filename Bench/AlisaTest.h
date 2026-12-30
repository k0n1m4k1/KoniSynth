// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// alisatest: el motor de las Alisa 1377 y 1387 (Source/Engines/Alisa.h) contra las cifras de su modelo de referencia en
// Python (User/Alisa/tools/test_figures.py). La incluye KoniBench.cpp
#pragma once

#include <cstdio>
#include <limits>
#include <string>

#include "../Source/Engines/Alisa.h"

namespace AlisaTest
{
using Signal = std::vector<double>;
using Alisa::Model;

static constexpr double usualRate = 48000.0;
static constexpr double middleC = 261.6256; // nota 60, Hz

struct Checks
{
    int numFailed = 0;

    void closeTo (const std::string& what, double got, double expected, double tolerance)
    {
        const auto isGood = std::abs (got - expected) <= tolerance; // con un NaN, falso
        std::printf ("%s %-62s -> %.4g (esperado %.4g, margen %.2g)\n", isGood ? "OK   " : "FALLO", what.c_str(),
                     got, expected, tolerance);
        if (! isGood)
            ++numFailed;
    }

    void isTrue (const std::string& what, bool isGood)
    {
        std::printf ("%s %s\n", isGood ? "OK   " : "FALLO", what.c_str());
        if (! isGood)
            ++numFailed;
    }
};

// Las cadenas de JUCE no aceptan acentos en un literal
inline std::string textOf (double value, int numDecimals)
{
    std::array<char, 64> text {};
    std::snprintf (text.data(), text.size(), "%.*f", numDecimals, value);
    return text.data();
}

inline std::string nameOf (Model model)
{
    return model == Model::alisa1377 ? "1377" : "1387";
}

// Un modelo con el filtro abierto, sin deriva y sin ninguna onda
inline Alisa::Controls openControls (Model model)
{
    Alisa::Controls controls;
    controls.model = model;
    controls.saw = false;
    controls.cutoff = 10.0f;
    controls.drift = 0.0f;
    return controls;
}

struct Rig
{
    double sampleRate;
    Alisa::Controls controls;
    Alisa::Machine machine;

    Rig (const Alisa::Controls& newControls, double rate = usualRate) : sampleRate (rate), controls (newControls)
    {
        machine.prepare (sampleRate);
        apply();
        machine.reset (1);
    }

    void apply() { machine.setControls (controls); }
    void press (int note) { machine.noteOn (note, note); }
    void release (int note) { machine.noteOff (note); }

    Signal render (double seconds)
    {
        Signal signal ((size_t) juce::roundToInt (seconds * sampleRate));
        for (auto& sample : signal)
            sample = machine.render();
        return signal;
    }

    // Una nota ya estable
    Signal hold (int note, double seconds)
    {
        press (note);
        render (0.1);
        return render (seconds);
    }
};

//==============================================================================
inline double rms (const Signal& signal)
{
    auto energy = 0.0;
    for (const auto sample : signal)
        energy += sample * sample;
    return std::sqrt (energy / (double) signal.size());
}

inline double decibels (double ratio) { return 20.0 * std::log10 (ratio + 1.0e-12); }

// Infinito si alguna muestra no es un número
inline double largest (const Signal& signal)
{
    auto top = 0.0;
    for (const auto sample : signal)
    {
        if (! std::isfinite (sample))
            return std::numeric_limits<double>::infinity();
        top = std::max (top, std::abs (sample));
    }
    return top;
}

inline double largestStep (const Signal& signal)
{
    auto top = 0.0;
    for (size_t i = 1; i < signal.size(); ++i)
        top = std::max (top, std::abs (signal[i] - signal[i - 1]));
    return top;
}

// Nivel de una frecuencia en dB, con ventana de Blackman
inline double levelAt (const Signal& signal, double sampleRate, double hertz)
{
    auto real = 0.0;
    auto imaginary = 0.0;
    auto total = 0.0;
    const auto turn = juce::MathConstants<double>::twoPi;
    for (size_t i = 0; i < signal.size(); ++i)
    {
        const auto place = turn * (double) i / (double) (signal.size() - 1);
        const auto window = 0.42 - 0.5 * std::cos (place) + 0.08 * std::cos (2.0 * place);
        const auto angle = turn * hertz * (double) i / sampleRate;
        real += signal[i] * window * std::cos (angle);
        imaginary += signal[i] * window * std::sin (angle);
        total += window;
    }
    return decibels (2.0 * std::hypot (real, imaginary) / total);
}

// Frecuencia media por pasos por cero de subida, interpolados
inline double hertzOf (const Signal& signal, double sampleRate)
{
    auto first = 0.0;
    auto last = 0.0;
    auto numCycles = -1;
    for (size_t i = 1; i < signal.size(); ++i)
    {
        if (signal[i - 1] >= 0.0 || signal[i] < 0.0)
            continue;
        const auto place = (double) i - signal[i] / (signal[i] - signal[i - 1]);
        if (numCycles < 0)
            first = place;
        last = place;
        ++numCycles;
    }
    return numCycles > 0 ? numCycles * sampleRate / (last - first) : 0.0;
}

inline double semitonesBetween (double hertz, double reference) { return 12.0 * std::log2 (hertz / reference); }

//==============================================================================
// Leyes de los mandos, en los topes y a la mitad
inline void testLaws (Checks& check)
{
    struct Expected
    {
        float knob;
        double slowLfo;    // 1377, en 1 Гц
        double fastLfo;    // 1377, en 10 Гц
        double lfo1387;
        double cutoff1377; // Hz
        double cutoff1387;
        double interval;   // semitonos
    };
    const std::array<Expected, 3> rows {{
        { 0.0f, 0.389, 4.28, 0.170, 100.0, 100.0, 0.0 },
        { 5.0f, 0.748, 8.23, 1.490, 839.4, 1687.9, 4.88 },
        { 10.0f, 9.505, 104.55, 54.04, 11089.0, 28491.5, 11.70 },
    }};
    for (const auto& row : rows)
    {
        Alisa::Controls controls;
        controls.lfoRate = row.knob;
        controls.cutoff = row.knob;
        controls.interval = row.knob;
        const auto name = "Mando a " + textOf (row.knob, 0) + ": ";
        const auto compare = [&] (const char* what, double got, double expected)
        {
            check.closeTo (name + what, got, expected, 0.003 * expected + 0.001);
        };
        compare ("modulador 1377 lento, Hz", Alisa::Circuit1377::lfoLaw (controls).hertz, row.slowLfo);
        compare ("modulador 1387, Hz", Alisa::Circuit1387::lfoLaw (controls).hertz, row.lfo1387);
        controls.lfoIsFast = true;
        compare ("modulador 1377 rápido, Hz", Alisa::Circuit1377::lfoLaw (controls).hertz, row.fastLfo);
        const auto first = Alisa::Circuit1377::settingsFor (controls);
        const auto second = Alisa::Circuit1387::settingsFor (controls);
        compare ("corte 1377, Hz", std::exp2 (first.cutoffOctaves), row.cutoff1377);
        compare ("corte 1387, Hz", std::exp2 (second.cutoffOctaves), row.cutoff1387);
        compare ("intervalo 1387, semitonos", semitonesBetween (second.intervalRatio, 1.0), row.interval);
    }
}

// El tono es el mismo a cualquier frecuencia de muestreo, y los registros son octavas
inline void testPitch (Checks& check)
{
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        auto controls = openControls (model);
        controls.triangle = true;
        for (const auto rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            Rig rig (controls, rate);
            const auto name = nameOf (model) + " a " + textOf (rate / 1000.0, 1) + " kHz: nota 60, Hz";
            check.closeTo (name, hertzOf (rig.hold (60, 0.4), rate), middleC, 0.05);
        }

        const auto widest = model == Model::alisa1377 ? 2.016 : 1.647;
        controls.tune = 1.0f;
        Rig tuned (controls);
        check.closeTo (nameOf (model) + ": afinación a tope, semitonos",
                       semitonesBetween (hertzOf (tuned.hold (60, 0.4), usualRate), middleC), widest, 0.01);

        controls.tune = 0.0f;
        Rig bent (controls);
        bent.machine.setPitchBend (-2.0);
        check.closeTo (nameOf (model) + ": rueda de tono a -2 semitonos",
                       semitonesBetween (hertzOf (bent.hold (60, 0.4), usualRate), middleC), -2.0, 0.01);
    }

    auto controls = openControls (Model::alisa1377);
    controls.triangle = true;
    controls.octaveUp1 = true;
    Rig both (controls);
    check.closeTo ("1377: +1 y +2 a la vez, Hz", hertzOf (both.hold (60, 0.4), usualRate), middleC, 0.05);
    controls.octaveUp2 = false;
    Rig middle (controls);
    check.closeTo ("1377: +1, Hz", hertzOf (middle.hold (60, 0.4), usualRate), middleC / 2.0, 0.05);
    controls.octaveUp1 = false;
    Rig low (controls);
    check.closeTo ("1377: ninguna octava, Hz", hertzOf (low.hold (60, 0.4), usualRate), middleC / 4.0, 0.05);

    controls = openControls (Model::alisa1387);
    controls.triangle = true;
    controls.register8 = false;
    controls.register16 = true;
    Rig sixteen (controls);
    check.closeTo ("1387: 16', Hz", hertzOf (sixteen.hold (60, 0.4), usualRate), middleC / 2.0, 0.05);
    controls.register16 = false;
    controls.register32 = true;
    Rig thirtyTwo (controls);
    check.closeTo ("1387: 32', Hz", hertzOf (thirtyTwo.hold (60, 0.4), usualRate), middleC / 4.0, 0.05);
}

//==============================================================================
struct Partial
{
    double multiple; // del tono
    double level;    // dB sobre la fundamental
};

// Una onda: valor eficaz y parciales de la nota 60
inline void checkWave (Checks& check, const std::string& name, const Alisa::Controls& controls, double effective,
                       const std::vector<Partial>& partials)
{
    for (const auto rate : { usualRate, 96000.0 })
    {
        Rig rig (controls, rate);
        const auto signal = rig.hold (60, 0.3);
        const auto title = nameOf (controls.model) + " " + name + " a " + textOf (rate / 1000.0, 0) + " kHz: ";
        check.closeTo (title + "nivel, dB", decibels (rms (signal)), decibels (effective), 0.3);
        const auto fundamental = levelAt (signal, rate, middleC);
        for (const auto& partial : partials)
        {
            const auto level = levelAt (signal, rate, partial.multiple * middleC) - fundamental;
            // Los parciales bajos caen junto a un cero de la onda: basta con el orden de magnitud
            const auto margin = partial.level > -25.0 ? 0.6 : 2.0;
            check.closeTo (title + "parcial " + textOf (partial.multiple, 1) + ", dB", level, partial.level, margin);
        }
    }
}

inline void testFirstWaves (Checks& check)
{
    const auto open = openControls (Model::alisa1377);

    auto saw = open;
    saw.saw = true;
    checkWave (check, "sierra", saw, 0.0593, { { 2, -2.1 }, { 3, -19.4 }, { 4, -8.3 }, { 6, -12.0 } });
    auto triangle = open;
    triangle.triangle = true;
    checkWave (check, "triángulo", triangle, 0.1404, { { 3, -21.3 }, { 5, -31.6 } });
    auto pulse = open;
    pulse.pulse = true;
    checkWave (check, "impulso", pulse, 0.1862, { { 3, -9.6 }, { 5, -14.2 } });
    pulse.pulseWidth = 5.0f;
    checkWave (check, "impulso, ancho a 5", pulse, 0.1571, { { 2, -3.8 }, { 3, -13.1 }, { 4, -19.6 } });
    auto folded = open;
    folded.harmonicsOn = true;
    folded.harmonics = 5.0f;
    checkWave (check, "armónicos a 5", folded, 0.1477, { { 3, 6.7 }, { 5, -0.8 }, { 7, -15.1 } });
    folded.harmonics = 10.0f;
    checkWave (check, "armónicos a 10", folded, 0.0666, { { 3, 3.0 }, { 5, -8.2 }, { 7, 3.8 } });
}

inline void testSecondWaves (Checks& check)
{
    const auto open = openControls (Model::alisa1387);

    auto saw = open;
    saw.saw = true;
    checkWave (check, "sierra", saw, 0.0820, { { 1.5, -43.8 }, { 2, -2.1 }, { 3, -19.6 }, { 4, -8.1 } });
    auto pulse = open;
    pulse.pulse = true;
    pulse.pulseWidth = 10.0f;
    checkWave (check, "impulso, ancho a 10", pulse, 0.0680, { { 3, -9.6 }, { 5, -14.0 } });
    pulse.pulseWidth = 0.0f;
    checkWave (check, "impulso, ancho a 0", pulse, 0.0511, { { 2, -1.3 }, { 3, -3.6 }, { 4, -7.5 } });
    auto subharmonic = open;
    subharmonic.subharmonic = true;
    subharmonic.pulseWidth = 10.0f;
    checkWave (check, "suboctava", subharmonic, 0.0387, { { 0.5, 3.0 }, { 1.5, -6.5 }, { 3, -9.6 } });
    auto second = open;
    second.secondLevel = 8.0f;
    second.filterContourOn = true;
    checkWave (check, "generador 2, triángulo", second, 0.1222, { { 3, -21.1 }, { 5, -33.3 } });
    second.secondIsSquare = true;
    checkWave (check, "generador 2, cuadrada", second, 0.0543, { { 2, -6.4 }, { 4, -15.0 }, { 5, -17.4 } });

    auto noise = open;
    noise.noiseLevel = 8.0f;
    noise.filterContourOn = true;
    Rig rig (noise);
    check.closeTo ("1387 ruido: nivel, dB", decibels (rms (rig.hold (60, 1.0))), decibels (0.178), 0.5);
}

// Lo que se pliega bajo 20 kHz en una nota aguda, contra la fundamental
inline void testAliasing (Checks& check)
{
    constexpr double hertz = 2093.0045; // nota 96
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        auto controls = openControls (model);
        controls.saw = true;
        Rig rig (controls);
        const auto signal = rig.hold (96, 0.3);
        const auto fundamental = levelAt (signal, usualRate, hertz);
        auto worst = -200.0;
        for (int harmonic = 12; harmonic <= 90; ++harmonic)
        {
            const auto original = harmonic * hertz;
            const auto folded = std::abs (original - usualRate * std::round (original / usualRate));
            // La 1387 deja restos cada cuarto de armónico, que son del aparato
            const auto place = 4.0 * folded / hertz;
            const auto isNearPartial = std::abs (place - std::round (place)) * hertz / 4.0 < 100.0;
            if (folded > 20000.0 || folded < 200.0 || isNearPartial)
                continue;
            worst = std::max (worst, levelAt (signal, usualRate, folded) - fundamental);
        }
        check.isTrue (nameOf (model) + " sierra, nota 96: aliasing bajo -75 dB (" + textOf (worst, 1) + ")",
                      worst < -75.0);
    }
}

//==============================================================================
// Autooscilación: umbral, tono y nivel
inline void testResonance (Checks& check)
{
    struct Expected
    {
        Model model;
        float cutoff;
        float resonance;
        double hertz;
        double peak;
    };
    const std::array<Expected, 6> rows {{
        { Model::alisa1377, 2.5f, 7.5f, 404.5, 0.311 },
        { Model::alisa1377, 5.0f, 7.5f, 1099.7, 0.306 },
        { Model::alisa1377, 5.0f, 10.0f, 851.3, 0.662 },
        { Model::alisa1387, 2.5f, 8.5f, 316.1, 2.020 },
        { Model::alisa1387, 5.0f, 8.5f, 1287.3, 2.032 },
        { Model::alisa1387, 5.0f, 10.0f, 773.2, 2.042 },
    }};
    for (const auto& row : rows)
    {
        auto controls = openControls (row.model);
        controls.cutoff = row.cutoff;
        controls.resonance = row.resonance;
        Rig rig (controls);
        const auto signal = rig.hold (60, 0.3);
        const auto name = nameOf (row.model) + " oscila, corte " + textOf (row.cutoff, 1) + ", resonancia "
                          + textOf (row.resonance, 1) + ": ";
        check.closeTo (name + "Hz", hertzOf (signal, usualRate), row.hertz, 0.01 * row.hertz);
        check.closeTo (name + "pico", largest (signal), row.peak, 0.03 * row.peak);
    }

    const std::array<std::pair<Model, float>, 2> quiet {{ { Model::alisa1377, 6.5f }, { Model::alisa1387, 7.5f } }};
    for (const auto& [model, resonance] : quiet)
    {
        auto controls = openControls (model);
        controls.cutoff = 5.0f;
        controls.resonance = resonance;
        Rig rig (controls);
        check.isTrue (nameOf (model) + ": por debajo del umbral no oscila", largest (rig.hold (60, 0.3)) < 1.0e-3);
    }
}

//==============================================================================
// Segundos que tarda un contorno en llegar al pico
template <typename Contour, typename Rates>
double attackSeconds (const Rates& rates, double step)
{
    Contour contour;
    contour.press();
    auto seconds = 0.0;
    auto volts = 0.0;
    while (volts < Contour::peakVolts && seconds < 10.0)
    {
        volts = contour.run (rates);
        seconds += step;
    }
    return seconds;
}

// Milisegundos desde un instante hasta caer esos decibelios, con el nivel en ventanas de 4 ms
inline double fallMilliseconds (const Signal& signal, double sampleRate, double from, double fall)
{
    const auto half = (size_t) juce::roundToInt (0.002 * sampleRate);
    const auto energyAround = [&] (size_t center)
    {
        auto energy = 0.0;
        for (auto i = center - half; i < center + half; ++i)
            energy += signal[i] * signal[i];
        return energy;
    };
    const auto start = (size_t) (from * sampleRate);
    const auto limit = energyAround (start - 5 * half) * std::pow (10.0, -fall / 10.0);
    auto place = start;
    while (place + half < signal.size() && energyAround (place) > limit)
        ++place;
    return 1000.0 * (double) (place - start) / sampleRate;
}

inline void testContours (Checks& check)
{
    constexpr double step = 1.0e-5;
    const std::array<std::array<double, 3>, 3> attacks {{ { 0.0, 6.32, 2.29 }, { 5.0, 155.6, 79.3 },
                                                          { 10.0, 1349.4, 695.4 } }};
    for (const auto& [knob, first, second] : attacks)
    {
        const auto position = (float) knob;
        const auto rates1377 = Alisa::Contour1377::ratesFor (position, 0.0f, 10.0f, 0.0f, step);
        const auto rates1387 = Alisa::Contour1387::ratesFor (position, 0.0f, 0.0f, true, step);
        const auto name = " ataque a " + textOf (knob, 0) + ", ms";
        check.closeTo ("1377" + name, 1000.0 * attackSeconds<Alisa::Contour1377> (rates1377, step), first,
                       0.01 * first);
        check.closeTo ("1387" + name, 1000.0 * attackSeconds<Alisa::Contour1387> (rates1387, step), second,
                       0.01 * second);
    }

    // Final con los mandos a 0: el par diferencial lo corta antes que una exponencial
    struct Expected
    {
        Model model;
        double to10;
        double to20;
        double to40;
    };
    const std::array<Expected, 2> rows {{
        { Model::alisa1377, 21.8, 38.9, 55.0 },
        { Model::alisa1387, 10.0, 17.7, 25.3 },
    }};
    for (const auto& row : rows)
    {
        auto controls = openControls (row.model);
        controls.triangle = true;
        Rig rig (controls);
        rig.press (72);
        auto signal = rig.render (0.1);
        rig.release (72);
        const auto tail = rig.render (0.2);
        signal.insert (signal.end(), tail.begin(), tail.end());
        const auto name = nameOf (row.model) + " final a 0: ";
        check.closeTo (name + "-10 dB, ms", fallMilliseconds (signal, usualRate, 0.1, 10.0), row.to10, 1.5);
        check.closeTo (name + "-20 dB, ms", fallMilliseconds (signal, usualRate, 0.1, 20.0), row.to20, 1.5);
        check.closeTo (name + "-40 dB, ms", fallMilliseconds (signal, usualRate, 0.1, 40.0), row.to40, 1.5);
    }
}

// Segundos hasta quedar a un semitono del destino, con el mando a 10
inline double glideSeconds (double railVolts, double voltsPerOctave, double startOctaves, double endOctaves)
{
    constexpr double step = 1.0e-4;
    Alisa::Portamento portamento (railVolts);
    portamento.begin (startOctaves * voltsPerOctave);
    const auto part = Alisa::Portamento::partFor (1.0, step);
    auto seconds = 0.0;
    auto octaves = startOctaves;
    while (std::abs (octaves - endOctaves) > 1.0 / 12.0 && seconds < 20.0)
    {
        octaves = portamento.run (endOctaves * voltsPerOctave, part) / voltsPerOctave;
        seconds += step;
    }
    return seconds;
}

inline void testPortamento (Checks& check)
{
    check.closeTo ("1377 portamento a 10: una octava arriba, s", glideSeconds (12.5, 1.1, 0.0, 1.0), 0.511, 0.005);
    check.closeTo ("1377 portamento a 10: una octava abajo, s", glideSeconds (12.5, 1.1, 1.0, 0.0), 0.839, 0.005);
    check.closeTo ("1377 portamento a 10: tres octavas, s", glideSeconds (12.5, 1.1, 0.0, 3.0), 1.708, 0.01);
    check.closeTo ("1387 portamento a 10: una octava arriba, s", glideSeconds (10.8, 1.0, 0.0, 1.0), 0.537, 0.005);
    check.closeTo ("1387 portamento a 10: una octava abajo, s", glideSeconds (10.8, 1.0, 1.0, 0.0), 0.866, 0.005);

    // Las notas llegan afinadas
    auto controls = openControls (Model::alisa1377);
    controls.triangle = true;
    controls.portamento = 5.0f;
    Rig rig (controls);
    check.closeTo ("La primera nota no desliza, Hz", hertzOf (rig.hold (60, 0.3), usualRate), middleC, 0.05);
    rig.release (60);
    rig.press (72);
    rig.render (1.5);
    check.closeTo ("La segunda acaba afinada, Hz", hertzOf (rig.render (0.3), usualRate), 2.0 * middleC, 0.2);
}

//==============================================================================
// Prioridad de teclas y disparo único
inline void testKeys (Checks& check)
{
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        auto controls = openControls (model);
        controls.triangle = true;
        const auto winner = model == Model::alisa1377 ? middleC : 2.0 * middleC;
        const auto what = nameOf (model) + (model == Model::alisa1377 ? ": manda la más grave, Hz"
                                                                      : ": manda la más aguda, Hz");
        for (const auto lowIsFirst : { true, false })
        {
            Rig rig (controls);
            rig.press (lowIsFirst ? 60 : 72);
            rig.press (lowIsFirst ? 72 : 60);
            rig.render (0.1);
            check.closeTo (what, hertzOf (rig.render (0.3), usualRate), winner, 0.1);
        }

        // Sin sostenimiento, una segunda tecla ligada llega con el sonido ya apagado
        controls.sustain = 0.0f;
        controls.sustainOn = false;
        Rig rig (controls);
        rig.press (67);
        rig.render (0.6);
        rig.press (model == Model::alisa1377 ? 60 : 72);
        check.isTrue (nameOf (model) + ": ligada, no vuelve a disparar", largest (rig.render (0.2)) < 1.0e-3);
        rig.machine.allNotesOff();
        rig.render (0.2);
        rig.press (60);
        check.isTrue (nameOf (model) + ": suelta, sí", largest (rig.render (0.2)) > 0.02);
    }
}

// Lo que solo hace la 1387
inline void testSecondGenerator (Checks& check)
{
    // Con el contorno del filtro suelto, el generador 2 se apaga con él aunque la tecla siga pulsada
    auto controls = openControls (Model::alisa1387);
    controls.secondLevel = 8.0f;
    controls.cutoff = 5.0f;
    controls.filterDecay = 5.0f;
    Rig loose (controls);
    loose.press (60);
    loose.render (0.02);
    const auto start = rms (loose.render (0.02));
    loose.render (0.36);
    check.isTrue ("1387: contorno suelto, el generador 2 se apaga solo", rms (loose.render (0.05)) < 0.003 * start);
    controls.filterContourOn = true;
    controls.cutoff = 10.0f; // conectado, el mando recorre cuatro octavas más abajo: este es el mismo corte
    Rig joined (controls);
    joined.press (60);
    joined.render (0.4);
    check.isTrue ("1387: contorno conectado, se mantiene", rms (joined.render (0.05)) > 0.5 * start);

    // Sincronismo: el generador 2 toma el periodo del 1 en 32'. A 256 Hz son 750 muestras
    constexpr size_t period = 750;
    controls.interval = 5.0f;
    const auto tunedNote = 69.0 + 12.0 * std::log2 (256.0 / 440.0);
    for (const auto isSynced : { true, false })
    {
        controls.sync = isSynced;
        Rig rig (controls);
        rig.machine.noteOn (60, tunedNote);
        rig.render (0.3);
        const auto signal = rig.render (0.2);
        Signal difference;
        for (size_t i = period; i < signal.size(); ++i)
            difference.push_back (signal[i] - signal[i - period]);
        const auto change = rms (difference) / rms (signal);
        const auto shown = " (" + textOf (change, 4) + ")";
        if (isSynced)
            check.isTrue ("1387: con sincronismo, periodo del generador 1" + shown, change < 0.01);
        else
            check.isTrue ("1387: sin él, no" + shown, change > 0.5);
    }
}

//==============================================================================
// Con una nota, Poly suena igual que mono; con tres, suenan las tres
inline void testPoly (Checks& check)
{
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        auto controls = openControls (model);
        controls.triangle = true;
        Rig mono (controls);
        controls.poly = true;
        Rig poly (controls);
        const auto expected = mono.hold (60, 0.2);
        const auto got = poly.hold (60, 0.2);
        auto difference = 0.0;
        for (size_t i = 0; i < got.size(); ++i)
            difference = std::max (difference, std::abs (got[i] - expected[i]));
        check.closeTo (nameOf (model) + " Poly: una nota, diferencia con mono", difference, 0.0, 1.0e-9);

        poly.press (64);
        poly.press (67);
        poly.render (0.1);
        const auto chord = poly.render (0.3);
        for (const auto note : { 60, 64, 67 })
        {
            const auto hertz = juce::MidiMessage::getMidiNoteInHertz (note);
            check.isTrue (nameOf (model) + " Poly: suena la nota " + std::to_string (note),
                          levelAt (chord, usualRate, hertz) > -30.0);
        }

        controls.numVoices = 2;
        Rig two (controls);
        for (const auto note : { 60, 64, 67 })
            two.press (note);
        two.render (0.1);
        const auto stolen = juce::MidiMessage::getMidiNoteInHertz (60);
        check.isTrue (nameOf (model) + " Poly con 2 voces: la tercera nota quita la más antigua",
                      levelAt (two.render (0.3), usualRate, stolen) < -50.0);
    }
}

// El piloto parpadea a la frecuencia del modulador; en la 1377, solo con él conectado
inline void testLamp (Checks& check)
{
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        auto controls = openControls (model);
        controls.lfoRate = 5.0f;
        controls.lfoIsFast = true;
        controls.lfoOn = true;
        Rig rig (controls);
        auto numFlashes = 0;
        auto wasLit = true;
        for (int i = 0; i < 4 * (int) usualRate; ++i)
        {
            rig.machine.render();
            const auto isLit = rig.machine.isLfoLit();
            if (isLit && ! wasLit)
                ++numFlashes;
            wasLit = isLit;
        }
        const auto expected = model == Model::alisa1377 ? 4.0 * 8.23 : 4.0 * 1.49;
        check.closeTo (nameOf (model) + ": destellos en 4 s", numFlashes, expected, 1.0);
    }

    auto controls = openControls (Model::alisa1377);
    controls.lfoIsFast = true;
    Rig rig (controls);
    auto isEverLit = false;
    for (int i = 0; i < (int) usualRate; ++i)
    {
        rig.machine.render();
        isEverLit = isEverLit || rig.machine.isLfoLit();
    }
    check.isTrue ("1377: modulador desconectado, piloto apagado", ! isEverLit);
}

//==============================================================================
inline void testSilence (Checks& check)
{
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        auto controls = openControls (model);
        controls.saw = true;
        controls.resonance = 10.0f; // el filtro oscila: el amplificador tiene que cerrarlo
        Rig rig (controls);
        check.closeTo (nameOf (model) + ": antes de la primera nota", largest (rig.render (0.1)), 0.0, 0.0);
        rig.press (60);
        rig.render (0.2);
        rig.release (60);
        rig.render (0.4);
        check.isTrue (nameOf (model) + ": voz libre al acabar", ! rig.machine.isActive());
        check.closeTo (nameOf (model) + ": silencio exacto al acabar", largest (rig.render (0.2)), 0.0, 0.0);
    }
}

inline Signal seededNote (Rig& rig, juce::uint64 seed)
{
    rig.machine.reset (seed);
    rig.press (60);
    return rig.render (0.2);
}

inline void testSeed (Checks& check)
{
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        auto controls = openControls (model);
        controls.saw = true;
        controls.noiseLevel = 5.0f;
        controls.filterContourOn = true;
        controls.drift = 10.0f;
        Rig rig (controls);
        const auto first = seededNote (rig, 5);
        const auto second = seededNote (rig, 5);
        const auto other = seededNote (rig, 6);
        check.isTrue (nameOf (model) + ": misma semilla, misma señal", first == second);
        check.isTrue (nameOf (model) + ": otra semilla, otra señal", first != other);
    }
}

// Con el mando a tope, dos desviaciones típicas son el 0,5 % del pasaporte
inline void testDrift (Checks& check)
{
    constexpr int numValues = 20000;
    Alisa::Drift drift;
    drift.reset (1);
    auto energy = 0.0;
    for (int i = 0; i < numValues; ++i)
    {
        drift.refresh();
        const auto cents = 1200.0 * drift.octaves (0.5 * i, 1.0);
        energy += cents * cents;
    }
    check.closeTo ("Deriva a 10: desviación típica, centésimas", std::sqrt (energy / numValues), 4.3, 0.4);
    check.closeTo ("Deriva a 0", drift.octaves (1.0, 0.0), 0.0, 0.0);
}

// Todos los mandos continuos en sus topes o a medias, al azar, con teclas que entran y salen
inline Alisa::Controls randomControls (juce::Random& random, Model model)
{
    const auto knob = [&random]
    {
        const std::array<float, 3> places { 0.0f, 10.0f, 10.0f * random.nextFloat() };
        return places[(size_t) random.nextInt (3)];
    };
    Alisa::Controls controls;
    controls.model = model;
    for (auto* value : { &controls.portamento, &controls.pulseWidth, &controls.pulseModulation, &controls.lfoRate,
                         &controls.cutoff, &controls.resonance, &controls.filterVibrato, &controls.filterAttack,
                         &controls.filterDecay, &controls.attack, &controls.decay, &controls.release,
                         &controls.harmonics, &controls.frequencyModulation, &controls.filterSustain,
                         &controls.filterRelease, &controls.sustain, &controls.interval, &controls.firstLevel,
                         &controls.secondLevel, &controls.noiseLevel, &controls.tracking, &controls.modulationWheel,
                         &controls.drift })
        *value = knob();
    for (auto* flag : { &controls.triangle, &controls.saw, &controls.pulse, &controls.lfoIsSquare,
                        &controls.filterContourOn, &controls.lfoIsFast, &controls.lfoOn, &controls.octaveUp1,
                        &controls.octaveUp2, &controls.harmonicsOn, &controls.portamentoOn, &controls.sync,
                        &controls.secondIsSquare, &controls.subharmonic, &controls.register32, &controls.register16,
                        &controls.register8, &controls.sustainOn, &controls.modulatesFilter, &controls.poly })
        *flag = random.nextBool();
    controls.tune = 2.0f * random.nextFloat() - 1.0f;
    controls.contourAmount = 20.0f * random.nextFloat() - 10.0f;
    controls.level = 10.0f;
    controls.numVoices = 8;
    return controls;
}

inline void testExtremes (Checks& check)
{
    // Lo más que puede dar el diezmador es la suma de su respuesta al impulso: 4,8 veces la entrada a 44,1 kHz. La
    // entrada está acotada por el bus de Poly, al doble de una voz
    constexpr double decimatorGain = 4.8;
    constexpr double limit = decimatorGain * 2.0 * Alisa::Circuit1387::largestVolts * 0.5;
    juce::Random random (1377);
    for (const auto rate : { 44100.0, 192000.0 })
    {
        for (const auto model : { Model::alisa1377, Model::alisa1387 })
        {
            auto top = 0.0;
            for (int attempt = 0; attempt < 40; ++attempt)
            {
                Rig rig (randomControls (random, model), rate);
                for (const auto note : { 0, 36, 127 })
                    rig.press (note);
                top = std::max (top, largest (rig.render (0.03)));
                rig.controls = randomControls (random, model);
                rig.apply();
                rig.release (127);
                top = std::max (top, largest (rig.render (0.03)));
            }
            check.isTrue (nameOf (model) + " a " + textOf (rate / 1000.0, 1) + " kHz, mandos en los extremos: pico "
                              + textOf (top, 2),
                          top > 0.0 && top < limit);
        }
    }
}

// Cambiar de modelo con una nota pulsada: sin saltos, y la nota sigue en el modelo nuevo
inline void testModelChange (Checks& check)
{
    for (const auto model : { Model::alisa1377, Model::alisa1387 })
    {
        const auto other = model == Model::alisa1377 ? Model::alisa1387 : Model::alisa1377;
        auto controls = openControls (model);
        controls.triangle = true;
        Rig rig (controls);
        const auto before = rig.hold (60, 0.1);
        rig.controls.model = other;
        rig.apply();
        const auto during = rig.render (0.05);
        const auto after = rig.render (0.3);
        const auto usual = std::max (largestStep (before), largestStep (after));
        const auto name = "De " + nameOf (model) + " a " + nameOf (other) + ": ";
        check.isTrue (name + "sin chasquido", largestStep (during) < 1.5 * usual);
        check.closeTo (name + "la nota sigue, Hz", hertzOf (after, usualRate), middleC, 0.1);
        rig.release (60);
        rig.render (0.4);
        check.closeTo (name + "y se suelta", largest (rig.render (0.1)), 0.0, 0.0);
    }
}

//==============================================================================
inline int run()
{
    Checks check;
    testLaws (check);
    testPitch (check);
    testFirstWaves (check);
    testSecondWaves (check);
    testAliasing (check);
    testResonance (check);
    testContours (check);
    testPortamento (check);
    testKeys (check);
    testSecondGenerator (check);
    testPoly (check);
    testLamp (check);
    testSilence (check);
    testSeed (check);
    testDrift (check);
    testExtremes (check);
    testModelChange (check);
    std::printf ("%d fallos\n", check.numFailed);
    return check.numFailed == 0 ? 0 : 1;
}
} // namespace AlisaTest
