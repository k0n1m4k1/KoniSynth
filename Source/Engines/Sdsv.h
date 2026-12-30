// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp antes de Engines/DrumMachine.h. Solo necesita JUCE: lo demás lo incluye él.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

#include "../Dsp/BlepBuffer.h"
#include "../Dsp/OnePole.h"
#include "../Dsp/RandomClock.h"

//==============================================================================
// Simmons SDS-V (1981): cinco módulos analógicos (bombo, caja y tres toms) y dos digitales (charles y platillo), que
// leen una EPROM que aporta el usuario: no se incluye (principio 8) y sin ella callan.
//
// Un golpe carga dos condensadores que se vacían por el mando decay. Uno llega a su tope con casi cualquier golpe
// (envolvente alta) y el otro mide la fuerza (baja). Las dos mueven dos VCA en serie, el tono y el corte del ruido.
//
// Fuentes: esquema del módulo y placa digital del manual de servicio, valores de la lista de piezas del clon de
// SyntherJack (misma numeración) y hojas de datos. El detalle, con lo que cuadra y lo que no con las grabaciones, está
// en User/Drum Machine/Simmons SDS-V/HARDWARE.md. En los comentarios: [V] verificado en la fuente, [C] calculado, [M]
// medido en grabaciones, [E] estimado.
namespace Sdsv
{
enum Module { bass, snare, highTom, mediumTom, lowTom, hihat, cymbal, numModules };

// Mandos de una memoria, de 0 a 1, de arriba abajo en el panel
struct Knobs
{
    float noise = 0.5f;      // corte del filtro de ruido. Charles y platillo: barrido del filtro, con el reposo en 0,5
    float tone = 0.5f;       // tono del oscilador o velocidad de lectura de la EPROM
    float bend = 0.5f;       // caída del tono tras el golpe. Charles y platillo: en los dos sentidos, reposo en 0,5
    float decay = 0.5f;
    float noiseTone = 0.5f;  // 0, ruido; 1, tono
    float clickDrum = 0.5f;  // 0, solo el clic; 1, el tambor entero. Charles: nivel. Platillo: 0, campana; 1, plato
};

// Lo que cambia de un módulo a otro: puentes, piezas y ajustes internos
struct ModuleParts
{
    bool isDigital;
    bool bendsWithForce;  // puente C-B del esquema: el bend sale de la envolvente baja [V]
    bool hasToneFilter;   // 1 k y 0,47 uF tras el oscilador, solo en los toms [V]
    double sweepTrim;     // R25: cuánto abre el filtro de ruido la envolvente baja. En la caja, 0 [V]; el resto [E]
    double wobbleHertz;   // R26: vaivén del tono, Hz de pico [M]
    double restCutoff;    // módulos digitales: corte del filtro con el barrido en reposo, Hz [M] charles, [E] platillo
    double panorama;      // R28: 0, izquierda; 1, derecha. Lados del manual de usuario (p. 15) [V]; cuánto [E]
};

inline const ModuleParts& partsOf (int module)
{
    // El manual no dice de qué lado sale el platillo: aquí, enfrente del charles [E]
    static const std::array<ModuleParts, numModules> table {{
        { false, false, false, 0.15, 6.0,  0.0,     0.5 },  // bombo
        { false, false, false, 0.0,  11.0, 0.0,     0.5 },  // caja
        { false, true,  true,  0.15, 6.0,  0.0,     0.25 }, // tom agudo
        { false, true,  true,  0.15, 6.0,  0.0,     0.5 },  // tom medio
        { false, true,  true,  0.15, 6.0,  0.0,     0.75 }, // tom grave
        { true,  true,  false, 0.0,  0.0,  18000.0, 0.25 }, // charles
        { true,  true,  false, 0.0,  0.0,  10000.0, 0.75 }, // platillo
    }};
    return table[(size_t) module];
}

// Punto de partida de las cuatro memorias (memory de 0 a 3; la 0 es «factory»). Simmons no publicó cifras: los
// ajustes son de oído y cercanos a los de las grabaciones medidas, y las memorias 3 y 4 siguen lo que cuenta el manual
// (p. 9: bombos flojo y sin apagar, cajas floja y tensa, timbales y roto toms) [E]
inline const Knobs& startingKnobs (int module, int memory)
{
    static const std::array<std::array<Knobs, 4>, numModules> table {{
        {{ { 0.80f, 0.03f, 0.45f, 0.19f, 0.95f, 0.70f },     // bombo
           { 0.80f, 0.03f, 0.45f, 0.19f, 0.95f, 0.70f },
           { 0.65f, 0.02f, 0.25f, 0.15f, 0.90f, 0.80f },     // flojo
           { 0.85f, 0.03f, 0.50f, 0.32f, 0.92f, 0.90f } }},  // sin apagar
        {{ { 0.90f, 0.10f, 0.65f, 0.18f, 0.55f, 0.35f },     // caja
           { 0.90f, 0.10f, 0.65f, 0.18f, 0.55f, 0.35f },
           { 0.80f, 0.05f, 0.45f, 0.22f, 0.60f, 0.45f },     // floja
           { 0.98f, 0.35f, 0.55f, 0.14f, 0.45f, 0.35f } }},  // tensa
        {{ { 0.88f, 0.16f, 0.62f, 0.34f, 0.92f, 0.70f },     // tom agudo
           { 0.88f, 0.16f, 0.62f, 0.34f, 0.92f, 0.70f },
           { 0.70f, 0.40f, 0.12f, 0.60f, 0.98f, 0.90f },     // timbal
           { 0.92f, 0.45f, 0.35f, 0.20f, 0.95f, 0.80f } }},  // roto tom
        {{ { 0.85f, 0.09f, 0.50f, 0.38f, 0.92f, 0.70f },     // tom medio
           { 0.85f, 0.09f, 0.50f, 0.38f, 0.92f, 0.70f },
           { 0.70f, 0.28f, 0.10f, 0.65f, 0.98f, 0.90f },
           { 0.92f, 0.33f, 0.30f, 0.22f, 0.95f, 0.80f } }},
        {{ { 0.80f, 0.05f, 0.36f, 0.42f, 0.92f, 0.80f },     // tom grave
           { 0.80f, 0.05f, 0.36f, 0.42f, 0.92f, 0.80f },
           { 0.70f, 0.19f, 0.08f, 0.70f, 0.98f, 0.90f },
           { 0.92f, 0.24f, 0.25f, 0.24f, 0.95f, 0.80f } }},
        {{ { 0.50f, 0.50f, 0.50f, 0.30f, 0.50f, 0.80f },     // charles
           { 0.50f, 0.50f, 0.50f, 0.30f, 0.50f, 0.80f },
           { 0.50f, 0.30f, 0.50f, 0.20f, 0.60f, 0.80f },
           { 0.50f, 0.80f, 0.50f, 0.50f, 0.30f, 0.80f } }},
        {{ { 0.65f, 0.40f, 0.50f, 0.65f, 0.50f, 0.80f },     // platillo
           { 0.65f, 0.40f, 0.50f, 0.65f, 0.50f, 0.80f },
           { 0.50f, 0.50f, 0.50f, 0.60f, 0.70f, 0.60f },
           { 0.30f, 0.20f, 0.60f, 0.90f, 0.60f, 0.90f } }},
    }};
    return table[(size_t) module][(size_t) memory];
}

inline double inParallel (double a, double b)
{
    return a * b / (a + b);
}

// Resistencia con que sale el cursor de un potenciómetro lineal de 100 k [V], de 0 a 25 k según su posición
inline double wiperOhms (double position)
{
    constexpr double potOhms = 100.0e3;
    return potOhms * position * (1.0 - position);
}

//==============================================================================
// Disparo: del golpe a los picos de las envolventes

static constexpr double supplyVolts = 15.0;

// Tensión en los mandos de la memoria elegida: «go high (+13v) when selected» (diagrama de bloques) [V]
static constexpr double memoryVolts = 13.0;

// Pico de las envolventes: la salida de un operacional a 15 V menos un diodo [E]
static constexpr double fullEnvelope = 13.0;

// Voltios de disparo de un módulo por su entrada de secuenciador: de 1 a 7 V, el margen útil del manual (p. 17), por
// una etapa de 47 k / 1 M [V]. force de 0 a 1; con 0 no hay golpe
inline double triggerFromSequencer (double force)
{
    constexpr double stageGain = 47.0e3 / 1.0e6;
    if (force <= 0.0)
        return 0.0;
    return (1.0 + 6.0 * std::min (force, 1.0)) * stageGain;
}

// Voltios de disparo por un pad y su mando sens (4,7 k, 10 k y 47 k) [V]. El margen del pad, de 10 a 150 mV, pone el
// volumen máximo del manual (75 mV) con sens a la mitad [E]
inline double triggerFromPad (double force, double sensitivity)
{
    if (force <= 0.0)
        return 0.0;
    const auto position = juce::jlimit (0.0, 1.0, sensitivity);
    const auto sourceOhms = 4.7e3 * position * (1.0 - position);
    const auto padVolts = 0.010 + 0.140 * std::min (force, 1.0);
    return padVolts * position * 47.0e3 / (10.0e3 + sourceOhms);
}

// Desde aquí la caja suena a rim shot. El manual solo dice «un golpe fuerte»: un 40 % por encima del volumen máximo [E]
static constexpr double rimTriggerVolts = 0.46;

struct EnvelopePeaks
{
    double high = 0.0;
    double low = 0.0;
    double click = 0.0;
};

// Rectas ajustadas a la simulación de los dos amplificadores de disparo (IC7A e IC8A), sus detectores de pico y el
// generador del clic con un pulso de 1 ms: error de 0,4 V como mucho (tools/trigger_circuit.py) [C]. El volumen máximo
// queda en 0,33 V de disparo, que son los 7 V y los 75 mV del manual
inline EnvelopePeaks peaksOf (double triggerVolts)
{
    const auto high = 168.8 * triggerVolts - 0.3;
    const auto low = std::max (35.0 * triggerVolts - 0.6, 42.3 * triggerVolts - 1.54);
    const auto click = 110.0 * triggerVolts - 0.3;
    return { juce::jlimit (0.0, fullEnvelope, high), juce::jlimit (0.0, fullEnvelope, low),
             juce::jlimit (0.0, fullEnvelope, click) };
}

//==============================================================================
// Las tres envolventes: alta (C4), baja (C3) y del clic (C7)
class Envelopes
{
public:
    void prepare (double sampleRate)
    {
        secondsPerSample = 1.0 / sampleRate;
        reset();
    }

