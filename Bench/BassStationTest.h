// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// bassstationtest: el motor del Novation Bass Station Rack (Source/Engines/BassStation.h) contra las cifras de su
// modelo de referencia en Python (User/Bass Station/tools/make_test_figures.py). La incluye KoniBench.cpp
#pragma once

#include <cstdio>
#include <vector>

#include "../Source/Engines/BassStation.h"

namespace BassStationTest
{
using Signal = std::vector<double>;

struct Checks
{
    int numFailed = 0;

    void closeTo (const char* what, double got, double expected, double tolerance)
    {
        const auto isGood = std::abs (got - expected) <= tolerance; // con un NaN, falso
        std::printf ("%s %-58s -> %.5g (esperado %.5g, margen %.2g)\n", isGood ? "OK   " : "FALLO", what, got, expected,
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
// Medidas
inline double decibels (const Signal& signal)
{
    auto energy = 0.0;
    for (const auto sample : signal)
        energy += sample * sample;
    return 10.0 * std::log10 (energy / (double) signal.size() + 1.0e-24);
}

inline double largest (const Signal& signal)
{
    auto peak = 0.0;
    for (const auto sample : signal)
        peak = std::max (peak, std::abs (sample));
    return peak;
}

inline bool isFinite (const Signal& signal)
{
    for (const auto sample : signal)
        if (! std::isfinite (sample))
            return false;
    return true;
}

// Amplitud de una frecuencia, con ventana de Hann
inline double amplitudeAt (const Signal& signal, double hertz, double sampleRate)
{
    const auto step = juce::MathConstants<double>::twoPi * hertz / sampleRate;
    const auto windowStep = juce::MathConstants<double>::twoPi / (double) signal.size();
    auto real = 0.0;
    auto imaginary = 0.0;
    for (size_t i = 0; i < signal.size(); ++i)
    {
        const auto windowed = signal[i] * (1.0 - std::cos (windowStep * (double) i));
        real += windowed * std::cos (step * (double) i);
        imaginary += windowed * std::sin (step * (double) i);
    }
    return 2.0 * std::hypot (real, imaginary) / (double) signal.size();
}

// Frecuencia de más amplitud alrededor de una esperada, en pasos de 0,02 Hz
inline double pitchNear (const Signal& signal, double expected, double sampleRate)
{
    auto bestHertz = 0.0;
    auto bestAmplitude = 0.0;
    for (int i = -100; i <= 100; ++i)
    {
        const auto hertz = expected + 0.02 * i;
        const auto amplitude = amplitudeAt (signal, hertz, sampleRate);
        if (amplitude > bestAmplitude)
        {
            bestAmplitude = amplitude;
            bestHertz = hertz;
        }
    }
    return bestHertz;
}

//==============================================================================
// Programas de prueba
// Sierra del oscilador 1, filtro abierto y envolventes de puerta
inline BassStation::Program plainProgram()
{
    return {{ 3, 128, 10, 80, 128, 128, 3, 156, 3, 252, 0, 128, 3, 3, 254, 3, 3, 3, 3, 252, 3, 3, 128, 128, 3, 128,
              0, 0, 0, 0, 2, 0, 0xB1, 0x05 }};
}

// SINGLE, 24 dB y casi todas las modulaciones a la vez
inline BassStation::Program busyBass()
{
    return {{ 60, 140, 157, 180, 200, 90, 40, 180, 70, 90, 150, 170, 60, 130, 200, 110, 90, 40, 150, 60, 120, 140, 60,
              170, 220, 230, 105, 0, 0, 0, 7, 0, 17, 24 }};
}

// AUTOGLIDE, 12 dB, LFO al azar y sincronía
inline BassStation::Program busyLead()
{
    return {{ 30, 100, 10, 120, 90, 150, 200, 230, 3, 138, 210, 60, 3, 90, 150, 140, 200, 90, 100, 90, 60, 30, 180, 70,
              90, 80, 255, 0, 0, 0, 12, 0, 196, 98 }};
}

//==============================================================================
// Programa, mandos y SysEx
inline void checkProgramFormat (Checks& checks)
{
    for (const auto& program : { plainProgram(), busyBass(), busyLead() })
    {
        const auto again = BassStation::programFrom (BassStation::controlsFrom (program));
        checks.isTrue ("los 34 bytes vuelven iguales tras pasar por los mandos", again == program);

        const auto message = BassStation::sysExFrom (program);
        BassStation::Program received {};
        const auto isRead = BassStation::programFromSysEx (message.data(), (int) message.size(), received);
        checks.isTrue ("SysEx del Rack, ida y vuelta", isRead && received == program);
    }

    auto truncated = BassStation::sysExFrom (busyBass());
    auto untouched = plainProgram();
    const auto isShortRead = BassStation::programFromSysEx (truncated.data(), 40, untouched);
    checks.isTrue ("un SysEx cortado se rechaza y no toca el programa", ! isShortRead && untouched == plainProgram());
    truncated[3] = 0x33;
    const auto isForeignRead = BassStation::programFromSysEx (truncated.data(), (int) truncated.size(), untouched);
    checks.isTrue ("un SysEx de otra marca se rechaza", ! isForeignRead);

    const auto extremes = BassStation::programFrom (BassStation::Controls {});
    checks.closeTo ("un mando a 0 guarda 03h", extremes[BassStation::bytePortamento], 3, 0);
    checks.closeTo ("un mando a 10 guarda FCh", extremes[BassStation::byteCutoff], 252, 0);
    checks.closeTo ("SUSTAIN 1 a 10 guarda FEh, ya curvado", extremes[BassStation::byteEnvelope1 + 2], 254, 0);
}

// Formato de teclado: cada conmutador es una casilla por posición
inline void checkKeyboardFormat (Checks& checks)
{
    std::array<juce::uint8, 32> voice {};
    voice[BassStation::byteMix] = 0;
    voice[26] = 0x0A;  // LFO en sierra y 12 dB
    voice[27] = 0x14;  // 8' y oscilador 1 en sierra
    voice[28] = 0x24;  // pulso 2 por ENV 2 y pulso 1 manual
    voice[29] = 7;     // PITCH BEND
    voice[30] = 0x05;  // rueda
    voice[31] = 0x80;  // AUTOGLIDE
    const auto program = BassStation::programFromKeyboardFormat (voice);
    checks.closeTo ("teclado: conmutadores 1", program[BassStation::byteSwitches1], 0xA6, 0);
    checks.closeTo ("teclado: conmutadores 2", program[BassStation::byteSwitches2], 0x26, 0);
    checks.closeTo ("teclado: MIX a 0 pasa a 55h", program[BassStation::byteMix], 0x55, 0);
    checks.closeTo ("teclado: ataque 2 de 10h como poco", program[BassStation::byteEnvelope2], 0x10, 0);
    checks.closeTo ("teclado: PITCH BEND", program[BassStation::byteBend], 7, 0);
}

//==============================================================================
// Placa: las mismas palabras que el modelo, tick a tick
using WordList = std::array<int, 11>;

inline WordList listWords (const BassStation::FirmwareLaws::Words& words)
{
    return { words.cutoff, words.resonance, words.amplifier, words.pulse[0], words.pulse[1], words.ramp[0],
             words.ramp[1], words.period[0], words.period[1], words.level[0], words.level[1] };
}

// La secuencia de make_test_figures.py
inline void playScript (BassStation::FirmwareLaws& laws, int tick)
{
    switch (tick)
    {
        case 2:    laws.noteOn (48, 100); break;
        case 60:   laws.noteOn (55, 40); break;
        case 110:  laws.setWheel (90); break;
        case 140:  laws.noteOn (36, 127); break;
        case 180:  laws.setPitchBend (100); break;
        case 200:  laws.noteOff (36, 0); break;
        case 240:  laws.setPitchBend (20); break;
        case 260:  laws.noteOff (48, 0); break;
        case 300:  laws.setAftertouch (77); break;
        case 320:  laws.noteOff (55, 0); break;
        case 420:  laws.noteOn (72, 64); break;
        case 500:  laws.noteOff (72, 0); break;
        default:   break;
    }
}

struct Snapshot
{
    int tick;
    WordList words;
};

template <size_t numSnapshots>
void checkLaws (Checks& checks, const char* name, const BassStation::Program& program, juce::uint32 expectedSum,
                const std::array<Snapshot, numSnapshots>& snapshots)
{
    BassStation::FirmwareLaws laws;
    laws.setProgram (program);
    juce::uint32 sum = 0x811C9DC5u; // FNV-1a
    for (int tick = 0; tick < 700; ++tick)
    {
        playScript (laws, tick);
        const auto words = listWords (laws.tick());
        if (tick >= 2)
            for (const auto word : words)
                sum = (sum ^ (juce::uint32) word) * 0x01000193u;

        for (const auto& snapshot : snapshots)
        {
            if (snapshot.tick != tick)
                continue;
            const auto isEqual = snapshot.words == words;
            std::printf ("%s placa, programa %s, tick %d\n", isEqual ? "OK   " : "FALLO", name, tick);
            if (isEqual)
                continue;
            ++checks.numFailed;
            for (size_t i = 0; i < words.size(); ++i)
                std::printf ("      palabra %d: %d, esperada %d\n", (int) i, words[i], snapshot.words[i]);
        }
    }
    checks.isTrue ("placa: los 698 ticks completos, bit a bit", sum == expectedSum);
}

inline void checkBoard (Checks& checks)
{
    constexpr std::array<Snapshot, 6> bass {{
        { 59,  {{ 5632, 26880, 16335, 24320, 43264, 40213, 44950, 3588, 5356, 72, 87 }} },
        { 139, {{ 32512, 26880, 20535, 32768, 54272, 36203, 39637, 2555, 3417, 72, 87 }} },
        { 199, {{ 30464, 26880, 14535, 27648, 43264, 45419, 50071, 5573, 8261, 72, 87 }} },
        { 259, {{ 20736, 26880, 14535, 27648, 33024, 39104, 43798, 3266, 4859, 72, 87 }} },
        { 319, {{ 20736, 26880, 14535, 27648, 44032, 38805, 43457, 3185, 4721, 72, 87 }} },
        { 499, {{ 17664, 26880, 18935, 30208, 35072, 27585, 31680, 1232, 1743, 72, 87 }} },
    }};
    constexpr std::array<Snapshot, 6> lead {{
        { 59,  {{ 11776, 16640, 30435, 40960, 29696, 41409, 32042, 3969, 1797, 92, 31 }} },
        { 139, {{ 18176, 16640, 37485, 49664, 30208, 36609, 27819, 2644, 1257, 92, 31 }} },
        { 199, {{ 45056, 16640, 27285, 40960, 29440, 44502, 35969, 5157, 2505, 92, 31 }} },
        { 259, {{ 0, 16640, 27285, 33024, 29440, 42902, 33217, 4504, 1984, 92, 31 }} },
        { 319, {{ 11264, 16640, 27285, 41472, 29440, 42412, 33303, 4321, 1999, 92, 31 }} },
        { 499, {{ 58624, 16640, 34635, 34560, 29952, 30037, 21867, 1516, 759, 92, 31 }} },
    }};
    checkLaws (checks, "SINGLE", busyBass(), 0x583B0C49u, bass);
    checkLaws (checks, "AUTOGLIDE", busyLead(), 0x0CBBF9BAu, lead);
}

// Portamento a tope: 63 % del camino en 0,93 s. En las grabaciones, 0,95-1,00 s
inline void checkPortamento (Checks& checks)
{
    auto program = plainProgram();
    program[BassStation::bytePortamento] = 252;
    BassStation::FirmwareLaws laws;
    laws.setProgram (program);
    laws.noteOn (36, 100);
    for (int tick = 0; tick < 3000; ++tick)
        laws.tick();
    const auto start = (double) laws.tick().period[1];
    laws.noteOff (36, 0);
    laws.noteOn (60, 100);
    auto ticks = 0;
    auto octaves = 0.0;
    while (octaves < 2.0 * 0.632 && ticks < 2000)
    {
        octaves = std::log2 (start / laws.tick().period[1]);
        ++ticks;
    }
    checks.closeTo ("PORTAMENTO 10: constante de tiempo, s", ticks * 0.004, 0.93, 0.02);
}

//==============================================================================
// Voz
struct Rig
{
    double sampleRate;
    std::unique_ptr<BassStation::Machine> machine = std::make_unique<BassStation::Machine>();

    Rig (double rate, const BassStation::Program& program) : sampleRate (rate)
    {
        machine->prepare (sampleRate);
        machine->setProgram (program);
    }

    Signal render (double seconds)
    {
        Signal signal ((size_t) juce::roundToInt (seconds * sampleRate));
        for (auto& sample : signal)
            sample = machine->render (0.0);
        return signal;
    }

    // Una nota ya asentada
    Signal hold (int note)
    {
        machine->noteOn (note, 127);
        render (0.4);
        return render (0.4);
    }
};

inline void checkLevels (Checks& checks)
{
    auto pulse = plainProgram();
    pulse[BassStation::byteSwitches1] = 0x21;
    auto resonant = plainProgram();
    resonant[BassStation::byteResonance] = 255;
    auto secondOscillator = plainProgram();
    secondOscillator[BassStation::byteMix] = 252;
    auto closed = plainProgram();
    closed[BassStation::byteCutoff] = 0x40;
    auto whistling = closed;
    whistling[BassStation::byteResonance] = 255;

    for (const auto rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        std::printf ("-- %.0f Hz\n", rate);
        checks.closeTo ("sierra abierta, nota 60, dB", decibels (Rig (rate, plainProgram()).hold (60)), -15.6, 0.3);
        checks.closeTo ("pulso, dB", decibels (Rig (rate, pulse).hold (60)), -10.0, 0.3);
        const auto resonantLevel = decibels (Rig (rate, resonant).hold (60));
        // El modelo de referencia no llega a 192 kHz. Ahí la banda limitada de los osciladores quita 0,3 dB a la
        // resonancia, que está en 13,1 kHz, en vez de los 1,1 dB de 96 kHz: suena 0,6 dB más alta [C]
        const auto expectedLevel = rate > 100000.0 ? -19.1 : -19.7;
        checks.closeTo ("resonancia a tope: los osciladores bajan, dB", resonantLevel, expectedLevel, 0.5);
        checks.closeTo ("corte 40h, nota 36, dB", decibels (Rig (rate, closed).hold (36)), -17.8, 0.4);
        checks.closeTo ("corte 40h con resonancia a tope, dB", decibels (Rig (rate, whistling).hold (36)), -6.2, 0.5);
    }
    const auto first = Rig (48000.0, plainProgram()).hold (60);
    const auto second = Rig (48000.0, secondOscillator).hold (60);
    checks.closeTo ("oscilador 1, un paso por encima, Hz", pitchNear (first, 262.1, 48000.0), 262.16, 0.15);
    checks.closeTo ("oscilador 2, Hz", pitchNear (second, 261.6, 48000.0), 261.64, 0.1);
}

// Entre los armónicos de una nota aguda no debe asomar nada
inline void checkAliasing (Checks& checks)
{
    auto program = plainProgram();
    program[BassStation::byteMix] = 252; // el oscilador 2, sin la fluctuación del 1
    Rig rig (48000.0, program);
    const auto signal = rig.hold (95);
    const auto fundamental = pitchNear (signal, 1976.0, 48000.0);
    const auto reference = amplitudeAt (signal, fundamental, 48000.0);
    auto worst = 0.0;
    for (int hertz = 100; hertz < 18000; hertz += 5)
    {
        const auto ratio = hertz / fundamental;
        if (std::abs (ratio - std::round (ratio)) * fundamental > 60.0) // fuera de la falda de la ventana
            worst = std::max (worst, amplitudeAt (signal, hertz, 48000.0));
    }
    const auto worstDecibels = 20.0 * std::log10 (worst / reference + 1.0e-12);
    checks.isTrue ("nota 95: el aliasing queda por debajo de -70 dB", worstDecibels < -70.0);
}

inline void checkGate (Checks& checks)
{
    Rig rig (48000.0, plainProgram());
    checks.closeTo ("antes de la primera nota, silencio exacto", largest (rig.render (0.05)), 0.0, 0.0);
    // El periodo nuevo entra al acabar el ciclo en curso, y hasta entonces el oscilador no suena. Al encender está en
    // la nota 24, 30,6 ms por ciclo; después, en la última tocada
    rig.machine->noteOn (60, 127);
    checks.isTrue ("la primera nota se oye antes de 31 + 8 ms", largest (rig.render (0.039)) > 0.05);
    rig.render (0.3);
    rig.machine->noteOff (60, 0);
    rig.render (1.5);
    rig.machine->noteOn (60, 127);
    checks.isTrue ("la siguiente se oye antes de 8 ms", largest (rig.render (0.008)) > 0.05);
    rig.render (0.3);
    rig.machine->noteOff (60, 0);
    rig.render (1.5);
    checks.closeTo ("tras soltar, silencio exacto", largest (rig.render (0.2)), 0.0, 0.0);

    // RELEASE 150: el modelo cae 20 dB en 0,13 s y 40 dB en 0,26 s
    auto program = plainProgram();
    program[BassStation::byteEnvelope1 + 3] = 150;
    Rig slow (48000.0, program);
    const auto before = decibels (slow.hold (60));
    slow.machine->noteOff (60, 0);
    slow.render (0.12);
    checks.closeTo ("RELEASE 150 a los 0,13 s, dB", decibels (slow.render (0.02)) - before, -20.0, 2.5);
    slow.render (0.11);
    checks.closeTo ("RELEASE 150 a los 0,26 s, dB", decibels (slow.render (0.02)) - before, -40.0, 4.0);
}

inline void checkRepeatability (Checks& checks)
{
    Rig first (48000.0, busyLead());
    Rig second (48000.0, busyLead());
    Rig other (48000.0, busyLead());
    first.machine->reset (7);
    second.machine->reset (7);
    other.machine->reset (8);
    const auto reference = first.hold (50);
    checks.isTrue ("con la misma semilla, la misma señal", reference == second.hold (50));
    checks.isTrue ("con otra semilla, otra", reference != other.hold (50));
}

// Todos los mandos en los topes, moviéndose, con notas extremas y entrada externa pasada de nivel
inline void checkExtremes (Checks& checks)
{
    for (const auto rate : { 44100.0, 192000.0 })
    {
        Rig rig (rate, plainProgram());
        BassStation::Machine::Settings settings;
        settings.usesExternalInput = true;
        settings.board.tuningSteps = 255;
        settings.board.beatsPerMinute = 300.0;
        rig.machine->setSettings (settings);
        Signal signal;
        for (int round = 0; round < 60; ++round)
        {
            BassStation::Program program {};
            for (size_t i = 0; i < program.size(); ++i)
            {
                const auto random = KoniRandom::key ((juce::uint64) round, (juce::uint64) i);
                program[i] = (random & 1) != 0 ? (juce::uint8) 0xFF : (juce::uint8) 0;
            }
            rig.machine->setProgram (program);
            rig.machine->setPitchBend ((round & 1) != 0 ? 127 : 0);
            rig.machine->setWheel ((round & 2) != 0 ? 127 : 0);
            rig.machine->setAftertouch ((round & 4) != 0 ? 127 : 0);
            rig.machine->noteOn ((round & 1) != 0 ? 120 : 12, 127);
            for (int i = 0; i < 1500; ++i)
                signal.push_back (rig.machine->render ((i & 64) != 0 ? 10.0 : -10.0));
        }
        checks.isTrue ("mandos en los topes: señal finita", isFinite (signal));
        checks.isTrue ("mandos en los topes: señal acotada", largest (signal) < 3.0);
    }
}

inline void checkExternalInput (Checks& checks)
{
    auto program = plainProgram();
    program[BassStation::byteMix] = 3;
    Rig rig (48000.0, program);
    BassStation::Machine::Settings settings;
    rig.machine->setSettings (settings);
    checks.isTrue ("MIX a 0 sin entrada externa: los osciladores callan", decibels (rig.hold (60)) < -80.0);

    settings.usesExternalInput = true;
    rig.machine->setSettings (settings);
    Signal signal;
    for (int i = 0; i < 24000; ++i)
        signal.push_back (rig.machine->render (std::sin (juce::MathConstants<double>::twoPi * 440.0 * i / 48000.0)));
    checks.closeTo ("entrada externa: seno de 440 Hz a fondo de escala, dB", decibels (signal), -5.6, 0.5);
}

inline void checkPoly (Checks& checks)
{
    Rig rig (48000.0, plainProgram());
    BassStation::Machine::Settings settings;
    settings.isPoly = true;
    settings.numVoices = 3;
    rig.machine->setSettings (settings);
    rig.machine->noteOn (48, 127);
    rig.machine->noteOn (55, 127);
    rig.render (0.3);
    const auto both = rig.render (0.3);
    const auto low = amplitudeAt (both, 131.08, 48000.0);
    const auto high = amplitudeAt (both, 196.35, 48000.0);
    checks.isTrue ("Poly: suenan las dos notas", low > 0.05 && high > 0.05);
    rig.machine->noteOff (48, 0);
    rig.machine->noteOff (55, 0);
    rig.render (1.5);
    checks.closeTo ("Poly: silencio exacto al soltar", largest (rig.render (0.1)), 0.0, 0.0);

    settings.isPoly = false;
    rig.machine->setSettings (settings);
    rig.machine->noteOn (48, 127);
    rig.machine->noteOn (55, 127);
    rig.render (0.3);
    const auto mono = rig.render (0.3);
    checks.isTrue ("Mono: manda la última nota", amplitudeAt (mono, 131.08, 48000.0) < 0.005);
}

//==============================================================================
// Una placa ajena, que solo entrega códigos fijos y flancos a 100 Hz: la voz no debe notar la diferencia
class FixedBoard final : public BassStation::ControlBoard
{
public:
    void prepare (double sampleRate) override                        { samplesPerCycle = sampleRate / 100.0; }
    void reset (juce::uint64) override                               {}
    void setProgram (const BassStation::Program&) override           {}
    void setSettings (const BassStation::BoardSettings&) override    {}
    void noteOn (int, int) override                                  { isOpen = true; }
    void noteOff (int, int) override                                 { isOpen = false; }
    void allNotesOff() override                                      { isOpen = false; }
    void setPitchBend (int) override                                 {}
    void setWheel (int) override                                     {}
    void setAftertouch (int) override                                {}
    void setBreath (int) override                                    {}
    void setVolume (int) override                                    {}
    void restartLfoClock() override                                  {}
    bool isLfoLedOn() const override                                 { return false; }
    float envelopeLevel (int) const override                         { return isOpen ? 1.0f : 0.0f; }

    const BassStation::ControlFrame& nextFrame() override
    {
        frame.dac[BassStation::dacCutoff] = 0;
        frame.dac[BassStation::dacResonance] = 0xFF0;
        frame.dac[BassStation::dacRamp1] = 0xA80;
        frame.dac[BassStation::dacAmplifier] = isOpen ? 0x01F : 0xFFF;
        frame.level = { 255, 0 };
        frame.resets[0].count = 0;
        if (samplesToEdge < 1.0)
        {
            frame.resets[0].add (samplesToEdge);
            samplesToEdge += samplesPerCycle;
        }
        samplesToEdge -= 1.0;
        return frame;
    }

private:
    BassStation::ControlFrame frame;
    double samplesPerCycle = 480.0;
    double samplesToEdge = 0.0;
    bool isOpen = false;
};

inline void checkReplacementBoard (Checks& checks)
{
    Rig rig (48000.0, plainProgram());
    FixedBoard board;
    board.prepare (48000.0);
    rig.machine->setBoard (0, &board);
    const auto replaced = rig.hold (60);
    checks.isTrue ("placa sustituida: suenan sus 100 Hz", amplitudeAt (replaced, 100.0, 48000.0) > 0.05);
    checks.isTrue ("placa sustituida: no queda nada de la otra", amplitudeAt (replaced, 262.16, 48000.0) < 0.002);
    rig.machine->setBoard (0, nullptr);
    rig.render (0.5);
    checks.closeTo ("al volver a las leyes, el nivel de siempre, dB", decibels (rig.hold (60)), -15.6, 0.3);
}

inline int run()
{
    Checks checks;
    checkProgramFormat (checks);
    checkKeyboardFormat (checks);
    checkBoard (checks);
    checkPortamento (checks);
    checkLevels (checks);
    checkAliasing (checks);
    checkGate (checks);
    checkRepeatability (checks);
    checkExtremes (checks);
    checkExternalInput (checks);
    checkPoly (checks);
    checkReplacementBoard (checks);
    std::printf ("%d fallos\n", checks.numFailed);
    return checks.numFailed == 0 ? 0 : 1;
}
} // namespace BassStationTest
