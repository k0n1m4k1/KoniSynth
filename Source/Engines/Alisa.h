// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp. Solo necesita JUCE: lo demás lo incluye él.
#pragma once

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <vector>

#include "../Dsp/RandomClock.h"

//==============================================================================
// Alisa 1377 y Alisa 1387 (años ochenta): dos sintetizadores monofónicos soviéticos con el mismo nombre y circuitos
// distintos. Aquí está lo común: etapas analógicas, oscilador, filtro, reparto de notas y cambio de modelo. Lo propio
// de cada uno, en Alisa1377.h y Alisa1387.h.
//
// Los dos parten de un triángulo del que salen las demás ondas, con dobladores de frecuencia para las octavas, un
// filtro en escalera de dos polos y un par diferencial como amplificador. La «sierra» no lo es: una puerta deja pasar
// el triángulo invertido solo mientras sube, y queda media sierra con sobre todo armónicos pares, como dice el
// pasaporte.
//
// Fuentes: esquemas de los dos, pasaporte de la 1377 y grabaciones de ruskeys.net. El detalle, en
// User/Alisa/HARDWARE.md, y el modelo de referencia, en User/Alisa/tools/alisa_model.py. En los comentarios: [V]
// verificado en la fuente, [C] calculado, [M] medido en grabaciones, [E] estimado.
//
// Se calcula a 176,4 kHz o más y se diezma con filtros IIR: retardo de unos 0,06 ms a 44,1 kHz, sin latencia declarada.
namespace Alisa
{
enum class Model { alisa1377, alisa1387 };

// Mandos de los dos paneles. Perillas de 0 a 10, como en la escala impresa, salvo que se diga otra cosa
struct Controls
{
    Model model = Model::alisa1377;

    // Comunes
    float tune = 0.0f; // de -1 a 1
    float portamento = 0.0f;
    bool triangle = false;
    bool saw = true;
    bool pulse = false;
    float pulseWidth = 0.0f; // 1377: a 0, cuadrada. 1387: a 10, cuadrada
    float pulseModulation = 0.0f;
    float lfoRate = 0.0f;
    bool lfoIsSquare = false;
    float cutoff = 5.0f;
    float resonance = 0.0f;
    float filterVibrato = 0.0f;
    bool filterContourOn = false;
    float filterAttack = 0.0f;
    float filterDecay = 0.0f;
    float attack = 0.0f;
    float decay = 0.0f;
    float release = 0.0f;
    float level = 8.0f;
    bool outputOn = true;

    // Solo 1377
    bool lfoIsFast = false;
    bool lfoOn = false;
    bool octaveUp1 = false;
    bool octaveUp2 = true;
    bool harmonicsOn = false;
    float harmonics = 0.0f;
    float frequencyModulation = 0.0f;
    float filterSustain = 0.0f;
    float filterRelease = 0.0f;
    float sustain = 10.0f;

    // Solo 1387
    bool portamentoOn = false;
    bool sync = false;
    float interval = 0.0f;
    bool secondIsSquare = false;
    bool subharmonic = false;
    bool register32 = false;
    bool register16 = false;
    bool register8 = true;
    float firstLevel = 8.0f;
    float secondLevel = 0.0f;
    float noiseLevel = 0.0f;
    float tracking = 0.0f;
    float contourAmount = 0.0f; // de -10 a 10
    bool sustainOn = true;
    bool modulatesFilter = false;
    float modulationWheel = 0.0f; // rueda ГЛУБИНА

    // Añadidos de KoniSynth
    float drift = 3.0f;
    bool poly = false;
    int numVoices = 4;
};

//==============================================================================
// Leyes de componentes

static constexpr double thermalVolts = 0.02585;            // a 27 °C
static constexpr double pairVolts = 2.0 * thermalVolts;     // escala de la tanh de un par diferencial
static constexpr double octaveVolts = 0.017917759;          // thermalVolts · ln 2: una octava de un transistor
static constexpr double referenceHertz = 440.0;             // nota 69

inline double clampedKnob (float value)
{
    return juce::jlimit (0.0, 1.0, (double) value / 10.0);
}

// Potenciómetro de ley В: a medio recorrido, el 11 % de su valor. El plano da la letra [V]; la curva, típica [E]
inline double taper (double position)
{
    constexpr double curvature = 64.0;
    return (std::pow (curvature, position) - 1.0) / (curvature - 1.0);
}

// Resistencia con que sale el cursor, como fracción del valor del potenciómetro
inline double wiperShare (double position)
{
    return position * (1.0 - position);
}

// Parte del camino que recorre un RC en ese tiempo
inline double chargedPart (double seconds, double ohms, double farads)
{
    return 1.0 - std::exp (-seconds / (ohms * farads));
}

// Lo mismo, a partir de la frecuencia de corte y en una muestra
inline double onePolePart (double hertz, double sampleRate)
{
    return 1.0 - std::exp (-juce::MathConstants<double>::twoPi * hertz / sampleRate);
}

// tanh (x) / x por fracción continua: error menor que 2e-4 hasta 4 y, desde ahí, 1 / |x|
inline double tanhRatio (double value)
{
    const auto size = std::abs (value);
    if (size > 4.0)
        return 1.0 / size;
    const auto square = value * value;
    return 1.0 / (1.0 + square / (3.0 + square / (5.0 + square / (7.0 + square / 9.0))));
}

// Salida de un operacional: lineal hasta el 90 % y redondeada hasta su tope
inline double softRail (double volts, double rail)
{
    const auto knee = 0.9 * rail;
    const auto size = std::abs (volts);
    if (size <= knee)
        return volts;
    const auto rounding = 0.1 * rail;
    return std::copysign (knee + rounding * std::tanh ((size - knee) / rounding), volts);
}

// Raíz de una función creciente, por bisección. Solo para llenar tablas
template <typename Function>
double solveIncreasing (Function&& function, double target, double low, double high)
{
    for (int step = 0; step < 80; ++step)
    {
        const auto middle = 0.5 * (low + high);
        if (function (middle) < target)
            low = middle;
        else
            high = middle;
    }
    return 0.5 * (low + high);
}

// Función tabulada con interpolación lineal. Fuera de la tabla, el valor del extremo
class Curve
{
public:
    template <typename Function>
    Curve (Function&& function, double newLowest, double highest, int newSteps)
        : lowest (newLowest), scale (newSteps / (highest - newLowest)), steps (newSteps)
    {
        values.reserve ((size_t) steps + 1);
        for (int i = 0; i <= steps; ++i)
            values.push_back (function (lowest + i / scale));
    }

