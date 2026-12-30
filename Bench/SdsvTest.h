// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// sdsvtest: los módulos del Simmons SDS-V (Source/Engines/Sdsv.h) contra las cifras de su modelo de referencia en
// Python y contra el manual de usuario. La incluye KoniBench.cpp
#pragma once

#include <functional>

#include "../Source/Engines/Sdsv.h"

namespace SdsvTest
{
using Signal = std::vector<double>;

struct Checks
{
    int numFailed = 0;

    void closeTo (const char* what, double got, double expected, double tolerance)
    {
        const auto isGood = std::abs (got - expected) <= tolerance; // con un NaN, falso
        std::printf ("%s %-58s -> %.4g (esperado %.4g, margen %.2g)\n", isGood ? "OK   " : "FALLO", what, got, expected,
                     tolerance);
        if (! isGood)
            ++numFailed;
    }

    void isTrue (const char* what, bool isGood)
    {
        std::printf ("%s %s\n", isGood ? "OK   " : "FALLO", what);
        if (! isGood)
            ++numFailed;
    }
};

//==============================================================================
// Una EPROM de prueba: un triángulo de 64 muestras por ciclo
inline Sdsv::Roms makeRoms()
{
    constexpr int period = 64;
    Sdsv::Roms roms;
    for (int i = 0; i < Sdsv::Roms::chipSize; ++i)
    {
        const auto position = i % period;
        const auto height = std::min (position, period - position); // de 0 a 32
        roms.hihatChip[(size_t) i] = (juce::uint8) (64 + 4 * height);
    }
    roms.cymbalChip = roms.hihatChip;
    roms.hasHihat = true;
    roms.hasCymbal = true;
    return roms;
}

// Una máquina con la memoria de fábrica y todos los volúmenes a tope
struct Rig
{
    double sampleRate;
    const Sdsv::Roms* roms;
    Sdsv::Machine machine;
    Sdsv::Controls controls;

    explicit Rig (double rate, const Sdsv::Roms* testRoms = nullptr) : sampleRate (rate), roms (testRoms)
    {
        for (int module = 0; module < Sdsv::numModules; ++module)
            controls.knobs[(size_t) module] = Sdsv::startingKnobs (module, 0);
        controls.sensitivity.fill (0.5f);
        controls.volume.fill (1.0f);
        machine.prepare (sampleRate);
        apply();
    }

    void apply() { machine.setControls (controls); }

    void setKnobs (int which, const Sdsv::Knobs& knobs)
    {
        controls.knobs[(size_t) which] = knobs;
        apply();
    }

    void strike (int which, double force) { machine.strike (roms, which, force, Sdsv::Input::sequencer); }