    void reset()
    {
        high = {};
        low = {};
        clickVolts = 0.0;
        clickHoldLeft = 0.0;
        potVolts = 0.0;
    }

    // Resistencia por la que se vacían C3 y C4
    void setDecayOhms (double ohms) { decayOhms = ohms; }

    // Caída y espera del clic, en segundos
    void setClick (double newHold, double newDecay)
    {
        clickHold = newHold;
        clickFactor = std::exp (-secondsPerSample / newDecay);
    }

    // Un detector de pico no baja: un golpe flojo sobre uno fuerte que aún suena no lo corta
    void strike (const EnvelopePeaks& peaks)
    {
        high.chargeTo (peaks.high);
        low.chargeTo (peaks.low);
        if (peaks.click < clickVolts)
            return;
        clickVolts = peaks.click;
        clickHoldLeft = clickHold;
    }

    void advance()
    {
        discharge();
        // 25 mA de un operacional en 470 nF: de 0 a 13 V en 0,25 ms [E]
        constexpr double chargeVoltsPerSecond = 0.025 / capacitor;
        high.charge (chargeVoltsPerSecond * secondsPerSample);
        low.charge (chargeVoltsPerSecond * secondsPerSample);
        if (clickHoldLeft > 0.0)
            clickHoldLeft -= secondsPerSample;
        else
            clickVolts *= clickFactor;
    }

    double highVolts() const noexcept { return high.volts; }
    double lowVolts() const noexcept { return low.volts; }
    double click() const noexcept { return clickVolts; }
    bool isCharging() const noexcept { return high.isCharging || low.isCharging; }

private:
    struct PeakDetector
    {
        double volts = 0.0;
        double target = 0.0;
        bool isCharging = false;