    double at (double position) const
    {
        const auto place = juce::jlimit (0.0, (double) steps, (position - lowest) * scale);
        const auto index = std::min ((int) place, steps - 1);
        const auto below = values[(size_t) index];
        const auto above = values[(size_t) index + 1];
        return below + (place - index) * (above - below);
    }

private:
    double lowest;
    double scale;
    int steps;
    std::vector<double> values;
};

// Corriente de cola de un par diferencial, en amperios, con 22 k al emisor: V = R·I + Vbe (I), con 0,6 V a 0,1 mA [E].
// Hacia 0,6 V se cierra: por eso las notas acaban de golpe, como en las grabaciones [M].
// Se calcula la primera vez que se usa: desde Machine::prepare, fuera del hilo de audio
static constexpr double tailReferenceOhms = 22.0e3;

inline const Curve& tailCurve()
{
    static const Curve curve ([] (double volts)
    {
        const auto voltsFor = [] (double logarithm)
        {
            return tailReferenceOhms * std::exp (logarithm) + 0.6 + thermalVolts * (logarithm - std::log (1.0e-4));
        };
        return std::exp (solveIncreasing (voltsFor, volts, -60.0, 0.0));
    }, -0.1, 13.0, 4096);
    return curve;
}

// La misma tabla vale para otra resistencia: desplaza la tensión y escala la corriente. Es exacto porque Vbe es un
// logaritmo
struct Tail
{
    double shiftVolts = 0.0;
    double scale = 1.0;

    static Tail with (double ohms)
    {
        return { thermalVolts * std::log (ohms / tailReferenceOhms), tailReferenceOhms / ohms };
    }

    double amperes (double volts) const { return scale * tailCurve().at (volts + shiftVolts); }
};

//==============================================================================
// Oscilador

// Escalones y esquinas de banda limitada, de dos puntos: retarda una muestra interna
class CornerSmoother
{
public:
    void reset()
    {
        held = 0.0;
        before = 0.0;
        after = 0.0;
    }

    // time: instante del suceso dentro de la muestra, de 0 a 1. slope: cambio de pendiente, por muestra
    void add (double time, double step, double slope)
    {
        const auto left = 1.0 - time;
        before += left * left * (0.5 * step + left * slope / 6.0);
        after += time * time * (time * slope / 6.0 - 0.5 * step);
    }

    double push (double value)
    {
        const auto output = held + before;
        held = value + after;
        before = 0.0;
        after = 0.0;
        return output;
    }

private:
    double held = 0.0;
    double before = 0.0;
    double after = 0.0;
};

// Función a trozos rectos de la posición del triángulo (de -1 a 1): lo que hacen los dobladores de frecuencia
struct BrokenLine
{
    static constexpr int maxPoints = 11;

    std::array<double, maxPoints> places {};
    std::array<double, maxPoints> values {};
    std::array<double, maxPoints> slopes {}; // del tramo que empieza en cada punto
    int numSegments = 0;

    void updateSlopes()
    {
        for (size_t i = 0; i < (size_t) numSegments; ++i)
            slopes[i] = (values[i + 1] - values[i]) / (places[i + 1] - places[i]);
    }

    double at (int segment, double position) const
    {
        const auto index = (size_t) segment;
        return values[index] + (position - places[index]) * slopes[index];
    }
};

// Peso de cada onda en la suma
struct WaveWeights
{
    double triangle = 0.0;
    double saw = 0.0;
    double pulse = 0.0;
    double subharmonic = 0.0;
};

// Vueltas del triángulo dentro de una muestra: las usa el sincronismo
struct Turns
{
    struct Turn
    {
        double time;
        int direction;
    };

    static constexpr int capacity = 8;
    std::array<Turn, capacity> items {};
    int count = 0;

    void add (double time, int direction)
    {
        if (count < capacity)
            items[(size_t) count++] = { time, direction };
    }
};

enum class Subharmonic
{
    followsPulse, // deja pasar un impulso de cada dos
    square        // salida directa del divisor
};

// Un triángulo con sus ondas derivadas. Cada suceso (vuelta, esquina de un doblador, cruce del comparador) se corrige
// en su instante exacto sobre la suma de ondas
class Oscillator
{
public:
    struct Output
    {
        double mix;
        double triangle;
    };