    // Canal izquierdo de la salida elegida
    Signal render (double seconds)
    {
        Signal signal ((size_t) juce::roundToInt (seconds * sampleRate));
        for (auto& sample : signal)
            sample = machine.render (roms).left;
        return signal;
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

inline double decibels (double ratio) { return 20.0 * std::log10 (ratio); }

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

// Volumen en ventanas de 10 ms: energía de las muestras anteriores a cada una
inline Signal energyOf (const Signal& signal, double sampleRate)
{
    const auto width = (size_t) juce::roundToInt (0.010 * sampleRate);
    Signal energy (signal.size());
    auto sum = 0.0;
    for (size_t i = 0; i < signal.size(); ++i)
    {
        sum += signal[i] * signal[i];
        if (i >= width)
            sum -= signal[i - width] * signal[i - width];
        energy[i] = sum;
    }
    return energy;
}

// Milisegundos desde el momento más fuerte hasta caer esos decibelios
inline double fallMilliseconds (const Signal& signal, double sampleRate, double fall)
{
    const auto energy = energyOf (signal, sampleRate);
    const auto top = std::max_element (energy.begin(), energy.end());
    const auto limit = *top * std::pow (10.0, -fall / 10.0);
    const auto isBelow = [limit] (double value) { return value < limit; };
    const auto below = std::find_if (top, energy.end(), isBelow);
    return 1000.0 * (double) (below - top) / sampleRate;
}

//==============================================================================
// Leyes de los mandos, en los topes y en algún punto intermedio
inline void testLaws (Checks& check)
{
    using namespace Sdsv;
    check.closeTo ("Tono: mando a 0", pitchLaw (0.0, 0.0).restHertz, 0.0, 1.0e-9);
    check.closeTo ("Tono: mando a tope, Hz", pitchLaw (1.0, 0.0).restHertz, 422.8, 1.0);
    const auto highest = pitchLaw (1.0, 1.0);
    check.closeTo ("Tono y bend a tope, Hz", highest.restHertz + 13.0 * highest.hertzPerEnvelopeVolt, 845.5, 1.0);

    const auto cutoffOf = [] (double position)
    {
        return cutoffHertz (supplyVolts * 150.0 / 270.0 - summerVolts (memoryVolts, position));
    };
    check.closeTo ("Ruido: corte con el mando a 0, Hz", cutoffOf (0.0), 126.0, 1.0);
    check.closeTo ("Ruido: corte con el mando a tope, Hz", cutoffOf (1.0), 17740.0, 100.0);

    check.closeTo ("EPROM: reloj parado con tone a 0", clockLaw (0.0, 0.5).hertz (0.0), 0.0, 1.0e-9);
    check.closeTo ("EPROM: reloj con tone a 1/4, Hz", clockLaw (0.25, 0.5).hertz (0.0), 30414.0, 50.0);
    check.closeTo ("EPROM: reloj con tone a tope, Hz", clockLaw (1.0, 0.5).hertz (0.0), 44966.0, 50.0);

    // Manual, p. 17: 7 V o 75 mV dan el volumen máximo
    check.closeTo ("Disparo de 7 V: envolvente baja, V", peaksOf (triggerFromSequencer (1.0)).low, 12.4, 0.1);
    check.closeTo ("Disparo de 1 V: envolvente baja, V", peaksOf (triggerFromSequencer (1.0e-6)).low, 1.05, 0.05);
    check.closeTo ("Disparo sin fuerza, V", triggerFromSequencer (0.0), 0.0, 0.0);
    check.closeTo ("Pad con sens a 0, V", triggerFromPad (1.0, 0.0), 0.0, 0.0);
}

// Oscilador solo: el tono es el de la ley de sus mandos a cualquier frecuencia de muestreo
inline void testPitch (Checks& check)
{
    for (const auto rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Rig rig (rate);
        rig.setKnobs (Sdsv::bass, { 0.0f, 0.5f, 0.0f, 0.5f, 1.0f, 1.0f });
        rig.strike (Sdsv::bass, 1.0);
        const auto name = "Bombo sin bend a " + juce::String (rate / 1000.0, 1) + " kHz: tono, Hz";
        check.closeTo (name.toRawUTF8(), hertzFrom (rig.render (0.3), rate, 0.05), 185.3, 1.0);
    }
}

// Caídas y nivel de los tres tambores
inline void testDecays (Checks& check)
{
    struct Expected
    {
        const char* name;
        int module;
        double to20; // ms hasta -20 dB
        double to40; // ms hasta -40 dB
        double level; // valor eficaz de los primeros 50 ms
    };
    const std::array<Expected, 3> drums {{
        { "Bombo", Sdsv::bass, 212.0, 373.0, 0.544 },
        { "Caja", Sdsv::snare, 160.0, 318.0, 0.225 },
        { "Tom agudo", Sdsv::highTom, 383.0, 664.0, 0.515 },
    }};
    for (const auto rate : { 44100.0, 96000.0 })
    {
        for (const auto& drum : drums)
        {
            Rig rig (rate);
            rig.strike (drum.module, 1.0);
            const auto signal = rig.render (1.2);
            const Signal start (signal.begin(), signal.begin() + juce::roundToInt (0.05 * rate));
            const auto name = juce::String (drum.name) + " a " + juce::String (rate / 1000.0, 1) + " kHz: ";
            // La caja es sobre todo ruido: su caída depende algo más de la semilla
            const auto margin = drum.module == Sdsv::snare ? 0.10 : 0.05;
            check.closeTo ((name + "-20 dB, ms").toRawUTF8(), fallMilliseconds (signal, rate, 20.0), drum.to20,
                        margin * drum.to20);
            check.closeTo ((name + "-40 dB, ms").toRawUTF8(), fallMilliseconds (signal, rate, 40.0), drum.to40,
                        margin * drum.to40);
            check.closeTo ((name + "nivel").toRawUTF8(), rms (start), drum.level, margin * drum.level);
        }
    }
}

// La fuerza cambia el nivel; sin fuerza no hay golpe; un golpe flojo no corta a uno fuerte
inline void testForce (Checks& check)
{
    constexpr double rate = 48000.0;
    const std::array<std::pair<double, double>, 3> levels {{ { 0.25, -18.9 }, { 0.5, -12.5 }, { 1.0, -6.7 } }};
    for (const auto& [force, expected] : levels)
    {
        Rig rig (rate);
        rig.strike (Sdsv::highTom, force);
        const auto name = "Tom agudo, fuerza " + juce::String (force, 2) + ": nivel, dB";
        check.closeTo (name.toRawUTF8(), decibels (rms (rig.render (0.1))), expected, 1.0);
    }

    Rig silent (rate);
    silent.strike (Sdsv::bass, 0.0);
    check.isTrue ("Fuerza 0: no suena", ! silent.machine.isActive());

    Rig rig (rate);
    Rig alone (rate);
    rig.strike (Sdsv::bass, 1.0);
    alone.strike (Sdsv::bass, 1.0);
    rig.render (0.05);
    alone.render (0.05);
    rig.strike (Sdsv::bass, 0.1);
    check.isTrue ("Un golpe flojo no corta al fuerte", rms (rig.render (0.15)) > 0.8 * rms (alone.render (0.15)));
}

// Al acabar, cero exacto; al callar, también
inline void testSilence (Checks& check)
{
    constexpr double rate = 48000.0;
    Rig rig (rate);
    rig.strike (Sdsv::bass, 1.0);
    rig.render (0.6);
    check.isTrue ("Bombo a los 0,6 s: aún suena", rig.machine.isActive());
    rig.render (0.3);
    check.isTrue ("Bombo a los 0,9 s: ha acabado", ! rig.machine.isActive());
    check.closeTo ("  y su salida es cero", largest (rig.render (0.1)), 0.0, 0.0);

    rig.strike (Sdsv::lowTom, 1.0);
    rig.render (0.01);
    check.isTrue ("Luz del tom grave", rig.machine.litModules() == (1u << Sdsv::lowTom));
    rig.machine.silence();
    check.isTrue ("silence() calla", ! rig.machine.isActive() && rig.machine.litModules() == 0u);
}

// La misma semilla da la misma señal
inline void testSeed (Checks& check)
{
    const auto snareWith = [] (juce::uint64 seed)
    {
        Rig rig (48000.0);
        rig.strike (Sdsv::snare, 1.0);
        rig.render (0.02);
        rig.machine.reset (seed);
        rig.strike (Sdsv::snare, 1.0);
        return rig.render (0.1);
    };
    check.isTrue ("La misma semilla repite la caja", snareWith (7) == snareWith (7));
    check.isTrue ("Otra semilla la cambia", snareWith (7) != snareWith (8));
}

// Rim shot: solo con un pad, fuerte y con sens alto
inline void testRim (Checks& check)
{
    const auto snareBy = [] (const std::function<void (Rig&)>& strike)
    {
        Rig rig (48000.0);
        rig.controls.sensitivity[Sdsv::snare] = 1.0f;
        rig.apply();
        strike (rig);
        return rig.render (0.05);
    };
    const auto padStrike = [] (Rig& rig) { rig.machine.strike (nullptr, Sdsv::snare, 1.0, Sdsv::Input::pad); };
    const auto rim = snareBy ([] (Rig& rig) { rig.machine.strikeRim(); });
    const auto pad = snareBy (padStrike);
    auto difference = snareBy ([] (Rig& rig) { rig.strike (Sdsv::snare, 1.0); });
    for (size_t i = 0; i < rim.size(); ++i)
        difference[i] -= rim[i];
    check.isTrue ("Pad con sens a tope: rim shot", pad == rim);
    check.isTrue ("Por secuenciador, nunca", rms (difference) > 0.3 * rms (rim));
}

// Charles y platillo: callan sin EPROM y con ella siguen al reloj
inline void testEproms (Checks& check)
{
    constexpr double rate = 48000.0;
    Rig empty (rate);
    empty.strike (Sdsv::hihat, 1.0);
    empty.machine.strikeBell (nullptr, 1.0, Sdsv::Input::sequencer);
    empty.machine.pressPedal (nullptr);
    check.isTrue ("Sin EPROM, charles y platillo callan", ! empty.machine.isActive());

    const auto roms = makeRoms();
    Rig rig (rate, &roms);
    rig.setKnobs (Sdsv::hihat, { 0.5f, 0.25f, 0.5f, 0.6f, 1.0f, 1.0f });
    rig.strike (Sdsv::hihat, 1.0);
    check.closeTo ("EPROM de 64 muestras por ciclo: tono, Hz", hertzFrom (rig.render (0.25), rate, 0.05), 475.2, 5.0);
    rig.machine.setPedal (true);
    rig.render (0.1);
    check.isTrue ("El pedal corta el charles", ! rig.machine.isActive());
    rig.machine.pressPedal (&roms);
    check.isTrue ("  y al pisarlo suena", rms (rig.render (0.01)) > 0.001);

    Rig bell (rate, &roms);
    bell.setKnobs (Sdsv::cymbal, { 0.5f, 0.4f, 0.5f, 0.6f, 0.5f, 0.0f });
    bell.machine.strikeBell (&roms, 1.0, Sdsv::Input::sequencer);
    check.isTrue ("Campana con el último mando a 0: suena", rms (bell.render (0.05)) > 0.01);
    bell.roms = nullptr;
    check.closeTo ("EPROM retirada mientras suena: cero", largest (bell.render (0.01)), 0.0, 0.0);
}

// Lectura de la carpeta: por nombre y solo ficheros de 4096 bytes
inline void testLoading (Checks& check)
{
    const auto temporary = juce::File::getSpecialLocation (juce::File::tempDirectory);
    const auto folder = temporary.getNonexistentChildFile ("sdsvtest", {});
    juce::String report;
    check.isTrue ("Carpeta que no existe: ninguna", Sdsv::Roms::load (folder, report) == nullptr);

    folder.createDirectory();
    const auto chip = makeRoms().hihatChip;
    folder.getChildFile ("hihat.bin").replaceWithData (chip.data(), chip.size());
    folder.getChildFile ("cymbal.bin").replaceWithData (chip.data(), chip.size() / 2);
    const auto roms = Sdsv::Roms::load (folder, report);
    check.isTrue ("hihat.bin de 4096 bytes: leída", roms != nullptr && roms->hasHihat && roms->hihatChip == chip);
    check.isTrue ("cymbal.bin a medias: rechazada", roms != nullptr && ! roms->hasCymbal);
    folder.deleteRecursively();
}

// Volúmenes, estéreo y salidas separadas
inline void testMixer (Checks& check)
{
    constexpr double rate = 48000.0;
    const auto bassLevel = [] (float bassVolume)
    {
        Rig rig (rate);
        rig.controls.volume[Sdsv::bass] = bassVolume;
        rig.apply();
        rig.strike (Sdsv::bass, 1.0);
        return rms (rig.render (0.1));
    };
    check.closeTo ("vol a la mitad, los demás a tope", bassLevel (0.5f) / bassLevel (1.0f), 0.303, 0.003);
    check.closeTo ("vol a 0", bassLevel (0.0f), 0.0, 0.0);

    Rig stereo (rate);
    stereo.controls.output = Sdsv::Output::stereo;
    stereo.controls.volume.fill (0.0f); // en la salida estéreo no cuentan
    stereo.apply();
    stereo.strike (Sdsv::highTom, 1.0);
    stereo.render (0.005);
    const auto sample = stereo.machine.render (nullptr);
    check.closeTo ("Estéreo: el tom agudo, a la izquierda", sample.left / sample.right, 3.0, 1.0e-6);

    Rig whole (rate);
    Rig parts (rate);
    for (const auto module : { Sdsv::bass, Sdsv::snare, Sdsv::lowTom })
    {
        whole.strike (module, 0.8);
        parts.strike (module, 0.8);
    }
    auto worst = 0.0;
    for (int i = 0; i < 4800; ++i)
    {
        auto sum = 0.0;
        parts.machine.renderParts (nullptr, [&sum] (size_t, Sdsv::StereoSample part) { sum += part.left; });
        worst = std::max (worst, std::abs (sum - whole.machine.render (nullptr).left));
    }
    check.closeTo ("Las salidas separadas suman la mezcla", worst, 0.0, 1.0e-12);
}

// Todos los mandos a 0 o a tope: señal finita y acotada
inline void testExtremes (Checks& check)
{
    const auto roms = makeRoms();
    for (const auto rate : { 44100.0, 192000.0 })
    {
        for (const auto position : { 0.0f, 1.0f })
        {
            auto top = 0.0;
            for (int module = 0; module < Sdsv::numModules; ++module)
            {
                Rig rig (rate, &roms);
                rig.setKnobs (module, { position, position, position, position, position, position });
                rig.strike (module, 1.0);
                const auto peak = largest (rig.render (0.2));
                top = std::isfinite (peak) ? std::max (top, peak) : 1.0e9;
            }
            const auto name = "Mandos a " + juce::String (position, 0) + ", " + juce::String (rate / 1000.0, 1)
                              + " kHz: pico hasta 2";
            check.closeTo (name.toRawUTF8(), top, 1.0, 1.0);
        }
    }
}

inline int run()
{
    Checks check;
    testLaws (check);
    testPitch (check);
    testDecays (check);
    testForce (check);
    testSilence (check);
    testSeed (check);
    testRim (check);
    testEproms (check);
    testLoading (check);
    testMixer (check);
    testExtremes (check);
    std::printf ("%d fallos\n", check.numFailed);
    return check.numFailed == 0 ? 0 : 1;
}
} // namespace SdsvTest