        void chargeTo (double peak)
        {
            if (peak <= volts)
                return;
            target = isCharging ? std::max (target, peak) : peak;
            isCharging = true;
        }

        void charge (double step)
        {
            if (! isCharging)
                return;
            volts = std::min (volts + step, target);
            isCharging = volts < target;
        }
    };

    // C3 y C4 comparten el mando a través de dos diodos (D12 y D13): manda el que más tensión tiene, y cuando se
    // igualan se vacían juntos, a la mitad de velocidad. Por eso un golpe flojo dura distinto que uno fuerte
    void discharge()
    {
        const auto isHighAbove = high.volts >= low.volts;
        auto& upper = isHighAbove ? high.volts : low.volts;
        auto& lower = isHighAbove ? low.volts : high.volts;
        const auto lowerPart = std::exp ((lower - upper) / diodeSlope); // corriente de su diodo respecto al otro
        const auto sourceVolts = upper + diodeSlope * std::log1p (lowerPart);
        solvePotVolts (sourceVolts);

        const auto drop = potVolts / decayOhms / capacitor * secondsPerSample;
        const auto upperShare = 1.0 / (1.0 + lowerPart);
        upper = std::max (0.0, upper - drop * upperShare);
        lower = std::max (0.0, lower - drop * (1.0 - upperShare));
    }

    // Tensión tras los diodos: v + n·Vt·ln (v / (R·Is) + 1) = sourceVolts. Dos pasos de Newton desde la muestra
    // anterior
    void solvePotVolts (double sourceVolts)
    {
        constexpr double largestDrop = 0.6; // con 10 k y 13 V
        const auto leakVolts = decayOhms * diodeAmperes;
        potVolts = std::max (potVolts, std::max (0.0, sourceVolts - largestDrop));
        for (int step = 0; step < 2; ++step)
        {
            const auto error = potVolts + diodeSlope * std::log1p (potVolts / leakVolts) - sourceVolts;
            potVolts -= error / (1.0 + diodeSlope / (potVolts + leakVolts));
            potVolts = std::max (0.0, potVolts);
        }
    }

    static constexpr double capacitor = 470.0e-9;        // C3 y C4, en faradios [V]
    static constexpr double diodeSlope = 1.752 * 0.026;  // 1N4148: n·Vt, en voltios (modelo SPICE del fabricante) [V]
    static constexpr double diodeAmperes = 2.52e-9;      // y su corriente de saturación [V]

    double secondsPerSample = 1.0 / 48000.0;
    double decayOhms = 100.0e3;
    double potVolts = 0.0;
    PeakDetector high;
    PeakDetector low;
    double clickVolts = 0.0;
    double clickHold = 0.0;
    double clickHoldLeft = 0.0;
    double clickFactor = 1.0;
};

//==============================================================================
// Corriente de control de un VCA (CA3080), en amperios, según la tensión de su envolvente. Un transistor en base
// común con 100 k al emisor y 100 k a masa: E = R·I + 2·Vbe (I). Hacia 1 V se cierra: el sonido acaba del todo
class ControlCurrent
{
public:
    static double at (double volts)
    {
        const auto position = juce::jlimit (0.0, (double) numSteps, volts / voltsPerStep);
        const auto index = std::min ((int) position, numSteps - 1);
        const auto& values = table();
        const auto below = values[(size_t) index];
        const auto above = values[(size_t) index + 1];
        return below + (position - index) * (above - below);
    }

private:
    static constexpr int numSteps = 2048;
    static constexpr double voltsPerStep = 14.0 / numSteps;
    using Table = std::array<double, numSteps + 1>;

    // Se calcula la primera vez que se usa: desde Machine::prepare, fuera del hilo de audio
    static const Table& table()
    {
        static const Table values = []
        {
            Table filled {};
            for (int i = 0; i <= numSteps; ++i)
                filled[(size_t) i] = solve (i * voltsPerStep);
            return filled;
        }();
        return values;
    }

    // Newton sobre el logaritmo de la corriente. Parte de E / R, por encima de la solución: converge siempre
    static double solve (double volts)
    {
        constexpr double ohms = 100.0e3;           // R94 = R95 y R97 = R100 [V]
        constexpr double thermalVolts = 0.026;
        constexpr double referenceVbe = 0.65;      // BC212 a 2 mA, típico de la hoja de datos [V]
        constexpr double referenceAmperes = 2.0e-3;
        auto logarithm = std::log (std::max (volts, 0.1) / ohms);
        for (int step = 0; step < 60; ++step)
        {
            const auto amperes = std::exp (logarithm);
            const auto vbe = referenceVbe + thermalVolts * std::log (amperes / referenceAmperes);
            const auto error = ohms * amperes + 2.0 * vbe - volts;
            logarithm -= error / (ohms * amperes + 2.0 * thermalVolts);
        }
        return std::exp (logarithm);
    }
};

//==============================================================================
// Oscilador (IC17) y su gemelo de modulación (IC16): un integrador y un disparador de Schmitt que dan un triángulo

// Umbral del disparador: 14 V de un LM1458 por 68 k / 218 k [C]
static constexpr double triangleVolts = 14.0 * 68.0 / 218.0;

// Hz por voltio de control. El integrador (1 nF) baja por 150 k y sube por 68 k y 150 k, con la mitad de la tensión [C]
static constexpr double fallOhms = 2.0 * 150.0e3;
static constexpr double riseOhms = 2.0 / (1.0 / 68.0e3 - 1.0 / 150.0e3);
static constexpr double hertzPerVolt = 1.0 / (2.0 * triangleVolts * 1.0e-9 * (fallOhms + riseOhms));

// Sube más deprisa de lo que baja, porque 68 k no es la mitad de 150 k: da armónicos pares [C]
static constexpr double riseFraction = riseOhms / (fallOhms + riseOhms);

class TriangleOscillator
{
public:
    void reset() { phase = 0.0; }