    explicit Oscillator (Subharmonic newKind) : kind (newKind) {}

    // startPhase, de 0 a 1: por dónde del ciclo empieza
    void reset (double startPhase, const BrokenLine& line)
    {
        const auto isRising = startPhase < 0.5;
        position = isRising ? 4.0 * startPhase - 1.0 : 3.0 - 4.0 * startPhase;
        direction = isRising ? 1 : -1;
        segment = 0;
        while (segment < line.numSegments - 1 && position >= line.places[(size_t) segment + 1])
            ++segment;
        gateIsOpen = direction * line.slopes[(size_t) segment] > 0.0;
        pulseIsHigh = false;
        dividerIsHigh = false;
        value = line.at (segment, position);
        mixSmoother.reset();
        triangleSmoother.reset();
        turns.count = 0;
    }

    // Una muestra. distance: lo que recorre el triángulo en ella, más de 0 (4 es un ciclo). forced: vueltas impuestas
    Output run (double distance, const BrokenLine& line, const WaveWeights& weights, double threshold,
                const Turns& forced)
    {
        turns.count = 0;
        auto nextForced = 0;
        auto time = 0.0;
        while (time < 1.0)
        {
            const auto limit = (double) direction;
            auto end = time + std::abs (limit - position) / distance;
            auto newDirection = -direction;
            if (nextForced < forced.count && forced.items[(size_t) nextForced].time <= end)
            {
                end = forced.items[(size_t) nextForced].time;
                newDirection = forced.items[(size_t) nextForced].direction;
                ++nextForced;
            }
            if (end >= 1.0)
            {
                travel (time, 1.0, distance, line, weights, threshold);
                break;
            }
            end = std::max (end, time);
            travel (time, end, distance, line, weights, threshold);
            time = end;
            if (newDirection != direction)
                turn (time, newDirection, distance, line, weights);
        }
        value = line.at (segment, position);
        return { mixSmoother.push (level (weights)), triangleSmoother.push (value) };
    }

    const Turns& lastTurns() const noexcept { return turns; }

private:
    static double sign (bool isHigh) { return isHigh ? 1.0 : -1.0; }

    double subharmonicLevel() const
    {
        if (kind == Subharmonic::square)
            return sign (dividerIsHigh);
        return dividerIsHigh ? sign (pulseIsHigh) : 1.0;
    }

    double level (const WaveWeights& weights) const
    {
        const auto total = weights.triangle * value + weights.pulse * sign (pulseIsHigh)
                           + weights.subharmonic * subharmonicLevel();
        return gateIsOpen ? total - weights.saw * value : total;
    }

    double slopeGain (const WaveWeights& weights) const
    {
        return gateIsOpen ? weights.triangle - weights.saw : weights.triangle;
    }

    void turn (double time, int newDirection, double distance, const BrokenLine& line, const WaveWeights& weights)
    {
        const auto slope = distance * line.slopes[(size_t) segment];
        bend (time, direction * slope, newDirection * slope, weights);
        direction = newDirection;
        turns.add (time, newDirection);
    }

    // Cambio de pendiente. La puerta de la sierra se abre mientras la onda sube
    void bend (double time, double oldSlope, double newSlope, const WaveWeights& weights)
    {
        const auto oldLevel = level (weights);
        const auto oldMixSlope = slopeGain (weights) * oldSlope;
        gateIsOpen = newSlope > 0.0;
        mixSmoother.add (time, level (weights) - oldLevel, slopeGain (weights) * newSlope - oldMixSlope);
        triangleSmoother.add (time, 0.0, newSlope - oldSlope);
    }

    // Recorrido sin vueltas, de un instante a otro
    void travel (double start, double end, double distance, const BrokenLine& line, const WaveWeights& weights,
                 double threshold)
    {
        const auto target = juce::jlimit (-1.0, 1.0, position + direction * distance * (end - start));
        auto time = start;
        while (true)
        {
            const auto edgeIndex = (size_t) (direction > 0 ? segment + 1 : segment);
            const auto edge = line.places[edgeIndex];
            const auto nextSegment = segment + direction;
            const auto isBeyond = direction > 0 ? target > edge : target < edge;
            const auto crossesEdge = isBeyond && nextSegment >= 0 && nextSegment < line.numSegments;
            const auto stop = crossesEdge ? edge : target;
            const auto stopTime = std::min (end, time + std::abs (stop - position) / distance);
            compare (time, stopTime, stop, line, weights, threshold);
            position = stop;
            time = stopTime;
            if (! crossesEdge)
                return;
            value = line.values[edgeIndex];
            const auto speed = direction * distance;
            bend (time, speed * line.slopes[(size_t) segment], speed * line.slopes[(size_t) nextSegment], weights);
            segment = nextSegment;
        }
    }

    // Comparador del impulso en un tramo recto. Cada subida mueve el divisor por dos
    void compare (double start, double end, double stop, const BrokenLine& line, const WaveWeights& weights,
                  double threshold)
    {
        const auto first = line.at (segment, position);
        const auto last = line.at (segment, stop);
        const auto isHigh = last > threshold;
        if (isHigh != pulseIsHigh)
        {
            const auto change = last - first;
            const auto part = change != 0.0 ? juce::jlimit (0.0, 1.0, (threshold - first) / change) : 0.0;
            value = first + part * change;
            const auto oldLevel = level (weights);
            pulseIsHigh = isHigh;
            if (isHigh)
                dividerIsHigh = ! dividerIsHigh;
            mixSmoother.add (start + part * (end - start), level (weights) - oldLevel, 0.0);
        }
        value = last;
    }

