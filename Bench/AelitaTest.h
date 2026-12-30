// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// aelitatest: el motor de la Aelita (Source/Engines/Aelita.h) contra las cifras de su modelo de referencia en Python
// (User/Aelita/tools/test_values.py) y contra lo que dice el pasaporte. La incluye KoniBench.cpp
#pragma once

#include <cstdio>
#include <string>
#include <utility>

#include "../Source/Engines/Aelita.h"

namespace AelitaTest
{
using Aelita::Controls;
using Aelita::Footage;
using Signal = std::vector<double>;

static constexpr int middleC = 60;
static constexpr double middleCHertz = 261.6256;

struct Checks
{
    int numFailed = 0;

    void closeTo (const std::string& what, double got, double expected, double tolerance)
    {
        const auto isGood = std::abs (got - expected) <= tolerance; // con un NaN, falso
        std::printf ("%s %-62s -> %.5g (esperado %.5g, margen %.2g)\n", isGood ? "OK   " : "FALLO", what.c_str(),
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

//==============================================================================
// Un motor con sus mandos
struct Rig
{
    double sampleRate;
    Controls controls;
    Aelita::Engine engine;

    explicit Rig (double rate, const Controls& initial = {}) : sampleRate (rate), controls (initial)
    {
        engine.setControls (controls);
        engine.prepare (sampleRate);
    }

    void apply() { engine.setControls (controls); }

    Signal render (double seconds)
    {
        std::vector<float> samples ((size_t) juce::roundToInt (seconds * sampleRate));
        engine.render (samples.data(), (int) samples.size());
        return Signal (samples.begin(), samples.end());
    }

    Signal play (int note, double seconds)
    {
        engine.noteOn (note);
        return render (seconds);
    }
};

//==============================================================================
inline double decibels (double ratio) { return 20.0 * std::log10 (std::max (ratio, 1.0e-9)); }

inline double rms (const Signal& signal)
{
    auto energy = 0.0;
    for (const auto sample : signal)
        energy += sample * sample;
    return std::sqrt (energy / (double) signal.size());
}

// Valor eficaz desde un instante (s) hasta el final
inline double rmsFrom (const Signal& signal, double sampleRate, double from)
{
    return rms (Signal (signal.begin() + juce::roundToInt (from * sampleRate), signal.end()));
}

inline double largest (const Signal& signal)
{
    auto top = 0.0;
    for (const auto sample : signal)
    {
        if (! std::isfinite (sample))
            return sample;
        top = std::max (top, std::abs (sample));
    }
    return top;
}

inline double rmsOfDifference (const Signal& first, const Signal& second)
{
    auto difference = first;
    for (size_t i = 0; i < difference.size(); ++i)
        difference[i] -= second[i];
    return rms (difference);
}

// Frecuencia media por pasos por cero de subida, desde el instante from (s) hasta el final
inline double hertzFrom (const Signal& signal, double sampleRate, double from)
{
    size_t first = 0;
    size_t last = 0;
    int numCycles = -1;
    for (auto i = (size_t) (from * sampleRate) + 1; i < signal.size(); ++i)
    {
        if (signal[i - 1] >= 0.0 || signal[i] < 0.0)
            continue;
        if (numCycles < 0)
            first = i;
        last = i;
        ++numCycles;
    }
    return numCycles > 0 ? numCycles * sampleRate / (double) (last - first) : 0.0;
}

// Amplitud de una frecuencia desde los 0,1 s, en dB, con ventana de Blackman-Harris
inline double levelAt (const Signal& signal, double sampleRate, double hertz)
{
    const auto twoPi = juce::MathConstants<double>::twoPi;
    const auto start = (size_t) juce::roundToInt (0.1 * sampleRate);
    const auto length = signal.size() - start;
    auto windowSum = 0.0;
    std::complex<double> sum;
    for (size_t i = 0; i < length; ++i)
    {
        const auto x = twoPi * (double) i / (double) (length - 1);
        const auto window = 0.35875 - 0.48829 * std::cos (x) + 0.14128 * std::cos (2.0 * x)
                            - 0.01168 * std::cos (3.0 * x);
        windowSum += window;
        sum += window * signal[start + i] * std::polar (1.0, -twoPi * hertz * (double) i / sampleRate);
    }
    return decibels (2.0 * std::abs (sum) / windowSum);
}

inline std::string digits (double value, int numDecimals = 0)
{
    return juce::String (value, numDecimals).toStdString();
}

inline std::string atRate (double rate)
{
    return " a " + digits (rate / 1000.0, 1) + " kHz";
}

//==============================================================================
// Leyes de los mandos, en los topes y en algún punto intermedio
inline void testLaws (Checks& check)
{
    using namespace Aelita;
    check.closeTo ("TUNE a la derecha: una quinta, st", tuneSemitones (5.0), 7.0, 1.0e-9);
    check.closeTo ("TUNE a la izquierda: una cuarta, st", tuneSemitones (-5.0), -5.0, 1.0e-9);
    check.closeTo ("MASTER arriba, st", masterSemitones (5.0), 1.3026, 1.0e-3);
    check.closeTo ("LFO RATE 0, Hz", lfoHertz (0.0, LfoWave::triangle), 0.195, 1.0e-3);
    check.closeTo ("LFO RATE 5, Hz", lfoHertz (5.0, LfoWave::triangle), 1.7748, 1.0e-3);
    check.closeTo ("LFO RATE 10, Hz", lfoHertz (10.0, LfoWave::square), 19.699, 1.0e-2);
    check.closeTo ("LFO RATE 5 en rampa, Hz", lfoHertz (5.0, LfoWave::rampUp), 3.4822, 1.0e-3);
    check.closeTo ("RES 0: k", resonanceGain (0.0), 0.3683, 1.0e-3);
    check.closeTo ("RES 9: k, aún sin autooscilar", resonanceGain (9.0), 2.865, 1.0e-2);
    check.closeTo ("RES 10: k", resonanceGain (10.0), 11.610, 1.0e-2);
    check.closeTo ("ATTACK 0, s", envelopeSeconds (0.0), 0.001, 1.0e-6);
    check.closeTo ("ATTACK 3, s", envelopeSeconds (3.0), 0.1618, 1.0e-3);
    check.closeTo ("ATTACK 10, s", envelopeSeconds (10.0), 4.701, 1.0e-3);
}

inline void testCutoffLaw (Checks& check)
{
    using namespace Aelita;
    FilterSettings settings;
    const auto lowKey = keyboardSource (lowestNote);
    const auto highKey = keyboardSource (lowestNote + numKeys - 1);
    check.closeTo ("Teclado: la más grave, V", lowKey.volts, 0.0, 1.0e-9);
    check.closeTo ("Teclado: la más aguda, V", highKey.volts, 2.8429, 1.0e-3);
    check.closeTo ("Teclado: por debajo, como la más grave", keyboardSource (0).volts, 0.0, 1.0e-9);
    check.closeTo ("Teclado: por encima, como la más aguda", keyboardSource (127).volts, highKey.volts, 1.0e-9);

    check.closeTo ("CUTOFF 0, Hz", cutoffHertz (settings, highKey, 0.0, 0.0), 18000.0, 1.0);
    settings.cutoff = 10.0;
    check.closeTo ("CUTOFF 10, Hz", cutoffHertz (settings, highKey, 0.0, 0.0), 42.48, 0.1);
    settings.envelopeDepth = 5.0;
    check.closeTo ("CUTOFF 10, DEPTH 5 y 5,5 V, Hz", cutoffHertz (settings, highKey, 5.5, 0.0), 1714.6, 2.0);

    settings = {};
    settings.cutoff = 6.0;
    check.closeTo ("CUTOFF 6 sin KBD, Hz", cutoffHertz (settings, highKey, 0.0, 0.0), 480.7, 1.0);
    settings.numKeyboardButtons = 1;
    check.closeTo ("CUTOFF 6 con un KBD, Hz", cutoffHertz (settings, highKey, 0.0, 0.0), 3136.0, 5.0);
    settings.numKeyboardButtons = 2;
    check.closeTo ("CUTOFF 6 con los dos, Hz", cutoffHertz (settings, highKey, 0.0, 0.0), 11198.6, 15.0);

    settings.numKeyboardButtons = 0;
    settings.hasTremolo = true;
    settings.tremoloDepth = 10.0;
    check.closeTo ("CUTOFF 6, trémolo arriba, Hz", cutoffHertz (settings, highKey, 0.0, 1.0), 3983.2, 5.0);
    check.closeTo ("CUTOFF 6, trémolo abajo, Hz", cutoffHertz (settings, highKey, 0.0, -1.0), 59.45, 0.1);
}

inline void testMixerLaw (Checks& check)
{
    Controls controls;
    check.closeTo ("Mezcla: voz 1 a 10, sola", Aelita::mixerGains (controls)[0], 0.6637, 1.0e-3);
    controls.oscillators[0].volume = 5.0f;
    check.closeTo ("Mezcla: voz 1 a 5, sola", Aelita::mixerGains (controls)[0], 0.1724, 1.0e-3);
    for (auto& oscillator : controls.oscillators)
    {
        oscillator.volume = 10.0f;
        oscillator.isOn = true;
    }
    controls.volume16 = 10.0f;
    check.closeTo ("Mezcla: todo a 10, fila 3", Aelita::mixerGains (controls)[2], 0.6742, 1.0e-3);
    check.closeTo ("Mezcla: todo a 10, fila de 16'", Aelita::mixerGains (controls)[3], 0.5205, 1.0e-3);
    controls.oscillators[1].isOn = false;
    check.closeTo ("Mezcla: voz 2 sin ON", Aelita::mixerGains (controls)[1], 0.0, 0.0);
}

//==============================================================================
// Tono: el mismo a cualquier frecuencia de muestreo, y cada registro a una octava
inline void testPitch (Checks& check)
{
    for (const auto rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Rig rig (rate);
        check.closeTo ("Do4 a 8'" + atRate (rate) + ", Hz", hertzFrom (rig.play (middleC, 0.5), rate, 0.1),
                       middleCHertz, 0.3);
    }
    auto expected = middleCHertz / 4.0;
    for (const auto footage : { Footage::feet32, Footage::feet16, Footage::feet8, Footage::feet4, Footage::feet2 })
    {
        Controls controls;
        controls.oscillators[0].footage = footage;
        Rig rig (48000.0, controls);
        check.closeTo ("Registro de " + digits (juce::roundToInt (8.0 * middleCHertz / expected)) + "', Hz",
                       hertzFrom (rig.play (middleC, 0.5), 48000.0, 0.1), expected, 0.002 * expected);
        expected *= 2.0;
    }

    Rig bent (48000.0);
    bent.engine.setPitchOffset (2.0);
    check.closeTo ("Rueda a dos semitonos, Hz", hertzFrom (bent.play (middleC, 0.5), 48000.0, 0.1), 293.66, 0.4);
}

// Armónicos de las tres ondas, contra el modelo sobremuestreado ocho veces
inline void testWaves (Checks& check)
{
    struct Expected
    {
        const char* name;
        Aelita::Wave wave;
        std::array<double, 7> levels; // dB de los siete primeros armónicos; los que faltan, -90
        double effective;
    };
    const std::array<Expected, 3> waves {{
        { "Cuadrada", Aelita::Wave::square, { -10.75, -90.0, -20.26, -90.0, -24.70, -90.0, -27.62 }, 0.2255 },
        { "Sierra", Aelita::Wave::saw, { -10.84, -17.07, -20.64, -23.14, -25.07, -26.62, -27.71 }, 0.2525 },
        { "Pulso", Aelita::Wave::pulse, { -19.31, -19.97, -21.16, -22.97, -25.59, -29.50, -36.17 }, 0.1446 },
    }};
    for (const auto rate : { 48000.0, 96000.0 })
    {
        for (const auto& expected : waves)
        {
            Controls controls;
            controls.oscillators[0].wave = expected.wave;
            Rig rig (rate, controls);
            const auto signal = rig.play (middleC, 0.5);
            const auto name = expected.name + atRate (rate);
            check.closeTo (name + ": valor eficaz", rmsFrom (signal, rate, 0.1), expected.effective, 0.005);
            for (size_t i = 0; i < expected.levels.size(); ++i)
            {
                const auto level = levelAt (signal, rate, middleCHertz * (double) (i + 1));
                const auto label = name + ": armónico " + digits ((double) (i + 1)) + ", dB";
                if (expected.levels[i] <= -90.0)
                    check.isTrue (label + " por debajo de -80", level < -80.0);
                else
                    check.closeTo (label, level, expected.levels[i], 0.4);
            }
            // Los ocho escalones de la sierra y el pulso de 1/8 se quedan sin el octavo armónico
            check.isTrue (name + ": sin octavo armónico", levelAt (signal, rate, 8.0 * middleCHertz) < -60.0);
        }
    }
}

// Sin aliasing audible: entre los armónicos de una nota muy aguda no hay nada fuerte
inline void testAliasing (Checks& check)
{
    for (const auto rate : { 44100.0, 48000.0 })
    {
        Controls controls;
        controls.oscillators[0].wave = Aelita::Wave::saw;
        controls.oscillators[0].footage = Footage::feet2;
        Rig rig (rate, controls);
        const auto signal = rig.play (72, 0.4); // do5: 2093 Hz a 2'
        auto worst = -200.0;
        for (auto hertz = 150.0; hertz < 16000.0; hertz += 25.0)
        {
            const auto cycles = hertz / 2093.0;
            if (std::abs (cycles - std::round (cycles)) * 2093.0 > 60.0)
                worst = std::max (worst, levelAt (signal, rate, hertz));
        }
        const auto relative = worst - levelAt (signal, rate, 2093.0);
        check.isTrue ("Sierra de 2093 Hz" + atRate (rate) + ": alias " + digits (relative, 1) + " dB, hasta -45",
                      relative < -45.0);
    }
}

// Filtro de cuatro polos con resonancia, y autooscilación con las voces apagadas
inline void testFilter (Checks& check)
{
    Controls controls;
    controls.cutoff = 6.0f;
    controls.resonance = 9.0f;
    for (const auto rate : { 44100.0, 96000.0 })
    {
        Rig rig (rate, controls);
        const auto signal = rig.play (middleC, 0.5);
        const auto name = "CUTOFF 6, RES 9" + atRate (rate);
        check.closeTo (name + ": armónico 1, dB", levelAt (signal, rate, middleCHertz), -16.44, 0.4);
        check.closeTo (name + ": armónico 3, dB", levelAt (signal, rate, 3.0 * middleCHertz), -39.34, 0.6);
        check.closeTo (name + ": armónico 5, dB", levelAt (signal, rate, 5.0 * middleCHertz), -58.84, 0.8);
    }

    controls = {};
    controls.oscillators[0].isOn = false;
    controls.cutoff = 5.0f;
    controls.resonance = 10.0f;
    Rig whistle (48000.0, controls);
    const auto signal = whistle.play (middleC, 1.0);
    check.closeTo ("La cuarta voz: autooscilación, Hz", hertzFrom (signal, 48000.0, 0.5), 871.1, 5.0);
    check.closeTo ("  y su valor eficaz", rmsFrom (signal, 48000.0, 0.5), 0.3606, 0.01);
}

//==============================================================================
// Milisegundos desde el principio hasta que el monitor de volumen cruza un nivel, de muestra en muestra
inline double millisecondsUntil (Rig& rig, double level, bool isRising)
{
    constexpr int longest = 200000;
    for (int i = 0; i < longest; ++i)
    {
        float sample = 0.0f;
        rig.engine.render (&sample, 1);
        const auto volume = (double) rig.engine.monitor.volumeEnvelope.load();
        if (isRising ? volume >= level : volume < level)
            return 1000.0 * i / rig.sampleRate;
    }
    return -1.0;
}

// Milisegundos desde que se suelta la tecla hasta el silencio exacto
inline double millisecondsToSilence (const Controls& controls, double rate)
{
    Rig rig (rate, controls);
    rig.play (middleC, 0.3);
    rig.engine.noteOff (middleC);
    int numSamples = 0;
    while (rig.engine.isActive() && numSamples < 10 * (int) rate)
    {
        float sample = 0.0f;
        rig.engine.render (&sample, 1);
        ++numSamples;
    }
    return 1000.0 * numSamples / rate;
}

inline void testEnvelopes (Checks& check)
{
    for (const auto rate : { 44100.0, 96000.0 })
    {
        Controls controls;
        controls.volume.attack = 3.0f;
        Rig rig (rate, controls);
        rig.engine.noteOn (middleC);
        check.closeTo ("ATTACK 3" + atRate (rate) + ": ms hasta el pico", millisecondsUntil (rig, 0.999, true), 205.0,
                       3.0);

        // La voz se para a -100 dB. En el modelo, a -60 dB: 30,6 y 325,5 ms. Lo que falta hasta -100 dB sale de la
        // caída del condensador, de 1,66 a 1,54 V hacia 0,6 V
        controls = {};
        controls.volume.decay = 5.0f;
        check.closeTo ("SHORT DECAY con DECAY 5" + atRate (rate) + ": ms hasta callar",
                       millisecondsToSilence (controls, rate), 32.3, 1.5);
        controls.hasShortDecay = false;
        controls.volume.decay = 3.0f;
        check.closeTo ("DECAY 3" + atRate (rate) + ": ms hasta callar", millisecondsToSilence (controls, rate), 346.0,
                       5.0);
    }

    // Lo que queda a los 2 s, respecto al pico de la envolvente
    const std::array<std::pair<float, double>, 4> levels {{ { 1.0f, 0.0006 }, { 5.0f, 0.7054 }, { 7.0f, 1.0625 },
                                                            { 10.0f, 1.2321 } }};
    for (const auto& [level, expected] : levels)
    {
        Controls controls;
        controls.volume.level = level;
        Rig rig (48000.0, controls);
        rig.play (middleC, 1.9);
        const auto volts = rig.engine.monitor.volumeEnvelope.load()
                               * (Aelita::volumePeak + Aelita::volumeDrop - Aelita::Envelope::restVolts)
                           + Aelita::Envelope::restVolts - Aelita::volumeDrop;
        check.closeTo ("LEVEL " + digits (level) + ": ganancia sostenida", Aelita::amplifierGain (volts),
                       expected, 0.005);
    }
}

// Prioridad de la nota más aguda, y nuevo ataque al ligar
inline void testKeyboard (Checks& check)
{
    constexpr double rate = 48000.0;
    Rig rig (rate);
    rig.play (middleC, 0.1);
    check.closeTo ("Ligar hacia arriba: suena sol4, Hz", hertzFrom (rig.play (67, 0.5), rate, 0.05), 392.0, 0.6);
    check.closeTo ("Una más grave no suena, Hz", hertzFrom (rig.play (55, 0.5), rate, 0.05), 392.0, 0.6);
    rig.engine.noteOff (67);
    check.closeTo ("Al soltar la aguda vuelve do4, Hz", hertzFrom (rig.render (0.5), rate, 0.05), middleCHertz, 0.4);
    rig.engine.noteOff (55);
    rig.engine.noteOff (middleC);
    rig.render (0.5);
    check.isTrue ("Sin teclas, calla", ! rig.engine.isActive());

    Controls controls;
    controls.volume = { 0.0f, 2.0f, 0.0f };
    Rig plucked (rate, controls);
    plucked.play (middleC, 0.6);
    const auto before = rms (plucked.render (0.05));
    check.isTrue ("LEVEL 0 con la tecla puesta: se apaga", before < 1.0e-4);
    check.isTrue ("  y al ligar otra nota vuelve a atacar", rms (plucked.play (67, 0.05)) > 0.05);

    plucked.engine.noteOn (-1);
    plucked.engine.noteOn (128);
    plucked.engine.noteOff (500);
    check.isTrue ("Notas fuera de MIDI: no hacen nada", std::isfinite (largest (plucked.render (0.01))));
}

// Al acabar, cero exacto; al cortar, también
inline void testSilence (Checks& check)
{
    Rig rig (48000.0);
    rig.play (middleC, 0.2);
    rig.engine.noteOff (middleC);
    rig.render (0.2);
    check.isTrue ("Nota soltada: el motor queda parado", ! rig.engine.isActive());
    check.closeTo ("  y su salida es cero", largest (rig.render (0.1)), 0.0, 0.0);
    rig.play (middleC, 0.1);
    rig.engine.silence();
    check.closeTo ("silence() corta en seco", largest (rig.render (0.1)), 0.0, 0.0);
}

//==============================================================================
// Vibrato con la cuadrada lenta: la primera mitad del ciclo queda arriba
inline void testVibrato (Checks& check)
{
    constexpr double rate = 48000.0;
    Controls controls;
    controls.lfoWave = Aelita::LfoWave::square;
    controls.vibratoDepth = 10.0f;
    Rig off (rate, controls);
    check.closeTo ("Vibrato sin su botón, Hz", hertzFrom (off.play (middleC, 1.0), rate, 0.1), middleCHertz, 0.3);
    controls.oscillators[0].hasVibrato = true;
    Rig on (rate, controls);
    // 0,3446 st del triángulo por 220 / 120
    check.closeTo ("Cuadrada a fondo: 0,63 st arriba, Hz", hertzFrom (on.play (middleC, 1.0), rate, 0.1), 271.35,
                   0.3);
    check.closeTo ("Monitor del LFO", (double) on.engine.monitor.lfo.load(), 220.0 / 120.0, 1.0e-3);
}

// STRINGS mueve las voces 2 y 3, y no la 1
inline void testStrings (Checks& check)
{
    const auto voiceAlone = [] (size_t index, bool hasStrings)
    {
        Controls controls;
        controls.oscillators[0].isOn = false;
        controls.oscillators[index].isOn = true;
        controls.oscillators[index].volume = 10.0f;
        controls.hasStrings = hasStrings;
        Rig rig (48000.0, controls);
        return rig.play (middleC, 0.5);
    };
    check.isTrue ("STRINGS no toca la voz 1", voiceAlone (0, true) == voiceAlone (0, false));
    check.isTrue ("STRINGS mueve la voz 2", rmsOfDifference (voiceAlone (1, true), voiceAlone (1, false)) > 0.01);
    check.isTrue ("STRINGS mueve la voz 3", rmsOfDifference (voiceAlone (2, true), voiceAlone (2, false)) > 0.01);
    check.isTrue ("  cada una a su aire", rmsOfDifference (voiceAlone (1, true), voiceAlone (2, true)) > 0.01);
}

// MOD 1*3: la voz 3 modula aunque esté apagada, siempre con su cuadrada
inline void testModulation (Checks& check)
{
    const auto firstVoice = [] (bool isModulated, Aelita::Wave thirdWave, Footage thirdFootage)
    {
        Controls controls;
        controls.isModulated = isModulated;
        controls.oscillators[2].wave = thirdWave;
        controls.oscillators[2].footage = thirdFootage;
        Rig rig (48000.0, controls);
        return rig.play (middleC, 0.5);
    };
    using Aelita::Wave;
    const auto plain = firstVoice (false, Wave::square, Footage::feet16);
    const auto modulated = firstVoice (true, Wave::square, Footage::feet16);
    check.isTrue ("MOD 1*3 cambia la voz 1", rmsOfDifference (plain, modulated) > 0.02);
    check.isTrue ("  sin importar la onda de la 3", modulated == firstVoice (true, Wave::saw, Footage::feet16));
    check.isTrue ("  y sí su registro", modulated != firstVoice (true, Wave::square, Footage::feet32));
}

// UNISON: cuatro octavas de pulsos. No cuentan ni el registro ni la onda
inline void testUnison (Checks& check)
{
    constexpr double rate = 48000.0;
    Controls controls;
    controls.isUnison = true;
    controls.volume16 = 10.0f;
    for (auto& oscillator : controls.oscillators)
    {
        oscillator.volume = 10.0f;
        oscillator.isOn = true;
    }
    Rig rig (rate, controls);
    const auto signal = rig.play (middleC, 0.5);
    const std::array<double, 4> expected { -13.58, -8.76, -14.28, -7.77 };
    for (size_t i = 0; i < expected.size(); ++i)
        check.closeTo ("UNISON: armónico " + digits ((double) (i + 1)) + " de los 16', dB",
                       levelAt (signal, rate, 0.5 * middleCHertz * (double) (i + 1)), expected[i], 0.4);

    controls.oscillators[0].wave = Aelita::Wave::saw;
    controls.oscillators[1].footage = Footage::feet32;
    Rig other (rate, controls);
    check.isTrue ("UNISON: sin REGISTERS ni TIMBRE", signal == other.play (middleC, 0.5));
}

//==============================================================================
// Pedal: a fondo no cambia nada, a medias -6 dB y suelto -60 dB
inline void testPedal (Checks& check)
{
    const auto levelWith = [] (float position)
    {
        Controls controls;
        controls.pedal = position;
        Rig rig (48000.0, controls);
        return rmsFrom (rig.play (middleC, 0.5), 48000.0, 0.1);
    };
    const auto full = levelWith (100.0f);
    check.closeTo ("Pedal a fondo: valor eficaz", full, 0.2255, 0.003);
    check.closeTo ("Pedal a la mitad, dB", decibels (levelWith (50.0f) / full), -6.0, 0.1);
    check.closeTo ("Pedal suelto, dB", decibels (levelWith (0.0f) / full), -60.0, 0.1);

    Aelita::Pedal pedal;
    pedal.prepare (48000.0);
    check.closeTo ("Pedal a fondo: ganancia 1 exacta", pedal.advance(), 1.0, 0.0);
    pedal.setPosition (0.0);
    check.isTrue ("Al soltarlo de golpe no salta", pedal.advance() > 0.99);
    for (int i = 0; i < 48000; ++i)
        pedal.advance();
    check.closeTo ("  y un segundo después está cerrado", pedal.advance(), 0.001, 1.0e-6);
    pedal.setPosition (1.0);
    for (int i = 0; i < 48000; ++i)
        pedal.advance();
    check.closeTo ("  y al pisarlo vuelve a 1 exacto", pedal.advance(), 1.0, 0.0);
}

// La misma semilla da la misma señal, también con deriva; el tamaño del bloque no cambia nada
inline void testRepeatability (Checks& check)
{
    const auto noteWith = [] (juce::uint64 seed, int blockSize)
    {
        Controls controls;
        controls.drift = 100.0f;
        Rig rig (48000.0, controls);
        rig.play (middleC, 0.03);
        rig.engine.reset (seed);
        rig.engine.noteOn (middleC);
        std::vector<float> samples (9600);
        for (int start = 0; start < (int) samples.size(); start += blockSize)
            rig.engine.render (samples.data() + start, std::min (blockSize, (int) samples.size() - start));
        return samples;
    };
    check.isTrue ("La misma semilla repite la nota", noteWith (7, 9600) == noteWith (7, 9600));
    check.isTrue ("  también en bloques de 37 muestras", noteWith (7, 9600) == noteWith (7, 37));
    check.isTrue ("Otra semilla la cambia", noteWith (7, 9600) != noteWith (8, 9600));
}

// Poly: acordes, robo de voz y vuelta a mono
inline void testPoly (Checks& check)
{
    constexpr double rate = 48000.0;
    Controls controls;
    controls.isPoly = true;
    controls.numVoices = 2;
    Rig rig (rate, controls);
    rig.engine.noteOn (middleC);
    const auto chord = rig.play (67, 0.5);
    check.isTrue ("Poly: suenan do4 y sol4", levelAt (chord, rate, middleCHertz) > -14.0
                                                && levelAt (chord, rate, 391.995) > -14.0);
    const auto stolen = rig.play (72, 0.5);
    check.isTrue ("Tercera nota con VOICES 2: quita la más antigua", levelAt (stolen, rate, middleCHertz) < -40.0
                                                                       && levelAt (stolen, rate, 523.251) > -14.0);
    rig.controls.isPoly = false;
    rig.apply();
    rig.render (0.5);
    check.isTrue ("Al pasar a mono, las notas se sueltan", ! rig.engine.isActive());
}

//==============================================================================
// Cada mando a 0 o a tope, con todos los botones pulsados
inline Controls extremeControls (float dial, bool isUnison)
{
    Controls controls;
    controls.masterTune = dial - 5.0f;
    for (auto& oscillator : controls.oscillators)
        oscillator = { dial - 5.0f, Footage::feet2, Aelita::Wave::saw, true, dial, true };
    controls.volume16 = dial;
    controls.isUnison = isUnison;
    controls.hasStrings = true;
    controls.isModulated = true;
    controls.lfoRate = dial;
    controls.lfoWave = Aelita::LfoWave::rampUp;
    controls.vibratoDepth = dial;
    controls.hasTremolo = true;
    controls.tremoloDepth = dial;
    controls.cutoff = 10.0f - dial;
    controls.resonance = dial;
    controls.envelopeDepth = dial;
    controls.keyboardControl1 = true;
    controls.keyboardControl2 = true;
    controls.timbre = { 0.0f, dial, dial };
    controls.volume = { 0.0f, dial, dial };
    controls.isPoly = isUnison;
    controls.numVoices = Aelita::maxVoices;
    controls.drift = 10.0f * dial;
    return controls;
}

inline void testExtremes (Checks& check)
{
    for (const auto rate : { 44100.0, 192000.0 })
    {
        for (const auto dial : { 0.0f, 10.0f })
        {
            for (const auto isUnison : { false, true })
            {
                Rig rig (rate, extremeControls (dial, isUnison));
                rig.engine.setPitchOffset (24.0);
                for (const auto note : { 0, 29, 60, 72, 100, 115, 120, 127 })
                    rig.engine.noteOn (note);
                const auto peak = largest (rig.render (0.2));
                const auto name = "Mandos a " + digits (dial) + atRate (rate)
                                  + (isUnison ? ", UNISON y Poly" : "") + ": pico hasta 1,5";
                check.closeTo (name, peak, 0.75, 0.75);
            }
        }
    }
}

// Las quince cartas de fábrica suenan y acaban
inline void testFactoryCards (Checks& check)
{
    constexpr double rate = 48000.0;
    for (const auto& card : Aelita::factoryCards())
    {
        Rig rig (rate, card.controls);
        const auto peak = largest (rig.play (middleC, 0.5));
        rig.engine.noteOff (middleC);
        rig.render (3.0);
        const auto name = std::string (card.name) + ": pico " + digits (peak, 3);
        check.isTrue (name + ", y acaba", peak > 0.01 && peak < 1.5 && ! rig.engine.isActive());
    }
}

inline int run()
{
    Checks check;
    testLaws (check);
    testCutoffLaw (check);
    testMixerLaw (check);
    testPitch (check);
    testWaves (check);
    testAliasing (check);
    testFilter (check);
    testEnvelopes (check);
    testKeyboard (check);
    testSilence (check);
    testVibrato (check);
    testStrings (check);
    testModulation (check);
    testUnison (check);
    testPedal (check);
    testRepeatability (check);
    testPoly (check);
    testExtremes (check);
    testFactoryCards (check);
    std::printf ("%d fallos\n", check.numFailed);
    return check.numFailed == 0 ? 0 : 1;
}
} // namespace AelitaTest