    // Una muestra de -1 a 1. increment: ciclos por muestra
    double render (double increment)
    {
        phase += increment;
        if (phase >= 1.0)
            phase -= 1.0;
        const auto fromTrough = std::min (phase, 1.0 - phase);
        const auto fromPeak = std::abs (phase - riseFraction);
        return shape() + cornerRounding (fromTrough, increment) - cornerRounding (fromPeak, increment);
    }

private:
    double shape() const
    {
        if (phase < riseFraction)
            return 2.0 * phase / riseFraction - 1.0;
        return 1.0 - 2.0 * (phase - riseFraction) / (1.0 - riseFraction);
    }

    // Esquina de banda limitada (polyBLAMP de dos puntos): lo que redondea a menos de una muestra del vértice
    static double cornerRounding (double distance, double increment)
    {
        if (distance >= increment)
            return 0.0;
        constexpr double slopeChange = 2.0 / (riseFraction * (1.0 - riseFraction)); // por ciclo
        const auto closeness = 1.0 - distance / increment;
        return slopeChange * increment * closeness * closeness * closeness / 6.0;
    }

    double phase = 0.0;
};

// Suma de tensiones en la entrada del oscilador, que no está amortiguada: cada mando carga a los demás
struct PitchLaw
{
    double restHertz = 0.0;
    double hertzPerEnvelopeVolt = 0.0;
};

inline PitchLaw pitchLaw (double tone, double bend)
{
    constexpr double seriesOhms = 150.0e3; // R38-R41 y R45 [V]
    // R64 con R119, R65 (hacia media tensión) y los mandos de las otras tres memorias, que están a 0 V [C]
    constexpr double load = 1.0 / 136.0e3 + 0.5 / 150.0e3 + 3.0 / 160.0e3;
    const auto toneSiemens = 1.0 / (seriesOhms + wiperOhms (tone));
    const auto bendSiemens = 1.0 / (seriesOhms + wiperOhms (bend));
    const auto scale = hertzPerVolt / (toneSiemens + bendSiemens + load);
    return { memoryVolts * tone * toneSiemens * scale, bend * bendSiemens * scale };
}

// Rim shot (IC12B), solo en la caja: un golpe fuerte da un tirón al tono por un condensador de 100 nF. Primero lo
// hunde y al soltarse lo dispara. Duración y tamaño, estimados a partir del circuito [E]
class RimKick
{
public:
    void prepare (double sampleRate)
    {
        length = juce::roundToInt (0.003 * sampleRate);
        coupling.set (68.0, sampleRate); // 100 nF con los 23 k del nodo [C]
        reset();
    }

    void reset()
    {
        samplesLeft = 0;
        coupling.x1 = 0.0;
        coupling.y1 = 0.0;
    }

    void start() { samplesLeft = length; }

    // Desvío del tono, en Hz
    double render()
    {
        constexpr double kickVolts = 6.4;
        const auto isDown = samplesLeft > 0;
        if (isDown)
            --samplesLeft;
        return hertzPerVolt * coupling.process (isDown ? -kickVolts : 0.0);
    }

private:
    int length = 1;
    int samplesLeft = 0;
    OnePoleHp coupling;
};

//==============================================================================
// Ruido (TR6) por el filtro SSM2044: paso bajo de cuatro polos con algo de resonancia, la misma en todas las
// grabaciones
class FilteredNoise
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        // Misma densidad espectral a cualquier frecuencia de muestreo
        whiteLevel = noiseVolts * std::sqrt (3.0 * sampleRate / (2.0 * noiseBandwidth));
        setCutoff (1000.0);
        reset (1);
    }

    void reset (juce::uint64 newSeed)
    {
        seed = newSeed;
        position = 0;
        poles = {};
    }

    void setCutoff (double hertz)
    {
        const auto highest = std::min (18000.0, 0.45 * sampleRate);
        const auto limited = juce::jlimit (10.0, highest, hertz);
        const auto warped = std::tan (juce::MathConstants<double>::pi * limited / sampleRate);
        gain = warped / (1.0 + warped);
        const auto squared = gain * gain;
        loopGain = squared * squared;
    }

    // Voltios a la salida del filtro (IC14B), que recorta en la alimentación
    double render()
    {
        const auto white = whiteLevel * KoniRandom::unit (KoniRandom::key (seed, position));
        ++position;
        return juce::jlimit (-outputLimit, outputLimit, filter (white));
    }

private:
    // Cuatro polos iguales con realimentación resuelta sin retardo
    double filter (double input)
    {
        auto remembered = 0.0; // lo que saldrá por lo que ya guardan los polos
        for (const auto pole : poles)
            remembered = gain * remembered + (1.0 - gain) * pole;
        const auto output = (loopGain * input + remembered) / (1.0 + resonance * loopGain);

        auto signal = input - resonance * output;
        for (auto& pole : poles)
        {
            const auto change = gain * (signal - pole);
            signal = pole + change;
            pole = signal + change;
        }
        return signal;
    }

    static constexpr double resonance = 1.4;          // R27; oscila con 4 [M]
    static constexpr double noiseVolts = 3.0;         // eficaces con el filtro abierto (R71) [M]
    static constexpr double noiseBandwidth = 20000.0; // Hz en que se cuentan esos voltios
    static constexpr double outputLimit = 13.5;

    double sampleRate = 48000.0;
    double whiteLevel = 0.0;
    double gain = 0.0;     // de un polo
    double loopGain = 0.0; // de los cuatro
    juce::uint64 seed = 1;
    juce::uint64 position = 0;
    std::array<double, 4> poles {};
};

// Corte del filtro según la tensión del sumador IC14A: 1000:1 en 180 mV (hoja de datos del SSM2044) [V], tras un
// divisor de 100 k y 1 k [V]. Con 0 V, 3 kHz: así el mando a tope da los 16-22 kHz de las grabaciones [M]
static constexpr double filterCentreHertz = 3000.0;
static constexpr double filterVoltsPerFactorE = 0.02606 * 101.0;

inline double cutoffHertz (double controlVolts)
{
    const auto limited = juce::jlimit (-13.5, 13.5, controlVolts);
    return filterCentreHertz * std::exp (-limited / filterVoltsPerFactorE);
}

// La inversa: la tensión que da ese corte
inline double cutoffVolts (double hertz)
{
    return filterVoltsPerFactorE * std::log (filterCentreHertz / hertz);
}