    Subharmonic kind;
    double position = -1.0;
    int direction = 1;
    int segment = 0;
    bool gateIsOpen = false;
    bool pulseIsHigh = false;
    bool dividerIsHigh = false;
    double value = 0.0;
    CornerSmoother mixSmoother;
    CornerSmoother triangleSmoother;
    Turns turns;
};

//==============================================================================
// Escalera de dos polos de los dos modelos, con la realimentación en la base del segundo tramo. En unidades de la tanh:
//   s1' = w (tanh u - tanh v),  s2' = w (tanh v - tanh s2),  v = s1 + k·s2
// Linealizada, s2 / u = w² / (s² + (2 - k) w s + w²): los graves no bajan al subir la resonancia, como en la figura 2
// del pasaporte [V], y oscila sola con k = 2. El amplificador que recoge s2 está dentro del lazo, con su polo, su paso
// alto y su saturación. Integración trapezoidal; cada tanh usa la pendiente de la cuerda de la muestra anterior
class Ladder
{
public:
    // newAmplifier: salida según la entrada, con ganancia 1 en señal pequeña
    void prepare (const Curve& newAmplifier, double amplifierHertz, double couplingHertz, double newSampleRate)
    {
        amplifier = &newAmplifier;
        sampleRate = newSampleRate;
        const auto warped = std::tan (juce::MathConstants<double>::pi * std::min (amplifierHertz, 0.4 * sampleRate)
                                      / sampleRate);
        followPart = warped / (1.0 + warped);
        couplingPart = onePolePart (couplingHertz, sampleRate);
        reset();
    }

    void reset()
    {
        firstState = 0.0;
        secondState = 0.0;
        amplifierState = 0.0;
        offset = 0.0;
        lastMiddle = 0.0;
        lastOutput = 0.0;
        lastAmplified = 0.0;
    }

    // En el aparato el filtro nunca se para. Aquí sí, entre notas: si estaría oscilando, arranca ya con esa amplitud
    void wake (double resonance, double amplitude)
    {
        if (resonance > 2.0)
            secondState = amplitude;
    }

    void setCutoff (double hertz)
    {
        const auto limited = juce::jlimit (5.0, std::min (60000.0, 0.4 * sampleRate), hertz);
        cutoffGain = std::tan (juce::MathConstants<double>::pi * limited / sampleRate);
    }

    double process (double drive, double resonance)
    {
        const auto isTiny = std::abs (lastAmplified) < 1.0e-6;
        const auto limiting = isTiny ? 1.0 : amplifier->at (lastAmplified) / lastAmplified;
        const auto loop = resonance * limiting;
        const auto feedback = loop * followPart;
        const auto pastFeedback = loop * ((1.0 - followPart) * amplifierState - offset);

        const auto middleGain = cutoffGain * tanhRatio (lastMiddle);
        const auto outputGain = cutoffGain * tanhRatio (lastOutput);
        const auto input = drive + residue;
        const auto source = cutoffGain * tanhRatio (input) * input + firstState;
        const auto share = middleGain / (1.0 + middleGain);

        const auto output = (share * (source + pastFeedback) + secondState) / (1.0 + outputGain - share * feedback);
        const auto fedBack = feedback * output + pastFeedback;
        const auto first = (source - middleGain * fedBack) / (1.0 + middleGain);
        lastMiddle = first + fedBack;
        lastOutput = output;
        firstState = 2.0 * first - firstState;
        secondState = 2.0 * output - secondState;
        return amplify (output);
    }

private:
    double amplify (double input)
    {
        const auto followed = followPart * input + (1.0 - followPart) * amplifierState;
        amplifierState = 2.0 * followed - amplifierState;
        lastAmplified = followed - offset;
        offset += couplingPart * lastAmplified;
        return amplifier->at (lastAmplified);
    }

    // El ruido del aparato: sin él, un filtro en silencio no empezaría a oscilar al subir la resonancia
    static constexpr double residue = 1.0e-7;

    const Curve* amplifier = nullptr;
    double sampleRate = 192000.0;
    double cutoffGain = 0.1;
    double followPart = 1.0;
    double couplingPart = 0.0;
    double firstState = 0.0;
    double secondState = 0.0;
    double amplifierState = 0.0;
    double offset = 0.0;
    double lastMiddle = 0.0;
    double lastOutput = 0.0;
    double lastAmplified = 0.0;
};

//==============================================================================
// Diezmado: filtros elípticos de media banda, dos ramas de pasa-todos. Coeficientes de tools/design_decimator.py
template <size_t numCoefficients>
class HalfBand
{
public:
    explicit HalfBand (const std::array<double, numCoefficients>& newCoefficients) : coefficients (newCoefficients) {}

    void reset()
    {
        inputs = {};
        outputs = {};
    }