// Voltios que un cursor aporta al sumador, con 150 k de entrada y 150 k de realimentación
inline double summerVolts (double potVolts, double position)
{
    constexpr double inputOhms = 150.0e3;
    return potVolts * position * inputOhms / (inputOhms + wiperOhms (position));
}

//==============================================================================
// EPROM de los módulos digitales: 4096 muestras de 8 bits, binario con el cero en 128, tal cual llegan al DAC0800
struct Roms
{
    static constexpr int chipSize = 4096;
    using Chip = std::array<juce::uint8, chipSize>;

    const Chip* chipOf (int module) const
    {
        if (module == hihat && hasHihat)
            return &hihatChip;
        if (module == cymbal && hasCymbal)
            return &cymbalChip;
        return nullptr;
    }

    // Lee la carpeta (no en el hilo de audio). nullptr si no hay ninguna; report: qué se encontró, para la interfaz.
    // Los volcados originales no están publicados, así que se reconocen por el nombre: hihat.* y cymbal.*
    static std::unique_ptr<Roms> load (const juce::File& folder, juce::String& report)
    {
        if (! folder.isDirectory())
        {
            report = "SDS-V ROM folder not found: " + folder.getFullPathName();
            return nullptr;
        }
        auto roms = std::make_unique<Roms>();
        for (const auto& file : folder.findChildFiles (juce::File::findFiles, false))
        {
            const auto name = file.getFileNameWithoutExtension();
            if (name.equalsIgnoreCase ("hihat") && ! roms->hasHihat)
                roms->hasHihat = readChip (file, roms->hihatChip);
            if (name.equalsIgnoreCase ("cymbal") && ! roms->hasCymbal)
                roms->hasCymbal = readChip (file, roms->cymbalChip);
        }
        roms->isReconstructed = folder.getChildFile ("RECONSTRUCTED.txt").existsAsFile();
        report = roms->describe (folder);
        if (! roms->hasHihat && ! roms->hasCymbal)
            return nullptr;
        return roms;
    }

    Chip hihatChip {};
    Chip cymbalChip {};
    bool hasHihat = false;
    bool hasCymbal = false;
    bool isReconstructed = false;

private:
    static bool readChip (const juce::File& file, Chip& chip)
    {
        juce::MemoryBlock block;
        if (file.getSize() != chipSize || ! file.loadFileAsData (block) || block.getSize() != (size_t) chipSize)
            return false;
        const auto* bytes = static_cast<const juce::uint8*> (block.getData());
        std::copy (bytes, bytes + chipSize, chip.begin());
        return true;
    }

    juce::String describe (const juce::File& folder) const
    {
        if (! hasHihat && ! hasCymbal)
            return "No SDS-V ROMs (hihat, cymbal: 4096 bytes each) in " + folder.getFullPathName();
        juce::String text = "SDS-V ROMs: hi-hat and cymbal";
        if (! hasHihat)
            text = "SDS-V ROMs: cymbal; missing hi-hat";
        if (! hasCymbal)
            text = "SDS-V ROMs: hi-hat; missing cymbal";
        if (isReconstructed)
            text << ". Reconstructed from recordings: approximate";
        return text;
    }
};

// Reloj de lectura, un 555 a 5 V con 56 k y 470 pF: carga hacia la tensión de control y descarga hacia 0 V. La cifra de
// 56 k se lee a medias en el plano; con 5,6 k saldrían 400 kHz [E]
inline double clockHertz (double controlVolts)
{
    constexpr double lowThreshold = 5.0 / 3.0;
    constexpr double highThreshold = 10.0 / 3.0;
    constexpr double timeConstant = 56.0e3 * 470.0e-12;
    if (controlVolts <= highThreshold + 0.01)
        return 0.0; // no llega al umbral: el reloj se para
    const auto charge = std::log ((controlVolts - lowThreshold) / (controlVolts - highThreshold));
    return 1.0 / (timeConstant * (charge + std::log (2.0)));
}

// Tensión que mueve ese reloj (IC17B), en reposo y por voltio de envolvente
struct ClockLaw
{
    double restVolts = 0.0;
    double voltsPerEnvelopeVolt = 0.0;

    double hertz (double envelopeVolts) const
    {
        return clockHertz (juce::jlimit (0.0, 13.5, restVolts + voltsPerEnvelopeVolt * envelopeVolts));
    }
};

inline ClockLaw clockLaw (double tone, double bend)
{
    constexpr double bendSiemens = 1.0 / 470.0e3;           // R315 [V]
    constexpr double groundSiemens = 1.0 / 47.0e3;          // R305 [V]
    constexpr double otherMemories = 3.0 / 30.0e3;          // sus mandos, a 0 V y a medio recorrido [E]
    constexpr double amplifierGain = 1.0 + 68.0e3 / 10.0e3; // R311 y R306 [V]
    const auto toneSiemens = 1.0 / (10.0e3 + wiperOhms (tone));
    const auto scale = amplifierGain / (toneSiemens + bendSiemens + groundSiemens + otherMemories);
    return { memoryVolts * tone * toneSiemens * scale, (2.0 * bend - 1.0) * bendSiemens * scale };
}

// Lectura de la EPROM: un contador que sube y baja sin parar, de 0 a 4095 y vuelta. El golpe no lo pone a cero: solo
// abre los VCA. Los escalones del DAC van sin aliasing; el retardo del BlepBuffer no se nota porque la lectura es
// libre
class MetalReader
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        steps.prepare (1);         // se lee de muestra en muestra
        steps.addDelta (0.0, 0.0); // el primer uso calcula su tabla: aquí, fuera del hilo de audio
        reset();
    }

    void reset()
    {
        steps.reset();
        address = 0;
        direction = 1;
        clockPhase = 0.0;
        heldVolts = 0.0;
    }

    // Una muestra, en voltios
    double render (const Roms::Chip& chip, double hertz)
    {
        if (hertz > 0.0)
            runClock (chip, hertz / sampleRate);
        float output = 0.0f;
        steps.read (1, &output);
        return output;
    }