    // Dos muestras de entrada, una de salida
    double process (double first, double second)
    {
        std::array<double, 2> branches { second, first };
        for (size_t i = 0; i < numCoefficients; ++i)
        {
            auto& signal = branches[i % 2];
            const auto result = inputs[i] + coefficients[i] * (signal - outputs[i]);
            inputs[i] = signal;
            outputs[i] = result;
            signal = result;
        }
        return 0.5 * (branches[0] + branches[1]);
    }

private:
    std::array<double, numCoefficients> coefficients;
    std::array<double, numCoefficients> inputs {};
    std::array<double, numCoefficients> outputs {};
};

// Paso hasta 20 kHz a 176,4 kHz; rechazo de 84 dB desde 68 kHz
class WideHalfBand : public HalfBand<3>
{
public:
    WideHalfBand() : HalfBand<3> ({ 0.064518497249715, 0.268888604504432, 0.670426654934551 }) {}
};

// Paso hasta 20 kHz a 88,2 kHz; rechazo de 90 dB desde 24,1 kHz
class NarrowHalfBand : public HalfBand<10>
{
public:
    NarrowHalfBand()
        : HalfBand<10> ({ 0.048244279159587, 0.175673540752347, 0.342361867559763, 0.509098625686125,
                          0.651991364375988, 0.763252843702491, 0.845216685094892, 0.904438109121601,
                          0.948260887556116, 0.983549415791792 })
    {
    }
};

static constexpr int maxOversampling = 16;
using FastSamples = std::array<double, (size_t) maxOversampling>;

class Decimator
{
public:
    void prepare (double sampleRate)
    {
        numStages = 0;
        while (sampleRate * (1 << numStages) < 170000.0 && numStages < maxStages)
            ++numStages;
        lastIsNarrow = sampleRate < 60000.0; // a 88,2 kHz o más, lo que se cuela queda por encima de 20 kHz
        reset();
    }

    void reset()
    {
        for (auto& stage : wideStages)
            stage.reset();
        narrowStage.reset();
    }

    int factor() const noexcept { return 1 << numStages; }

    // factor() muestras de entrada, una de salida
    double process (FastSamples& samples)
    {
        for (int stage = 0; stage < numStages; ++stage)
        {
            const auto numOutputs = (size_t) (factor() >> (stage + 1));
            const auto isNarrow = lastIsNarrow && stage == numStages - 1;
            for (size_t i = 0; i < numOutputs; ++i)
            {
                const auto first = samples[2 * i];
                const auto second = samples[2 * i + 1];
                samples[i] = isNarrow ? narrowStage.process (first, second)
                                      : wideStages[(size_t) stage].process (first, second);
            }
        }
        return samples[0];
    }

private:
    static constexpr int maxStages = 4;

    int numStages = 0;
    bool lastIsNarrow = false;
    std::array<WideHalfBand, (size_t) maxStages> wideStages;
    NarrowHalfBand narrowStage;
};

//==============================================================================
// Portamento de los dos modelos: un operacional con ganancia 45 (22 k y 1 M) carga 5 µF por el mando de 1 M. Satura con
// casi cualquier intervalo: desliza a velocidad casi constante y acaba en exponencial. Un diodo con 220 ohmios sube la
// tensión de carga hacia el agudo e iguala las dos direcciones [C]
class Portamento
{
public:
    explicit Portamento (double newRailVolts) : railVolts (newRailVolts) {}

    void reset() { hasStarted = false; }

    // Antes de cada nota: la primera no tiene de dónde venir
    void begin (double newVolts)
    {
        if (! hasStarted)
            volts = newVolts;
        hasStarted = true;
    }

    // Sin portamento: el condensador va con el teclado
    void follow (double newVolts) { volts = newVolts; }

    // Parte del camino en una muestra para esa posición del mando
    static double partFor (double knob, double seconds)
    {
        constexpr double sourceOhms = 1650.0; // 3,3 k y 3,3 k en paralelo
        return chargedPart (seconds, sourceOhms + 1.0e6 * taper (knob), 5.0e-6);
    }

    // En voltios de teclado; 0 es la tecla más grave. Sigue entre notas, aunque no suene nada
    double run (double targetVolts, double part)
    {
        constexpr double errorGain = 1.0e6 / 22.0e3;
        const auto drive = driveFor (volts) + errorGain * (targetVolts - volts);
        const auto charging = nodeFor (juce::jlimit (-railVolts, railVolts, drive));
        volts += part * (charging - volts);
        return volts;
    }

private:
    static constexpr double seriesSiemens = 1.0 / 3.3e3;
    static constexpr double bypassSiemens = 1.0 / 220.0;
    static constexpr double totalSiemens = 2.0 * seriesSiemens + bypassSiemens;
    static constexpr double diodeVolts = 0.6;

    static double nodeFor (double drive)
    {
        const auto half = 0.5 * drive;
        if (half <= diodeVolts)
            return half;
        return (drive * seriesSiemens + (drive - diodeVolts) * bypassSiemens) / totalSiemens;
    }

    // La inversa: la salida que mantiene esa tensión. El error estático lo absorbe la afinación del aparato [E]
    static double driveFor (double node)
    {
        if (node <= diodeVolts)
            return 2.0 * node;
        return (node * totalSiemens + diodeVolts * bypassSiemens) / (seriesSiemens + bypassSiemens);
    }

    double railVolts;
    double volts = 0.0;
    bool hasStarted = false;
};

//==============================================================================
// Modulador: el triángulo de un integrador o la salida de su comparador, suavizada por un condensador
struct LfoLaw
{
    double hertz = 1.0;
    double triangleVolts = 1.0;
    double squareVolts = 1.0;
    double squareSeconds = 0.0; // constante de tiempo de la cuadrada
    bool isSquare = false;
    bool lampIsOn = true;
};

class Lfo
{
public:
    void prepare (double sampleRate) { secondsPerSample = 1.0 / sampleRate; }