private:
    // cycles: ciclos de reloj que caben en esta muestra, más de 0
    void runClock (const Roms::Chip& chip, double cycles)
    {
        auto cyclesLeft = cycles;
        auto cyclesToStep = 1.0 - clockPhase;
        while (cyclesLeft >= cyclesToStep)
        {
            cyclesLeft -= cyclesToStep;
            clockPhase = 0.0;
            cyclesToStep = 1.0;
            step (chip, 1.0 - cyclesLeft / cycles);
        }
        clockPhase += cyclesLeft;
    }

    // when: instante del paso dentro de la muestra, de 0 a 1
    void step (const Roms::Chip& chip, double when)
    {
        address += direction;
        if (address == Roms::chipSize - 1)
            direction = -1;
        if (address == 0)
            direction = 1;
        // DAC0800 con 15 V y 5,6 k de referencia y 1 k a la salida: 1,34 V a cada lado del centro [V]. Un condensador
        // quita la continua
        constexpr double halfScaleVolts = 0.5 * supplyVolts / 5.6;
        const auto volts = halfScaleVolts * ((int) chip[(size_t) address] - 128) / 128.0;
        steps.addDelta (juce::jlimit (0.0, 0.999999, when), volts - heldVolts);
        heldVolts = volts;
    }

    double sampleRate = 48000.0;
    int address = 0;
    int direction = 1;
    double clockPhase = 0.0; // de 0 a 1 entre dos pasos
    double heldVolts = 0.0;
    BlepBuffer steps;
};

//==============================================================================
// Un módulo del rack. Salida de -1 a 1: la corriente máxima del último VCA
class Voice
{
public:
    void prepare (int newModule, double newSampleRate)
    {
        moduleIndex = newModule;
        sampleRate = newSampleRate;
        controlInterval = juce::jmax (1, juce::roundToInt (controlSeconds * sampleRate));
        glide = 1.0 - std::exp (-1.0 / (glideSeconds * sampleRate));
        envelopes.prepare (sampleRate);
        noise.prepare (sampleRate);
        rim.prepare (sampleRate);
        metal.prepare (sampleRate);
        toneFilter.set (339.0, sampleRate); // 1 k y 0,47 uF [V]
        highPass.set (550.0, sampleRate);   // el paso alto de los módulos digitales, medido en un charles [M]
        fullCurrent = ControlCurrent::at (fullEnvelope);
        if (parts().isDigital)
            envelopes.setClick (0.0, bellSeconds);
        else
            envelopes.setClick (clickHoldSeconds, clickSeconds);
        setKnobs (knobs);
        reset (1);
    }

    void reset (juce::uint64 seed)
    {
        noise.reset (seed);
        oscillator.reset();
        modulator.reset();
        metal.reset();
        silence();
    }

    // Una vez por bloque
    void setKnobs (const Knobs& newKnobs)
    {
        knobs = newKnobs;
        const auto tone = clamped (knobs.tone);
        const auto bend = clamped (knobs.bend);
        pitch = pitchLaw (tone, bend);
        clock = clockLaw (tone, bend);
        updateDecay();
        updateBalance();
        if (! isSounding)
        {
            toneDrive = toneDriveTarget; // callado: sin deslizamiento
            noiseDrive = noiseDriveTarget;
        }
    }

    // Pedal del charles pisado: vacía las envolventes por un transistor (TR4) [V]
    void setPedal (bool shouldBeClosed)
    {
        isPedalClosed = shouldBeClosed;
        updateDecay();
    }

    void strike (double triggerVolts, bool isRimShot)
    {
        auto peaks = peaksOf (triggerVolts);
        if (parts().isDigital)
            peaks.click = 0.0; // esa vía es la de la campana
        envelopes.strike (peaks);
        if (isRimShot)
            rim.start();
        start();
    }

    // Campana del platillo: ningún plano la muestra. Se supone que es la EPROM por el VCA que en los tambores hace el
    // clic: cuadra con el pad de dos sensores y con el último mando, que solo baja el plato [E]
    void strikeBell (double triggerVolts)
    {
        auto peaks = peaksOf (triggerVolts);
        peaks.high = 0.0;
        envelopes.strike (peaks);
        start();
    }

    bool isActive() const noexcept { return isSounding; }

    // El LED «trigger» cuelga de la envolvente alta por 820 ohmios: luce desde 1,8 V, la tensión de un LED rojo
    bool isLit() const noexcept { return isSounding && envelopes.highVolts() > 1.8; }

    // Corta en seco
    void silence()
    {
        isSounding = false;
        envelopes.reset();
        rim.reset();
        toneFilter.x1 = 0.0;
        toneFilter.y1 = 0.0;
        highPass.x1 = 0.0;
        highPass.y1 = 0.0;
    }

    // chip: la EPROM de un módulo digital; nullptr si se ha retirado mientras sonaba
    double render (const Roms::Chip* chip)
    {
        const auto isDigital = parts().isDigital;
        if (isDigital && chip == nullptr)
            silence();
        if (! isSounding)
            return 0.0;

        envelopes.advance();
        const auto outputLevel = ControlCurrent::at (envelopes.lowVolts()) / fullCurrent;
        if (outputLevel < silentLevel && ! envelopes.isCharging())
        {
            silence();
            return 0.0;
        }

        updateCutoff();
        const auto tone = isDigital ? metal.render (*chip, clock.hertz (envelopes.lowVolts())) : renderTone();
        const auto noiseVolts = noise.render();
        const auto output = outputLevel * mix (tone, noiseVolts, isDigital ? tone : noiseVolts);
        return isDigital ? highPass.process (output) : output;
    }

private:
    const ModuleParts& parts() const { return partsOf (moduleIndex); }
    static double clamped (float position) { return juce::jlimit (0.0, 1.0, (double) position); }

    void start()
    {
        isSounding = true;
        samplesToControl = 0;
    }

    // Mando decay: 10 k fijos y 1 M [V]. Con el pedal pisado, 10 k en paralelo [E]
    void updateDecay()
    {
        constexpr double pedalOhms = 10.0e3;
        const auto ohms = 10.0e3 + 1.0e6 * clamped (knobs.decay);
        envelopes.setDecayOhms (isPedalClosed ? inParallel (ohms, pedalOhms) : ohms);
    }

    // Los dos mandos de balance, uno tras otro, y el divisor de 150 k y 2,2 k (con 33 k) que entra al primer VCA. Los
    // valores del divisor son los del clon [E]
    void updateBalance()
    {
        constexpr double potOhms = 100.0e3;
        constexpr double shuntOhms = 2062.5; // 2,2 k y 33 k en paralelo
        constexpr double inputOhms = 150.0e3 + shuntOhms;
        const auto balance = clamped (knobs.noiseTone);
        const auto level = clamped (knobs.clickDrum);
        const auto lowerOhms = inParallel (std::max (1.0, level * potOhms), inputOhms);
        const auto loadOhms = (1.0 - level) * potOhms + lowerOhms;
        const auto divider = lowerOhms / (loadOhms + wiperOhms (balance)) * shuntOhms / inputOhms;
        toneDriveTarget = balance * divider / amplifierVolts;
        noiseDriveTarget = (1.0 - balance) * divider / amplifierVolts;
    }

    // El corte sigue a la envolvente cada 0,1 ms: basta, porque su subida más rápida dura 0,25 ms
    void updateCutoff()
    {
        if (--samplesToControl > 0)
            return;
        samplesToControl = controlInterval;
        const auto position = clamped (knobs.noise);
        if (parts().isDigital)
        {
            // Mando de barrido: la envolvente o su inversa, a través de dos resistencias sin valor en el plano. Se
            // suponen de 150 k: medio voltio por voltio [E]
            const auto sweep = 0.5 * (2.0 * position - 1.0) * envelopes.lowVolts();
            noise.setCutoff (cutoffHertz (cutoffVolts (parts().restCutoff) - sweep));
            return;
        }
        constexpr double offsetVolts = supplyVolts * 150.0 / 270.0; // R118 a -15 V [V]
        const auto knobVolts = summerVolts (memoryVolts, position);
        const auto sweep = summerVolts (envelopes.lowVolts(), parts().sweepTrim);
        noise.setCutoff (cutoffHertz (offsetVolts - knobVolts - sweep));
    }

    double renderTone()
    {
        // Oscilador de modulación: 259 Hz calculados y 252-256 medidos. El plano lo da solo a la caja, pero el manual
        // dice «slightly modulated» en todos y las grabaciones lo confirman [M]
        constexpr double modulatorHertz = 259.0;
        const auto bendVolts = parts().bendsWithForce ? envelopes.lowVolts() : envelopes.highVolts();
        auto hertz = pitch.restHertz + pitch.hertzPerEnvelopeVolt * bendVolts;
        hertz += parts().wobbleHertz * modulator.render (modulatorHertz / sampleRate);
        if (moduleIndex == snare)
            hertz += rim.render();
        const auto tone = triangleVolts * oscillator.render (std::max (0.0, hertz) / sampleRate);
        return parts().hasToneFilter ? toneFilter.process (tone) : tone;
    }

    // Lo que entra al VCA de salida (IC10): la suma del VCA del cuerpo (IC9) y del VCA del clic o la campana (IC11).
    // Las tres entradas saturan como una tanh de 52 mV: de ahí el tono achatado del principio
    double mix (double tone, double noiseVolts, double stickSource)
    {
        // De la corriente de cada VCA a la entrada de IC10: 150 k con 470 k y 5,6 k; 100 k con 390 k y 5,6 k [V]
        constexpr double bodyGain = 114.0e3 * 5.6 / 475.6 / amplifierVolts;
        constexpr double stickGain = 1130.0 / amplifierVolts;
        constexpr double stickDrive = 5.6 / 275.6 / amplifierVolts; // R102 y R103 [V]
        constexpr double stickOhms = 150.0e3;                       // R101 [V]
        constexpr double junctionVolts = 0.6;

        toneDrive += glide * (toneDriveTarget - toneDrive);
        noiseDrive += glide * (noiseDriveTarget - noiseDrive);
        const auto body = std::tanh (toneDrive * tone + noiseDrive * noiseVolts)
                          * ControlCurrent::at (envelopes.highVolts());
        const auto stickAmperes = std::max (0.0, envelopes.click() - junctionVolts) / stickOhms;
        const auto stick = std::tanh (stickDrive * stickSource) * stickAmperes;

        // El clic entra con la polaridad contraria al cuerpo, como en el aparato
        return std::tanh (bodyGain * body - stickGain * stick);
    }

    static constexpr double amplifierVolts = 0.052; // dos veces 26 mV
    static constexpr double silentLevel = 1.0e-5;   // -100 dB
    static constexpr double controlSeconds = 0.0001;
    static constexpr double glideSeconds = 0.005;   // los mandos llegan una vez por bloque
    // Clic: el pad vibra unos milisegundos y C7 se vacía por 150 k. Las grabaciones dan 3,3 ms, que son 22 nF; la
    // lista del clon pone 220 nF, que durarían 33 ms [M]
    static constexpr double clickHoldSeconds = 0.003;
    static constexpr double clickSeconds = 150.0e3 * 22.0e-9;
    static constexpr double bellSeconds = 0.33; // [E]

    int moduleIndex = bass;
    double sampleRate = 48000.0;
    Knobs knobs;
    bool isSounding = false;
    bool isPedalClosed = false;
    int controlInterval = 5;
    int samplesToControl = 0;
    double fullCurrent = 1.0;
    double glide = 1.0;
    double toneDrive = 0.0;
    double toneDriveTarget = 0.0;
    double noiseDrive = 0.0;
    double noiseDriveTarget = 0.0;
    PitchLaw pitch;
    ClockLaw clock;
    Envelopes envelopes;
    TriangleOscillator oscillator;
    TriangleOscillator modulator;
    RimKick rim;
    FilteredNoise noise;
    MetalReader metal;
    OnePoleLp toneFilter;
    OnePoleHp highPass;
};

//==============================================================================
// Salidas del rack (manual de usuario, p. 15): la de mezcla es mono y es la única que obedece a los mandos vol; la
// estéreo lleva cada módulo a su sitio y a nivel fijo
enum class Output { mix, stereo };

struct Controls
{
    std::array<Knobs, numModules> knobs {}; // los de la memoria elegida en cada módulo
    std::array<float, numModules> sensitivity {};
    std::array<float, numModules> volume {};
    Output output = Output::mix;
};

struct StereoSample
{
    double left = 0.0;
    double right = 0.0;
};