    void reset()
    {
        phase = 0.0;
        squareVolts = 0.0;
    }

    void setLaw (const LfoLaw& newLaw)
    {
        law = newLaw;
        squarePart = 1.0 - std::exp (-secondsPerSample / law.squareSeconds);
    }

    // Voltios
    double run()
    {
        phase += law.hertz * secondsPerSample;
        phase -= std::floor (phase);
        const auto target = isHigh() ? law.squareVolts : -law.squareVolts;
        squareVolts += squarePart * (target - squareVolts);
        if (law.isSquare)
            return squareVolts;
        return law.triangleVolts * (1.0 - 4.0 * std::abs (phase - 0.5));
    }

    // El piloto cuelga del comparador: luce medio ciclo sea cual sea la onda
    bool isLit() const noexcept { return law.lampIsOn && isHigh(); }

private:
    bool isHigh() const noexcept { return phase < 0.5; }

    LfoLaw law;
    double secondsPerSample = 1.0 / 48000.0;
    double squarePart = 1.0;
    double phase = 0.0;
    double squareVolts = 0.0;
};

// Deriva lenta del tono, en octavas. El pasaporte de la 1377 da 0,5 % en 4 horas como mucho (8,6 centésimas) [V]: con
// el mando a tope, dos desviaciones típicas. Que se mueva entre 0,02 y 0,3 Hz es una estimación [E]
class Drift
{
public:
    void reset (juce::uint64 seed)
    {
        noise.init (seed, 0.02, 5);
        refresh();
    }

    // Tras un silencio, el próximo valor se calcula de nuevo
    void refresh() { samplesLeft = 0; }

    // Una vez por muestra. depth, de 0 a 1
    double octaves (double seconds, double depth)
    {
        constexpr double typicalOctaves = 4.3 / 1200.0;
        if (samplesLeft == 0)
        {
            held = noise.at (seconds);
            samplesLeft = samplesPerValue;
        }
        --samplesLeft;
        return depth * typicalOctaves * held;
    }

private:
    // Menos de 1 ms: a 0,3 Hz, cada paso queda por debajo de 0,02 centésimas
    static constexpr int samplesPerValue = 32;

    KoniRandom::Pink noise;
    double held = 0.0;
    int samplesLeft = 0;
};

// Acerca cada ajuste a su valor nuevo: los mandos llegan una vez por bloque. Settings::members da los campos
template <typename Settings>
void glideTowards (Settings& current, const Settings& target, double part)
{
    for (const auto member : Settings::members())
        current.*member += part * (target.*member - current.*member);
}

// Duración de los tramos de un contorno, en segundos, para enseñarla: la subida hasta el pico y cada caída desde el
// pico hasta la tensión que cierra el amplificador
struct ContourTimes
{
    double attack = 0.0;
    double decay = 0.0;
    double release = 0.0;
};

static constexpr double closingVolts = 0.6; // la unión de la fuente de corriente: ver tailCurve

// Lo que tarda una exponencial en quedarse en esa parte de su recorrido. kept: lo que queda tras cada paso
inline double settlingSeconds (double kept, double partLeft, double stepSeconds)
{
    return stepSeconds * std::log (partLeft) / std::log (kept);
}

// Lo que una voz necesita en cada muestra además de los ajustes
struct Movement
{
    double lfoVolts = 0.0;
    double bendOctaves = 0.0;
    double driftDepth = 0.0;
};
} // namespace Alisa

#include "Alisa1377.h"
#include "Alisa1387.h"

namespace Alisa
{
//==============================================================================
// Teclas pulsadas, con su nota afinada
class HeldKeys
{
public:
    static constexpr int numKeys = 128;

    void press (int note, double tunedNote)
    {
        keys.set ((size_t) note);
        tunedNotes[(size_t) note] = tunedNote;
    }

    void release (int note) { keys.reset ((size_t) note); }
    void clear() { keys.reset(); }
    bool isHeld (int note) const { return keys.test ((size_t) note); }
    double tunedNote (int note) const { return tunedNotes[(size_t) note]; }

    // La que manda en un teclado monofónico; -1 si no hay ninguna
    int winner (bool lowestWins) const
    {
        for (int i = 0; i < numKeys; ++i)
        {
            const auto note = lowestWins ? i : numKeys - 1 - i;
            if (isHeld (note))
                return note;
        }
        return -1;
    }

private:
    std::bitset<(size_t) numKeys> keys;
    std::array<double, (size_t) numKeys> tunedNotes {};
};

//==============================================================================
// Las voces de un modelo con sus ajustes. Circuit es Circuit1377 o Circuit1387. En mono solo suena la primera
template <typename Circuit>
class Bank
{
public:
    static constexpr int maxVoices = 8;

    void prepare (double newSampleRate, int newOversampling)
    {
        sampleRate = newSampleRate;
        oversampling = newOversampling;
        glide = onePolePart (32.0, sampleRate); // 5 ms
        circuit.prepare();
        for (auto& slot : slots)
            slot.voice.prepare (sampleRate, oversampling);
        reset (1);
    }