// Por dónde entra el golpe. El mando sens solo afecta a los pads
enum class Input { sequencer, pad };

// Los siete módulos y el mezclador. Hilo de audio
class Machine
{
public:
    void prepare (double sampleRate)
    {
        for (int module = 0; module < numModules; ++module)
            voices[(size_t) module].prepare (module, sampleRate);
        glide = 1.0 - std::exp (-1.0 / (glideSeconds * sampleRate));
        reset (1);
    }

    // Calla y deja osciladores y ruido en un punto conocido: la misma semilla da la misma señal
    void reset (juce::uint64 seed)
    {
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i].reset (KoniRandom::key (seed, (juce::uint64) i));
        gains = targets;
    }

    // Lo mismo sin cortar lo que suena: los módulos que suenan siguen como estaban. Al arrancar o repetir el DAW
    void reseed (juce::uint64 seed)
    {
        for (size_t i = 0; i < voices.size(); ++i)
            if (! voices[i].isActive())
                voices[i].reset (KoniRandom::key (seed, (juce::uint64) i));
    }

    void silence()
    {
        for (auto& voice : voices)
            voice.silence();
    }

    // Una vez por bloque
    void setControls (const Controls& newControls)
    {
        controls = newControls;
        for (size_t i = 0; i < voices.size(); ++i)
        {
            voices[i].setKnobs (controls.knobs[i]);
            targets[i] = controls.output == Output::mix ? mixGain (i) : stereoGain (i);
            if (! voices[i].isActive())
                gains[i] = targets[i]; // callado: sin deslizamiento
        }
    }

    // force, de 0 a 1. En la caja, un pad golpeado fuerte y con sens alto da rim shot
    void strike (const Roms* roms, int module, double force, Input input)
    {
        if (! canStrike (roms, module, force))
            return;
        const auto volts = triggerVolts (module, force, input);
        voices[(size_t) module].strike (volts, module == snare && volts >= rimTriggerVolts);
    }

    // Golpe en el aro de la caja: el pulso más fuerte
    void strikeRim() { voices[snare].strike (rimTriggerVolts, true); }

    // Sensor de la campana del pad de platillo
    void strikeBell (const Roms* roms, double force, Input input)
    {
        if (canStrike (roms, cymbal, force))
            voices[cymbal].strikeBell (triggerVolts (cymbal, force, input));
    }

    // Posición del pedal del charles, sin sonido: para una nota de charles abierto o cerrado
    void setPedal (bool isClosed) { voices[hihat].setPedal (isClosed); }

    // Pisar el pedal corta el charles y lo hace sonar solo («chip», manual p. 10). Su fuerza no consta [E]
    void pressPedal (const Roms* roms)
    {
        constexpr double chipForce = 0.4;
        setPedal (true);
        strike (roms, hihat, chipForce, Input::sequencer);
    }

    void releasePedal() { setPedal (false); }

    bool isActive() const noexcept
    {
        for (const auto& voice : voices)
            if (voice.isActive())
                return true;
        return false;
    }

    // Luces «trigger» encendidas: un bit por módulo
    juce::uint32 litModules() const noexcept
    {
        juce::uint32 bits = 0;
        for (size_t i = 0; i < voices.size(); ++i)
            if (voices[i].isLit())
                bits |= 1u << i;
        return bits;
    }

    // Una muestra de la salida elegida
    StereoSample render (const Roms* roms)
    {
        StereoSample sum;
        renderParts (roms, [&sum] (size_t, StereoSample sample)
        {
            sum.left += sample.left;
            sum.right += sample.right;
        });
        return sum;
    }

    // Una muestra de cada módulo que suena por separado: add (módulo, muestra). Llevan su volumen y su sitio en el
    // estéreo: juntas suenan como la mezcla
    template <typename Add>
    void renderParts (const Roms* roms, Add&& add)
    {
        for (size_t i = 0; i < voices.size(); ++i)
        {
            if (! voices[i].isActive())
                continue;
            const auto* chip = roms != nullptr ? roms->chipOf ((int) i) : nullptr;
            const auto sample = voices[i].render (chip);
            gains[i].left += glide * (targets[i].left - gains[i].left);
            gains[i].right += glide * (targets[i].right - gains[i].right);
            add (i, StereoSample { gains[i].left * sample, gains[i].right * sample });
        }
    }

private:
    static bool canStrike (const Roms* roms, int module, double force)
    {
        if (! juce::isPositiveAndBelow (module, (int) numModules) || force <= 0.0)
            return false;
        if (! partsOf (module).isDigital)
            return true;
        return roms != nullptr && roms->chipOf (module) != nullptr; // sin su EPROM, el módulo calla
    }

    double triggerVolts (int module, double force, Input input) const
    {
        if (input == Input::pad)
            return triggerFromPad (force, controls.sensitivity[(size_t) module]);
        return triggerFromSequencer (force);
    }

    static double volumeSiemens (double position)
    {
        constexpr double seriesOhms = 33.0e3; // [V]
        return 1.0 / (seriesOhms + wiperOhms (position));
    }

    // Mezcla pasiva: siete potenciómetros de 100 k con 33 k hacia un bus sin carga [V]. Cada mando cambia un poco a los
    // demás. Todos a tope: ganancia 1 por módulo
    StereoSample mixGain (size_t module) const
    {
        auto total = 0.0;
        for (const auto volume : controls.volume)
            total += volumeSiemens (juce::jlimit (0.0, 1.0, (double) volume));
        const auto position = juce::jlimit (0.0, 1.0, (double) controls.volume[module]);
        const auto gain = (double) numModules * position * volumeSiemens (position) / total;
        return { gain, gain };
    }

    // En el centro, ganancia 1 a cada lado
    static StereoSample stereoGain (size_t module)
    {
        const auto panorama = partsOf ((int) module).panorama;
        return { 2.0 * (1.0 - panorama), 2.0 * panorama };
    }

    static constexpr double glideSeconds = 0.005;

    std::array<Voice, numModules> voices;
    std::array<StereoSample, numModules> gains {};
    std::array<StereoSample, numModules> targets {};
    Controls controls;
    double glide = 1.0;
};
} // namespace Sdsv