    void reset (juce::uint64 seed)
    {
        for (size_t i = 0; i < slots.size(); ++i)
        {
            slots[i].voice.reset (KoniRandom::key (seed, (juce::uint64) i), circuit.line());
            slots[i].note = -1;
            slots[i].age = 0;
        }
        newestAge = 0;
    }

    void setControls (const Controls& controls)
    {
        target = Circuit::settingsFor (controls);
        perBlock = Circuit::perBlockFor (controls, sampleRate, sampleRate * oversampling);
    }

    // Sin deslizamiento: cuando no suena nada
    void snap()
    {
        settings = target;
        circuit.update (settings);
    }

    void releaseAll()
    {
        for (auto& slot : slots)
            release (slot);
    }

    void silence()
    {
        for (auto& slot : slots)
        {
            release (slot);
            slot.voice.silence();
        }
    }

    // Mono: una tecla nueva con otra pulsada cambia el tono sin volver a disparar los contornos, como en los aparatos
    void followKeys (const HeldKeys& keys)
    {
        const auto note = keys.winner (Circuit::lowestKeyWins);
        if (note < 0)
        {
            release (slots[0]);
            return;
        }
        slots[0].note = note;
        slots[0].voice.press (keys.tunedNote (note), target.resonance);
    }

    // Poly: la voz que ya tiene esa nota, una callada, la soltada más antigua o la más antigua
    void pressPoly (int note, double tunedNote, int numVoices)
    {
        auto& slot = slotFor (note, juce::jlimit (1, maxVoices, numVoices));
        release (slot); // así los contornos vuelven a atacar
        slot.note = note;
        slot.age = ++newestAge;
        slot.voice.press (tunedNote, target.resonance);
    }

    void releasePoly (int note)
    {
        for (auto& slot : slots)
            if (slot.note == note)
                release (slot);
    }

    bool isActive() const noexcept
    {
        for (const auto& slot : slots)
            if (slot.voice.isActive())
                return true;
        return false;
    }

    // Suma las voces en las muestras internas de una muestra de salida, en voltios
    void render (FastSamples& sums, const Movement& movement, double seconds)
    {
        glideTowards (settings, target, glide);
        circuit.update (settings);
        for (auto& slot : slots)
            slot.voice.render (sums, settings, perBlock, circuit.line(), movement, seconds);
    }

    double level() const noexcept { return settings.level; }

private:
    struct Slot
    {
        typename Circuit::Voice voice;
        int note = -1; // tecla pulsada que la ocupa
        juce::uint32 age = 0;
    };

    static void release (Slot& slot)
    {
        slot.note = -1;
        slot.voice.release();
    }

    Slot& slotFor (int note, int numVoices)
    {
        const auto begin = slots.begin();
        const auto end = begin + numVoices;
        const auto same = std::find_if (begin, end, [note] (const Slot& slot) { return slot.note == note; });
        if (same != end)
            return *same;
        const auto idle = std::find_if (begin, end, [] (const Slot& slot) { return ! slot.voice.isActive(); });
        if (idle != end)
            return *idle;
        return *std::min_element (begin, end, [] (const Slot& a, const Slot& b)
        {
            const auto aIsFree = a.note < 0;
            const auto bIsFree = b.note < 0;
            if (aIsFree != bIsFree)
                return aIsFree;
            return a.age < b.age;
        });
    }

    double sampleRate = 48000.0;
    int oversampling = 4;
    double glide = 1.0;
    Circuit circuit;
    typename Circuit::Settings settings;
    typename Circuit::Settings target;
    typename Circuit::PerBlock perBlock;
    std::array<Slot, (size_t) maxVoices> slots;
    juce::uint32 newestAge = 0;
};

//==============================================================================
// El instrumento entero: mono por defecto, un canal. Hilo de audio, salvo prepare
class Machine
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        decimator.prepare (sampleRate);
        first.prepare (sampleRate, decimator.factor());
        second.prepare (sampleRate, decimator.factor());
        lfo.prepare (sampleRate);
        bendGlide = onePolePart (32.0, sampleRate);
        fadeStep = 1.0 / (fadeSeconds * sampleRate);
        reset (1);
    }

    // Calla y deja osciladores, ruido y deriva en un punto conocido: la misma semilla da la misma señal
    void reset (juce::uint64 seed)
    {
        keys.clear();
        first.reset (KoniRandom::key (seed, 1377));
        second.reset (KoniRandom::key (seed, 1387));
        lfo.reset();
        decimator.reset();
        samplesRun = 0;
        tailLeft = 0;
        bendOctaves = targetBendOctaves;
        fade = 1.0;
        setup = wantedSetup;
        updateSettings();
        snapSettings();
    }

    // Una vez por bloque. Cambiar de modelo, de modo o de número de voces con algo sonando baja el volumen en 5 ms,
    // cambia y vuelve a disparar las teclas que siguen pulsadas
    void setControls (const Controls& newControls)
    {
        controls = newControls;
        const auto numVoices = controls.poly ? controls.numVoices : 1; // en mono, mover VOICES no cambia nada
        wantedSetup = { controls.model, controls.poly, numVoices };
        if (! isActive() && ! (wantedSetup == setup))
            applySetup();
        updateSettings();
        if (! isActive())
            snapSettings();
    }

    // tunedNote: la nota MIDI con la afinación del proyecto; note + 0.0 en temperamento igual
    void noteOn (int note, double tunedNote)
    {
        if (! juce::isPositiveAndBelow (note, HeldKeys::numKeys))
            return;
        keys.press (note, tunedNote);
        visitBank ([&] (auto& bank)
        {
            if (setup.poly)
                bank.pressPoly (note, tunedNote, setup.numVoices);
            else
                bank.followKeys (keys);
        });
        tailLeft = tailLength;
    }

    void noteOff (int note)
    {
        if (! juce::isPositiveAndBelow (note, HeldKeys::numKeys))
            return;
        keys.release (note);
        visitBank ([&] (auto& bank)
        {
            if (setup.poly)
                bank.releasePoly (note);
            else
                bank.followKeys (keys);
        });
    }

    void allNotesOff()
    {
        keys.clear();
        visitBank ([] (auto& bank) { bank.releaseAll(); });
    }

    // Corta en seco
    void silence()
    {
        keys.clear();
        visitBank ([] (auto& bank) { bank.silence(); });
        decimator.reset();
        tailLeft = 0;
    }

    // Los originales no tienen esta rueda
    void setPitchBend (double semitones)
    {
        targetBendOctaves = semitones / 12.0;
        if (! isActive())
            bendOctaves = targetBendOctaves;
    }

    bool isActive() const noexcept
    {
        return setup.model == Model::alisa1377 ? first.isActive() : second.isActive();
    }

    // Piloto del modulador
    bool isLfoLit() const noexcept { return lfo.isLit(); }

    // Una muestra
    double render()
    {
        Movement movement;
        movement.lfoVolts = lfo.run();
        bendOctaves += bendGlide * (targetBendOctaves - bendOctaves);
        movement.bendOctaves = bendOctaves;
        movement.driftDepth = clampedKnob (controls.drift);
        const auto seconds = (double) samplesRun / sampleRate;
        ++samplesRun;
        updateFade();

        if (isActive())
            tailLeft = tailLength;
        FastSamples sums {};
        auto level = 0.0;
        visitBank ([&] (auto& bank)
        {
            bank.render (sums, movement, seconds);
            level = bank.level();
        });
        if (tailLeft == 0)
            return 0.0;
        if (--tailLeft == 0)
            decimator.reset(); // ya no queda nada audible: desde aquí, cero exacto
        if (setup.poly)
            for (size_t i = 0; i < (size_t) decimator.factor(); ++i)
                sums[i] = polyBus (sums[i]);
        return outputScale * fade * level * decimator.process (sums);
    }

private:
    // Lo que no se puede cambiar con notas sonando
    struct Setup
    {
        Model model = Model::alisa1377;
        bool poly = false;
        int numVoices = 1;

        bool operator== (const Setup&) const = default;
    };

    template <typename Action>
    void visitBank (Action&& action)
    {
        if (setup.model == Model::alisa1377)
            action (first);
        else
            action (second);
    }

    void updateSettings()
    {
        // Mientras baja el volumen de un cambio pendiente, el modelo viejo también obedece a los mandos
        visitBank ([this] (auto& bank) { bank.setControls (controls); });
        const auto is1377 = setup.model == Model::alisa1377;
        lfo.setLaw (is1377 ? Circuit1377::lfoLaw (controls) : Circuit1387::lfoLaw (controls));
    }

    void snapSettings()
    {
        visitBank ([] (auto& bank) { bank.snap(); });
    }

    void updateFade()
    {
        if (wantedSetup == setup)
        {
            fade = std::min (1.0, fade + fadeStep);
            return;
        }
        fade -= fadeStep;
        if (fade > 0.0)
            return;
        fade = 0.0;
        applySetup();
        updateSettings();
        snapSettings();
        pressHeldKeys();
    }

    void applySetup()
    {
        visitBank ([] (auto& bank) { bank.silence(); });
        setup = wantedSetup;
    }

    void pressHeldKeys()
    {
        visitBank ([this] (auto& bank)
        {
            if (! setup.poly)
            {
                bank.followKeys (keys);
                return;
            }
            for (int note = 0; note < HeldKeys::numKeys; ++note)
                if (keys.isHeld (note))
                    bank.pressPoly (note, keys.tunedNote (note), setup.numVoices);
        });
    }

    // Bus de Poly [E]: lineal hasta lo máximo que puede dar una voz, y desde ahí redondea hacia el doble. Una nota
    // suelta suena igual que en mono
    double polyBus (double volts) const
    {
        const auto knee = setup.model == Model::alisa1377 ? Circuit1377::largestVolts : Circuit1387::largestVolts;
        const auto size = std::abs (volts);
        if (size <= knee)
            return volts;
        return std::copysign (knee + knee * std::tanh ((size - knee) / knee), volts);
    }

    static constexpr double outputScale = 0.5; // unidades de audio por voltio de salida
    static constexpr double fadeSeconds = 0.005;
    static constexpr int tailLength = 1024;    // muestras que se deja correr el diezmador tras la última voz

    double sampleRate = 48000.0;
    Controls controls;
    Setup setup;
    Setup wantedSetup;
    HeldKeys keys;
    Bank<Circuit1377> first;
    Bank<Circuit1387> second;
    Lfo lfo;
    Decimator decimator;
    juce::int64 samplesRun = 0;
    int tailLeft = 0;
    double bendGlide = 1.0;
    double bendOctaves = 0.0;
    double targetBendOctaves = 0.0;
    double fade = 1.0;
    double fadeStep = 1.0;
};
} // namespace Alisa
