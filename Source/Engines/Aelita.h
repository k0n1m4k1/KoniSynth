// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Motor 19. Se incluye desde KoniSynth.cpp tras Dsp/MinBlep.h. Solo necesita JUCE: lo demás lo incluye él.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <vector>

#include "../SimdUnison.h"
#include "../Dsp/OscillatorCore.h"
#include "../Dsp/MinBlep.h"
#include "../Dsp/OnePole.h"
#include "../Dsp/RandomClock.h"

//==============================================================================
// Аэлита (Aelita, fábrica RIP de Múrom, años 80): monofónico soviético con tres osciladores que tocan la misma nota.
//
// Cada oscilador es un generador LC seguido de divisores digitales. Las ondas salen de tres divisores por dos: la
// sierra es su suma ponderada (ocho escalones), el pulso estrecho es su «y» (1/8 del ciclo) y la cuadrada es el último.
// Pasan por una escalera de transistores de cuatro polos y un VCA, con una envolvente para cada uno.
//
// Fuentes: el pasaporte (manual de uso con esquemas), las cartas de sonido de fábrica y tres demos de ruskeys.net. El
// cálculo de cada cifra, con su hoja del esquema, está en User/Aelita/HARDWARE.md. En los comentarios: [V] leído en la
// fuente, [C] calculado con los componentes, [M] medido en las demos, [E] estimado.
//
// Los mandos usan la escala impresa en el panel, de 0 a 10 (los de afinación, de -5 a 5). En los verticales el 0 está
// arriba: CUTOFF en 0 es el sonido más brillante.
namespace Aelita
{
static constexpr size_t numOscillators = 3;
static constexpr int maxVoices = 8; // tope del modo Poly, que el aparato no tiene

enum class Footage { feet32, feet16, feet8, feet4, feet2 };
enum class Wave { square, pulse, saw };
enum class LfoWave { triangle, square, rampUp, rampDown };

struct OscillatorControls
{
    float tune = 0.0f; // de -5 (una cuarta abajo) a 5 (una quinta arriba)
    Footage footage = Footage::feet8;
    Wave wave = Wave::square;
    bool hasVibrato = false;
    float volume = 0.0f; // en UNISON, las tres voces juntas a 2', 4' u 8'
    bool isOn = false;
};

struct EnvelopeControls
{
    float attack = 0.0f;
    float decay = 0.0f; // la caída hasta LEVEL y la final
    float level = 10.0f;
};

// Todos los mandos. Por defecto, el ajuste inicial del pasaporte (5.15), con la voz 1 encendida para que suene
struct Controls
{
    float masterTune = 0.0f;
    std::array<OscillatorControls, numOscillators> oscillators {{ { .volume = 10.0f, .isOn = true }, {}, {} }};
    float volume16 = 0.0f; // solo actúa en UNISON
    bool isUnison = false;
    bool hasStrings = false;
    bool hasShortDecay = true;
    bool isModulated = false; // MOD 1*3

    float lfoRate = 0.0f;
    LfoWave lfoWave = LfoWave::triangle;
    float vibratoDepth = 0.0f;
    bool hasTremolo = false;
    float tremoloDepth = 0.0f;

    float cutoff = 0.0f; // 0, brillante; 10, el más suave
    float resonance = 0.0f;
    float envelopeDepth = 0.0f;
    bool keyboardControl1 = false;
    bool keyboardControl2 = false;
    EnvelopeControls timbre;
    EnvelopeControls volume;
    float pedal = 100.0f; // pedal de volumen, de 0 a 100 %

    // No están en el aparato
    bool isPoly = false;
    int numVoices = 4;   // de 2 a maxVoices
    float drift = 0.0f; // de 0 a 100 %
};

//==============================================================================
// Leyes de los mandos

static constexpr double thermalVolts = 0.02585;           // a 27 grados
static constexpr double pairVolts = 2.0 * thermalVolts;   // escala de la tanh de un par diferencial
static constexpr double ttlSwing = 3.2;                   // V entre los dos niveles de la serie К155: valor típico [E]

inline double inParallel (double a, double b)
{
    return a * b / (a + b);
}

// Conductancia del cursor de un potenciómetro de 10 k en serie con una resistencia. position, de 0 a 1
inline double wiperSiemens (double seriesOhms, double position)
{
    constexpr double potOhms = 10.0e3;
    return 1.0 / (seriesOhms + potOhms * position * (1.0 - position));
}

// Curva de los mandos de tiempo y del LFO. El esquema no la dice. Con curva lineal, el ataque 3 del clarinete de
// fábrica duraría 1,8 s: con la de audio son 0,2 s [E]
inline double timeTaper (double position)
{
    return (std::pow (81.0, juce::jlimit (0.0, 1.0, position)) - 1.0) / 80.0;
}

// Afinación: tensiones que se suman en el varicap de cada oscilador por resistencias de 100 k (TUNE) y 470 k (MASTER y
// vibrato) [V]. El recorrido de TUNE, que es dato del pasaporte, da los semitonos por voltio
static constexpr double tuningSiemens = 1.0 / 100.0e3 + 2.0 / 470.0e3;
static constexpr double semitonesPerVolt = 6.0 / (9.8 / 100.0e3 / tuningSiemens);
static constexpr double semitonesPerWeakVolt = semitonesPerVolt / 470.0e3 / tuningSiemens;

// La curva cuadrática reparte la octava como el pasaporte: siete semitonos arriba y cinco abajo [V]
inline double tuneSemitones (double dial)
{
    const auto position = juce::jlimit (-1.0, 1.0, dial / 5.0);
    return position * (6.0 + position);
}

// MASTER: 1,3 semitonos a cada lado [C]
inline double masterSemitones (double dial)
{
    return 10.0 * juce::jlimit (-1.0, 1.0, dial / 5.0) * semitonesPerWeakVolt;
}

// LFO: un disparador de Schmitt (120 k y 220 k) y un integrador (5 uF) [V]. El triángulo va de -2,6 a 2,6 V; la
// cuadrada es la salida del disparador, 1,8 veces mayor [C]
static constexpr double triangleVolts = 2.645;
static constexpr double squareOverTriangle = 220.0 / 120.0;

struct LfoTimes
{
    double rise = 1.0; // segundos
    double fall = 1.0;

    double period() const { return rise + fall; }
};

inline LfoTimes lfoTimes (double dial, LfoWave wave)
{
    constexpr double secondsPerOhm = 2.0 * 120.0 / 220.0 * 5.0e-6;
    constexpr double potOhms = 470.0e3;
    constexpr double shuntOhms = 4.7e3;
    constexpr double diodeOhms = 1.0e3; // en las rampas, un diodo puentea el mando: queda la salida de la puerta [E]

    const auto upper = potOhms * timeTaper (1.0 - dial / 10.0);
    const auto lower = potOhms - upper + 1.0;
    const auto slow = secondsPerOhm * (upper + inParallel (lower, shuntOhms));
    const auto fast = secondsPerOhm * diodeOhms;
    if (wave == LfoWave::rampUp)
        return { slow, fast };
    if (wave == LfoWave::rampDown)
        return { fast, slow };
    return { slow, slow };
}

// Hz: de 0,2 a 20 con triángulo y cuadrada; cerca del doble con las rampas [C]
inline double lfoHertz (double dial, LfoWave wave)
{
    return 1.0 / lfoTimes (dial, wave).period();
}

// k del lazo de la escalera. Autooscila con 4, y a eso solo llega el final del recorrido, como dice el pasaporte [C]
inline double resonanceGain (double dial)
{
    constexpr double amplifierGain = 58.0;  // V12-V16, por la corriente de su par
    constexpr double trimOhms = 964.0;      // R1 y la parte de R2 bajo su cursor [E]
    const auto feedbackOhms = 1220.0 + 47.0e3 * (1.0 - juce::jlimit (0.0, 1.0, dial / 10.0));
    const auto load = inParallel (470.0, feedbackOhms);
    return amplifierGain * load / (load + 1000.0) * trimOhms / feedbackOhms;
}

// Tensión de control del teclado: sale de un convertidor R-2R que lee el código de los divisores (hoja 17) [V]
struct KeyboardSource
{
    double volts = 0.0;
    double ohms = 0.0;
};

static constexpr int lowestNote = 29; // fa1 a 8', la primera de sus 44 teclas. La octava se deduce de las cartas [E]
static constexpr int numKeys = 44;

inline KeyboardSource keyboardSource (int note)
{
    constexpr int numBits = 11;
    constexpr double bitVolts = 3.5; // nivel alto de TTL [E]
    // Los tres bits altos van con otras resistencias para que cada octava sume casi lo mismo
    constexpr std::array<double, numBits> bitOhms {
        15.0e3, 15.0e3, 15.0e3, 15.0e3, 15.0e3, 15.0e3, 15.0e3, 15.0e3, 15.0e3, 27.0e3, 47.0e3 };

    const auto key = juce::jlimit (0, numKeys - 1, note - lowestNote);
    const auto octave = key / 12;
    const auto semitone = key % 12;
    const auto noteCode = juce::roundToInt (512.0 * (1.0 - std::exp2 (-semitone / 12.0)));

    KeyboardSource source { 0.0, 15.0e3 };
    for (int bit = 0; bit < numBits; ++bit)
    {
        if (bit > 0)
            source.ohms += 7.5e3;
        const auto isHigh = bit < 8 ? ((noteCode >> bit) & 1) != 0 : octave > bit - 8;
        const auto resistor = bitOhms[(size_t) bit];
        const auto siemens = 1.0 / source.ohms + 1.0 / resistor;
        const auto amperes = source.volts / source.ohms + (isHigh ? bitVolts / resistor : 0.0);
        source = { amperes / siemens, 1.0 / siemens };
    }
    source.ohms += 7.5e3;
    // R112: el plano parece decir 15 k, pero con ese valor ni los dos botones juntos mantendrían el timbre. Con 150 k
    // se cumple mejor el pasaporte: un botón casi lo mantiene (0,75 octavas por octava) y los dos lo agudizan [E]
    constexpr double groundOhms = 150.0e3;
    const auto divider = groundOhms / (source.ohms + groundOhms);
    return { source.volts * divider, source.ohms * divider };
}

// Mandos y botones del filtro
struct FilterSettings
{
    double cutoff = 0.0;
    double resonance = 0.0;
    double envelopeDepth = 0.0;
    double tremoloDepth = 0.0;
    int numKeyboardButtons = 0;
    bool hasTremolo = false;
};

// Corte en Hz. Las tensiones de control se suman por resistencias en un nudo cargado con 1,8 k, y un transistor hace la
// exponencial. envelopeVolts: salida de la envolvente de timbre; lfo: en unidades del triángulo
inline double cutoffHertz (const FilterSettings& settings, const KeyboardSource& keyboard, double envelopeVolts,
                           double lfo)
{
    constexpr double groundSiemens = 1.0 / 1.8e3;           // R13 [V]
    constexpr double supplyVolts = 10.0;
    constexpr double brightestHertz = 18.0e3;               // con CUTOFF en 0: el ajuste interno R50 [E]
    constexpr double highestHertz = 29.0e3;                 // R10 satura la fuente de corriente [C]
    constexpr double restVolts = supplyVolts / 220.0e3 / (groundSiemens + 1.0 / 220.0e3 + 1.0 / 47.0e3);

    const auto position = settings.cutoff / 10.0;
    const auto depth = settings.envelopeDepth / 10.0;
    const auto cutoffSiemens = wiperSiemens (220.0e3, position);
    const auto depthSiemens = wiperSiemens (47.0e3, depth);
    auto siemens = groundSiemens + cutoffSiemens + depthSiemens;
    auto amperes = supplyVolts * (1.0 - 2.0 * position) * cutoffSiemens + envelopeVolts * depth * depthSiemens;
    if (settings.numKeyboardButtons > 0)
    {
        const auto keyboardSiemens = 1.0 / (82.0e3 / settings.numKeyboardButtons + keyboard.ohms);
        siemens += keyboardSiemens;
        amperes += keyboard.volts * keyboardSiemens;
    }
    if (settings.hasTremolo)
    {
        const auto tremolo = settings.tremoloDepth / 10.0;
        const auto tremoloSiemens = wiperSiemens (82.0e3, tremolo);
        siemens += tremoloSiemens;
        amperes += triangleVolts * lfo * tremolo * tremoloSiemens;
    }
    const auto hertz = brightestHertz * std::exp ((amperes / siemens - restVolts) / thermalVolts);
    return juce::jlimit (5.0, highestHertz, hertz);
}

//==============================================================================
// Mezclador (hoja 6): tres potenciómetros de 47 k y uno de 10 k (16'), con 10 k cada uno hacia la entrada del filtro,
// de 470 ohmios [V]. Cada mando cambia un poco a los demás
static constexpr size_t numRows = 4; // 2', 4' y 8' (o voces 1, 2 y 3) y 16'
using RowGains = std::array<double, numRows>;

// Señal en la entrada del filtro, en unidades de pairVolts, por voltio de cada línea
inline RowGains mixerGains (const Controls& controls)
{
    constexpr double inputSiemens = 1.0 / 470.0;
    constexpr double seriesOhms = 10.0e3;
    RowGains gains {};
    auto total = inputSiemens;
    for (size_t row = 0; row < numRows; ++row)
    {
        const auto isRow16 = row == numRows - 1;
        const auto dial = isRow16 ? controls.volume16 : controls.oscillators[row].volume;
        const auto isOn = isRow16 || controls.oscillators[row].isOn;
        const auto potOhms = isRow16 ? 10.0e3 : 47.0e3;
        const auto sourceOhms = isRow16 ? 2500.0 : 1304.0; // las resistencias de las puertas, en paralelo [C]

        const auto lower = potOhms * juce::jlimit (0.0, 1.0, dial / 10.0);
        const auto upper = potOhms - lower + sourceOhms;
        const auto wiperOhms = isOn ? inParallel (lower, upper) : lower;
        const auto siemens = 1.0 / (seriesOhms + wiperOhms);
        total += siemens;
        gains[row] = isOn ? lower / (lower + upper) * siemens : 0.0;
    }
    for (auto& gain : gains)
        gain /= total * pairVolts;
    return gains;
}

// Tensión de cada onda en su línea, de la que cuelgan siete resistencias (hoja 14): 30 k, 15 k y cinco de 7,5 k [V]
static constexpr double lineSiemens = 1.0 / 30.0e3 + 1.0 / 15.0e3 + 5.0 / 7.5e3;
static constexpr double sawVolts = ttlSwing * 7.0 / 30.0e3 / lineSiemens;
static constexpr double squareVolts = ttlSwing / 7.5e3 / lineSiemens;
static constexpr double unison16Volts = ttlSwing / 3.0; // la línea de 16' solo lleva tres

//==============================================================================
// Divisores: un contador de siete bits por oscilador, que da una vuelta por ciclo de 32'. Cada onda mira tres bits
// seguidos; cuáles, depende de su registro
static constexpr int counterSteps = 128;
static constexpr double stepsPerCycle8 = 32.0; // pasos en un ciclo de 8'

// Nivel de 0 a 1. shift: el más bajo de sus tres bits, 0 a 2' y 4 a 32'
inline double waveLevel (Wave wave, int count, int shift)
{
    const auto step = (count >> shift) & 7;
    switch (wave)
    {
        case Wave::square: return step >= 4 ? 1.0 : 0.0;
        case Wave::pulse:  return step == 0 ? 0.0 : 1.0; // hacia abajo: lo invierte la puerta
        case Wave::saw:    return step / 7.0;
    }
    return 0.0;
}

inline double meanLevel (Wave wave)
{
    return wave == Wave::pulse ? 0.875 : 0.5;
}

// Una onda de un oscilador hacia una línea del mezclador
struct Part
{
    Wave wave = Wave::square;
    int shift = 2;
    size_t row = 0;
    double volts = 0.0;
};

struct PartList
{
    std::array<Part, numRows> parts {}; // en UNISON, cuatro octavas a la vez
    size_t count = 0;
};

// Qué ondas toca un oscilador. En UNISON no cuentan ni REGISTERS ni TIMBRE [V: 5.6.6]
inline PartList partsOf (const Controls& controls, size_t oscillator)
{
    PartList list;
    if (controls.isUnison)
    {
        for (size_t row = 0; row < numRows; ++row)
            list.parts[row] = { Wave::pulse, (int) row, row, row == numRows - 1 ? unison16Volts : squareVolts };
        list.count = numRows;
        return list;
    }
    const auto& own = controls.oscillators[oscillator];
    const auto shift = (int) Footage::feet2 - (int) own.footage;
    list.parts[0] = { own.wave, shift, oscillator, own.wave == Wave::saw ? sawVolts : squareVolts };
    list.count = 1;
    return list;
}

//==============================================================================
// Envolventes: un condensador de 10 uF para cada una (C20, volumen; C21, timbre) [V]

struct EnvelopeSettings
{
    double attack = 1.0; // fracción que avanza en una muestra
    double fall = 1.0;
    double rise = 1.0;
    double shortFall = 0.0;
    double peakVolts = 1.0;
    double levelVolts = 1.0;
};

// Segundos de la constante de tiempo de ATTACK y DECAY: de 1 ms a 4,7 s [C]
inline double envelopeSeconds (double dial)
{
    constexpr double capacitor = 10.0e-6;
    return (100.0 + 470.0e3 * timeTaper (dial / 10.0)) * capacitor;
}

class Envelope
{
public:
    static constexpr double restVolts = 0.6; // lo que deja el diodo de descarga [E]

    void reset()
    {
        volts = restVolts;
        isAttacking = false;
    }

    // Cada nota nueva ataca desde donde esté, también ligando [V: 5.6.11]
    void trigger() { isAttacking = true; }

    void advance (const EnvelopeSettings& settings, bool isHeld)
    {
        if (! isHeld)
        {
            isAttacking = false;
            volts += settings.fall * (restVolts - volts);
            volts += settings.shortFall * (restVolts - volts);
            return;
        }
        if (isAttacking)
        {
            // La carga apunta a la alimentación y se corta en el pico
            constexpr double attackTarget = 9.9;
            volts += settings.attack * (attackTarget - volts);
            isAttacking = volts < settings.peakVolts;
            return;
        }
        if (volts > settings.levelVolts)
        {
            volts += settings.fall * (settings.levelVolts - volts);
            return;
        }
        // Con LEVEL por encima del pico, la tensión sigue subiendo despacio, por R83 o R84
        constexpr double supplyVolts = 10.0;
        volts = std::min (settings.levelVolts, volts + settings.rise * (supplyVolts - volts));
    }

    double getVolts() const { return volts; }

private:
    double volts = restVolts;
    bool isAttacking = false;
};

// Los seguidores de salida restan una caída de diodo en la de timbre y dos en la de volumen
static constexpr double timbreDrop = 0.6;
static constexpr double volumeDrop = 1.2;
static constexpr double timbrePeak = 5.5; // V a la salida, según el divisor que corta el ataque [C]. El plano dice 6 V
static constexpr double volumePeak = 6.1;

// levelScale: voltios de LEVEL a tope
inline EnvelopeSettings envelopeSettings (const EnvelopeControls& controls, bool hasShortDecay, double peakVolts,
                                          double levelScale, double sampleRate)
{
    constexpr double capacitor = 10.0e-6;
    constexpr double pullUpOhms = 27.0e3;       // R83 y R84 [V]
    constexpr double shortSeconds = 1.6e3 * capacitor; // R46 y su diodo
    constexpr double transistorVolts = 0.65;
    constexpr double highestVolts = 8.6;        // tope del transistor de carga [E]

    const auto fractionIn = [sampleRate] (double seconds) { return 1.0 - std::exp (-1.0 / (seconds * sampleRate)); };
    const auto decaySeconds = envelopeSeconds (controls.decay);
    EnvelopeSettings settings;
    settings.attack = fractionIn (envelopeSeconds (controls.attack));
    settings.fall = fractionIn (decaySeconds);
    settings.rise = fractionIn (decaySeconds + pullUpOhms * capacitor);
    settings.shortFall = hasShortDecay ? fractionIn (shortSeconds) : 0.0;
    settings.peakVolts = peakVolts;
    const auto levelVolts = levelScale * juce::jlimit (0.0, 1.0, controls.level / 10.0) + transistorVolts;
    settings.levelVolts = std::min (levelVolts, highestVolts);
    return settings;
}

// Ganancia del VCA, 1 en el pico: la corriente de V19 crece en línea recta desde medio voltio, con el codo de su unión.
// Por debajo se cierra del todo, así que las notas acaban en silencio
inline double amplifierGain (double envelopeVolts)
{
    constexpr double openingVolts = 0.5;
    constexpr double fullVolts = volumePeak - openingVolts;
    const auto opening = (envelopeVolts - openingVolts) / thermalVolts;
    if (opening < -16.0)
        return 0.0; // menos de -150 dB
    if (opening > 40.0)
        return (envelopeVolts - openingVolts) / fullVolts;
    return std::log1p (std::exp (opening)) * thermalVolts / fullVolts;
}

//==============================================================================
// LFO de vibrato y trémolo, común a todas las voces. Corre siempre, sin esperar a la tecla
class Lfo
{
public:
    void reset() { phase = 0.0; }

    void advance (double seconds, const LfoTimes& times)
    {
        phase += seconds / times.period();
        phase -= std::floor (phase);
    }

    // En unidades del triángulo, que va de -1 a 1
    double value (LfoWave wave, const LfoTimes& times) const
    {
        const auto riseEnd = times.rise / times.period();
        const auto isRising = phase < riseEnd;
        if (wave == LfoWave::square)
            return isRising ? squareOverTriangle : -squareOverTriangle;
        if (isRising)
            return 2.0 * phase / riseEnd - 1.0;
        return 1.0 - 2.0 * (phase - riseEnd) / (1.0 - riseEnd);
    }

private:
    double phase = 0.0;
};

// STRINGS: un oscilador TTL y un divisor por tres dan dos escaleras a 120 grados que mueven las voces 2 y 3. La voz 1
// no lo lleva (R13 y R14, hoja 10): por eso el pasaporte aconseja añadirle VIBRATO 1 [V]
class StringsVibrato
{
public:
    void prepare (double tickSeconds)
    {
        constexpr double smoothSeconds = 5.0e3 * 5.0e-6;                              // R5 con R8, y C2
        constexpr double coupleSeconds = 0.1e-6 * (120.0e3 + 1.0 / tuningSiemens);    // C4 y R13
        seconds = tickSeconds;
        smoothing = 1.0 - std::exp (-tickSeconds / smoothSeconds);
        coupling = 1.0 - std::exp (-tickSeconds / coupleSeconds);
        reset();
    }

    void reset()
    {
        phase = 0.0;
        smoothed.fill (restStep);
        average.fill (restStep);
    }

    void advance (bool isOn)
    {
        // 6,5 Hz: el ajuste interno R2 la fija, y a esa velocidad salen los 2 V del oscilograma del plano [E]
        constexpr double hertz = 6.5;
        constexpr std::array<double, 6> stairs { 2.0, 3.0, 2.0, 1.0, 0.0, 1.0 };
        phase += seconds * hertz;
        phase -= std::floor (phase);
        const auto step = std::min ((size_t) (phase * 6.0), (size_t) 5);
        const std::array<double, 2> targets { stairs[step], stairs[(step + 4) % 6] };
        for (size_t i = 0; i < smoothed.size(); ++i)
        {
            const auto target = isOn ? targets[i] : restStep;
            smoothed[i] += smoothing * (target - smoothed[i]);
            average[i] += coupling * (smoothed[i] - average[i]);
        }
    }

    // Desvío de una voz, en semitonos: 0,2 de pico
    double semitones (size_t oscillator) const
    {
        constexpr double nodeOhms = 1.0 / tuningSiemens;
        constexpr double semitonesPerStep = ttlSwing / 3.0 * nodeOhms / (nodeOhms + 120.0e3) * semitonesPerVolt;
        if (oscillator == 0)
            return 0.0;
        return semitonesPerStep * (smoothed[oscillator - 1] - average[oscillator - 1]);
    }

private:
    static constexpr double restStep = 1.5;

    double seconds = 0.0001;
    double phase = 0.0;
    double smoothing = 1.0;
    double coupling = 1.0;
    std::array<double, 2> smoothed {};
    std::array<double, 2> average {};
};

//==============================================================================
// Pedal de volumen (hoja 15): dos fotorresistencias en divisor y una lámpara fija entre ellas. Al pisar, una cuña
// destapa la de serie y tapa la de masa [V]. La lámpara no cambia: la inercia es la de las fotorresistencias
class Pedal
{
public:
    void prepare (double sampleRate)
    {
        // Órdenes de magnitud del seleniuro de cadmio: responde antes a la luz que a la sombra [E]
        constexpr double lightSeconds = 0.010;
        constexpr double darkSeconds = 0.030;
        toLight = 1.0 - std::exp (-1.0 / (lightSeconds * sampleRate));
        toDark = 1.0 - std::exp (-1.0 / (darkSeconds * sampleRate));
        settle();
    }

    // De 0 a 1
    void setPosition (double position)
    {
        const auto limited = juce::jlimit (0.0, 1.0, position);
        seriesTarget = leak + (1.0 - leak) * limited;
        shuntTarget = leak + (1.0 - leak) * (1.0 - limited);
    }

    // Va directo a su posición, sin inercia
    void settle()
    {
        series = seriesTarget;
        shunt = shuntTarget;
    }

    // Ganancia: 1 exacto con el pedal a fondo y -60 dB suelto, el margen que anuncia la ficha del aparato [V]
    double advance()
    {
        approach (series, seriesTarget);
        approach (shunt, shuntTarget);
        if (juce::exactlyEqual (series, 1.0) && juce::exactlyEqual (shunt, leak))
            return 1.0;
        return (1.0 + leak) * series / (series + shunt);
    }

private:
    void approach (double& conductance, double target) const
    {
        const auto distance = target - conductance;
        if (std::abs (distance) < 1.0e-7)
        {
            conductance = target;
            return;
        }
        conductance += distance * (distance > 0.0 ? toLight : toDark);
    }

    static constexpr double leak = 0.001; // luz que pasa con la cuña cerrada

    double toLight = 1.0;
    double toDark = 1.0;
    double series = 1.0; // conductancias, 1 a plena luz
    double shunt = leak;
    double seriesTarget = 1.0;
    double shuntTarget = leak;
};

//==============================================================================
// Lo que comparten las voces. El primer grupo cambia una vez por bloque y el segundo, cada décima de milisegundo
struct Patch
{
    std::array<PartList, numOscillators> parts {};
    int modulatorBit = 4; // la modulación MOD 1*3 sale del último divisor de la voz 3: siempre es una cuadrada [V]
    bool isModulated = false;
    double driftSemitones = 0.0;
    EnvelopeSettings timbre;
    EnvelopeSettings volume;

    FilterSettings filter;
    RowGains rowGains {};
    double lfo = 0.0;
    std::array<double, numOscillators> semitones {};
    double seconds = 0.0; // reloj de la deriva
};

// Los tres osciladores, el filtro, el VCA y las dos envolventes. El aparato tiene uno; en Poly hay varios
class Voice
{
public:
    void prepare (double newSampleRate)
    {
        constexpr double nodeCapacitor = 4.7e-9; // C12 [V]
        const auto pi = juce::MathConstants<double>::pi;
        sampleRate = newSampleRate;
        const auto modulatorHertz = modulatedSiemens / (2.0 * pi * nodeCapacitor); // 981 Hz [C]
        modulatorCoefficient = 1.0 - std::exp (-2.0 * pi * modulatorHertz / sampleRate);
        filterCoupling.set (15.4, sampleRate);    // C7 y C8 con 47 k [V]
        amplifierCoupling.set (21.4, sampleRate); // C13 con R21 y R24 [V]
        reset (1);
    }

    void reset (juce::uint64 newSeed)
    {
        seed = newSeed;
        noisePosition = 0;
        counters = {};
        for (size_t i = 0; i < drift.size(); ++i)
            drift[i].init (KoniRandom::key (seed, (juce::uint64) i + 1), 0.05, 4);
        silence();
    }

    // Corta en seco
    void silence()
    {
        isHeld = false;
        isSounding = false;
        timbreEnvelope.reset();
        volumeEnvelope.reset();
        edges.reset();
        poles = {};
        modulator = 0.0;
        clear (filterCoupling);
        clear (amplifierCoupling);
    }

    // tuningRatio: desvío de la nota en la afinación del proyecto
    void start (int newNote, double tuningRatio)
    {
        note = newNote;
        noteHertz = 440.0 * std::exp2 ((note - 69) / 12.0) * tuningRatio;
        keyboard = keyboardSource (note);
        isHeld = true;
        isSounding = true;
        timbreEnvelope.trigger();
        volumeEnvelope.trigger();
    }

    void release() { isHeld = false; }

    bool isActive() const noexcept { return isSounding; }
    bool isKeyDown() const noexcept { return isHeld; }
    int getNote() const noexcept { return note; }
    double getCutoffHertz() const noexcept { return currentCutoff; }

    // De 0 a 1 en el pico; con LEVEL alto, algo más
    double timbreLevel() const { return levelOf (timbreEnvelope, timbrePeak + timbreDrop); }
    double volumeLevel() const { return levelOf (volumeEnvelope, volumePeak + volumeDrop); }

    // Cada décima de milisegundo
    void updateControls (const Patch& patch)
    {
        for (size_t i = 0; i < counters.size(); ++i)
        {
            auto semitones = patch.semitones[i];
            if (patch.driftSemitones > 0.0)
                semitones += patch.driftSemitones * drift[i].at (patch.seconds);
            const auto steps = stepsPerCycle8 * noteHertz * std::exp2 (semitones / 12.0) / sampleRate;
            stepsPerSample[i] = std::min (steps, highestSteps);
            updatePartGains (patch, i);
        }
        const auto envelopeVolts = std::max (0.0, timbreEnvelope.getVolts() - timbreDrop);
        currentCutoff = cutoffHertz (patch.filter, keyboard, envelopeVolts, patch.lfo);
        const auto limited = std::min (currentCutoff, 0.45 * sampleRate);
        const auto warped = std::tan (juce::MathConstants<double>::pi * limited / sampleRate);
        poleGain = warped / (1.0 + warped);
        feedback = resonanceGain (patch.filter.resonance);
    }

    double render (const Patch& patch)
    {
        timbreEnvelope.advance (patch.timbre, isHeld);
        volumeEnvelope.advance (patch.volume, isHeld);
        const auto gain = amplifierGain (volumeEnvelope.getVolts() - volumeDrop);
        if (! isHeld && gain < silentGain)
        {
            silence();
            return 0.0;
        }
        // Ruido de la entrada: sin él, el filtro no empezaría a autooscilar con las voces apagadas
        constexpr double noiseLevel = 2.0e-5;
        const auto noise = noiseLevel * KoniRandom::unit (KoniRandom::key (seed, noisePosition));
        ++noisePosition;

        const auto filtered = filter (renderOscillators (patch) + noise);
        const auto coupled = amplifierCoupling.process (filterCoupling.process (filtered));
        // El par del VCA también satura: 3 V de la escalera por 820 / 33820, contra 52 mV [C]
        constexpr double amplifierDrive = 1.4;
        return std::tanh (amplifierDrive * coupled) * gain;
    }

private:
    static constexpr double modulatedSiemens = tuningSiemens + 1.0 / 68.0e3; // con MOD 1*3, R15 se suma al nudo [V]

    template <typename Filter>
    static void clear (Filter& filterToClear)
    {
        filterToClear.x1 = 0.0;
        filterToClear.y1 = 0.0;
    }

    static double levelOf (const Envelope& envelope, double peakVolts)
    {
        return (envelope.getVolts() - Envelope::restVolts) / (peakVolts - Envelope::restVolts);
    }

    // Una onda cuya fundamental pasa de Nyquist no se puede representar: se apaga
    void updatePartGains (const Patch& patch, size_t oscillator)
    {
        const auto& list = patch.parts[oscillator];
        for (size_t i = 0; i < list.count; ++i)
        {
            const auto& part = list.parts[i];
            const auto cyclesPerSample = stepsPerSample[oscillator] / (double) (8 << part.shift);
            partGains[oscillator][i] = patch.rowGains[part.row] * part.volts * nyquistGain (cyclesPerSample);
        }
    }

    double renderOscillators (const Patch& patch)
    {
        auto sum = 0.0;
        // La voz 3, primero: modula a la 1
        for (size_t i = counters.size(); i-- > 0;)
        {
            auto steps = stepsPerSample[i];
            if (i == 0 && patch.isModulated)
            {
                // 1,4 semitonos entre los dos niveles de la cuadrada [C]
                constexpr double depth = ttlSwing / 68.0e3 / modulatedSiemens * semitonesPerVolt;
                steps *= std::exp2 (depth * modulator / 12.0);
            }
            sum += advanceCounter (patch, i, steps);
        }
        float corrected = 0.0f;
        float unusedRight = 0.0f; // la cola de MinBlep es estéreo
        edges.pop (corrected, unusedRight);
        return sum + corrected;
    }

    // Avanza un contador una muestra y devuelve sus ondas. Cada flanco deja su corrección de banda limitada
    double advanceCounter (const Patch& patch, size_t oscillator, double steps)
    {
        const auto isModulator = oscillator == numOscillators - 1 && patch.isModulated;
        const auto start = counters[oscillator];
        const auto end = start + steps;
        const auto bitOf = [&patch] (int count) { return (count >> patch.modulatorBit) & 1; };
        auto count = (int) start;
        auto position = start;
        auto highSteps = 0.0; // pasos que la cuadrada moduladora ha estado arriba
        for (auto boundary = count + 1.0; boundary <= end; boundary += 1.0)
        {
            highSteps += (boundary - position) * bitOf (count);
            const auto next = (count + 1) % counterSteps;
            addEdges (patch, oscillator, count, next, (boundary - start) / steps);
            count = next;
            position = boundary;
        }
        highSteps += (end - position) * bitOf (count);
        counters[oscillator] = end >= counterSteps ? end - counterSteps : end;
        if (isModulator)
            modulator += modulatorCoefficient * (highSteps / steps - 0.5 - modulator);
        return levelsOf (patch, oscillator, count);
    }

    // when: instante del flanco dentro de la muestra, de 0 a 1
    void addEdges (const Patch& patch, size_t oscillator, int count, int next, double when)
    {
        const auto& list = patch.parts[oscillator];
        for (size_t i = 0; i < list.count; ++i)
        {
            const auto& part = list.parts[i];
            const auto jump = waveLevel (part.wave, next, part.shift) - waveLevel (part.wave, count, part.shift);
            const auto delta = (float) (jump * partGains[oscillator][i]);
            if (std::abs (delta) > 0.0f)
                edges.add (when, delta, 0.0f);
        }
    }

    double levelsOf (const Patch& patch, size_t oscillator, int count) const
    {
        const auto& list = patch.parts[oscillator];
        auto sum = 0.0;
        for (size_t i = 0; i < list.count; ++i)
        {
            const auto& part = list.parts[i];
            sum += partGains[oscillator][i] * (waveLevel (part.wave, count, part.shift) - meanLevel (part.wave));
        }
        return sum;
    }

    // Escalera de transistores: cuatro polos iguales, realimentación sin retardo y la tanh en el par de entrada
    double filter (double input)
    {
        auto remembered = 0.0; // lo que saldrá por lo que ya guardan los polos
        for (const auto pole : poles)
            remembered = poleGain * remembered + (1.0 - poleGain) * pole;
        const auto squared = poleGain * poleGain;
        const auto loopGain = squared * squared;
        const auto output = (loopGain * input + remembered) / (1.0 + feedback * loopGain);

        auto signal = std::tanh (input - feedback * output);
        for (auto& pole : poles)
        {
            const auto change = poleGain * (signal - pole);
            signal = pole + change;
            pole = signal + change;
        }
        return signal;
    }

    static constexpr double silentGain = 1.0e-5;  // -100 dB
    static constexpr double highestSteps = 64.0;  // por muestra: medio contador. Muy por encima de lo audible

    double sampleRate = 48000.0;
    juce::uint64 seed = 1;
    juce::uint64 noisePosition = 0;
    int note = lowestNote;
    double noteHertz = 440.0;
    bool isHeld = false;
    bool isSounding = false;
    KeyboardSource keyboard;

    std::array<double, numOscillators> counters {}; // de 0 a counterSteps
    std::array<double, numOscillators> stepsPerSample {};
    std::array<std::array<double, numRows>, numOscillators> partGains {};
    std::array<KoniRandom::Pink, numOscillators> drift;
    MinBlep::Ring edges { MinBlep::table1x() };
    double modulator = 0.0;
    double modulatorCoefficient = 1.0;

    double currentCutoff = 0.0;
    double poleGain = 0.5;
    double feedback = 0.0;
    std::array<double, 4> poles {};
    OnePoleHp filterCoupling;
    OnePoleHp amplifierCoupling;
    Envelope timbreEnvelope;
    Envelope volumeEnvelope;
};

//==============================================================================
// Teclas pulsadas. El codificador da prioridad a la más aguda: cada octava apaga a las que tiene debajo (V66-V71, hoja
// 14) [V]. Dentro de una octava se supone lo mismo [E]
class HeldKeys
{
public:
    void clear() { isDown.fill (false); }

    void press (int note, double tuningRatio)
    {
        isDown[(size_t) note] = true;
        ratios[(size_t) note] = tuningRatio;
    }

    void release (int note) { isDown[(size_t) note] = false; }

    // -1 si no hay ninguna
    int highest() const
    {
        for (auto note = (int) isDown.size() - 1; note >= 0; --note)
            if (isDown[(size_t) note])
                return note;
        return -1;
    }

    double ratioOf (int note) const { return ratios[(size_t) note]; }

private:
    std::array<bool, 128> isDown {};
    std::array<double, 128> ratios {};
};

// Para que el panel dibuje: se escriben al final de cada render y se leen desde cualquier hilo, sin bloqueo
struct Monitor
{
    std::atomic<float> timbreEnvelope { 0.0f }; // de 0 a 1 en el pico; con LEVEL alto llega a 1,5
    std::atomic<float> volumeEnvelope { 0.0f };
    std::atomic<float> lfo { 0.0f };            // de -1 a 1; la cuadrada, 1,8
    std::atomic<float> cutoffHertz { 0.0f };
    std::atomic<int> note { -1 };               // la que suena, o -1
};

//==============================================================================
// El instrumento. Hilo de audio, salvo prepare y las lecturas de monitor
class Engine
{
public:
    // Reserva y calcula todo. No añade latencia
    void prepare (double newSampleRate)
    {
        constexpr double controlSeconds = 0.0001;
        constexpr double glideSeconds = 0.005; // los mandos llegan una vez por bloque
        sampleRate = newSampleRate;
        controlInterval = std::max (1, juce::roundToInt (controlSeconds * sampleRate));
        tickSeconds = controlInterval / sampleRate;
        glide = 1.0 - std::exp (-tickSeconds / glideSeconds);
        strings.prepare (tickSeconds);
        pedal.prepare (sampleRate);
        for (auto& voice : voices)
            voice.prepare (sampleRate);
        setControls (controls);
        reset (1);
    }

    // Calla y deja osciladores, LFO y deriva en un punto conocido: la misma semilla da la misma señal
    void reset (juce::uint64 seed)
    {
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i].reset (KoniRandom::key (seed, (juce::uint64) i));
        keys.clear();
        lfo.reset();
        strings.reset();
        pedal.settle();
        settleGlides();
        elapsedTicks = 0;
        samplesToTick = 0;
        latestVoice = 0;
    }

    // Una vez por bloque
    void setControls (const Controls& newControls)
    {
        const auto wasPoly = controls.isPoly;
        controls = newControls;
        controls.numVoices = juce::jlimit (2, maxVoices, controls.numVoices);
        if (wasPoly != controls.isPoly)
            releaseAll();
        releaseSpareVoices();

        for (size_t i = 0; i < patch.parts.size(); ++i)
            patch.parts[i] = partsOf (controls, i);
        const auto shift3 = (int) Footage::feet2 - (int) controls.oscillators[2].footage;
        patch.modulatorBit = controls.isUnison ? 6 : shift3 + 2;
        patch.isModulated = controls.isModulated;
        constexpr double fullDrift = 0.06; // semitonos eficaces [E: el aparato no da cifra]
        patch.driftSemitones = fullDrift * juce::jlimit (0.0, 1.0, controls.drift / 100.0);

        constexpr double timbreLevelVolts = 9.6;  // LEVEL a tope: 10 V por R88 y R89 [C]
        constexpr double volumeLevelVolts = 10.0;
        patch.timbre = envelopeSettings (controls.timbre, controls.hasShortDecay, timbrePeak + timbreDrop,
                                         timbreLevelVolts, sampleRate);
        patch.volume = envelopeSettings (controls.volume, controls.hasShortDecay, volumePeak + volumeDrop,
                                         volumeLevelVolts, sampleRate);
        lfoShape = lfoTimes (controls.lfoRate, controls.lfoWave);
        pedal.setPosition (controls.pedal / 100.0);
        updateTargets();
        if (! isActive())
            settleGlides();
    }

    // Rueda de tono y afinación fina global, en semitonos. El aparato no tiene rueda
    void setPitchOffset (double semitones) { pitchOffset = semitones; }

    // tuningRatio: desvío de la nota en la afinación del proyecto. La velocidad no cuenta: el teclado no la mide
    void noteOn (int note, double tuningRatio = 1.0)
    {
        if (! juce::isPositiveAndBelow (note, 128))
            return;
        if (controls.isPoly)
        {
            latestVoice = chooseVoice (note);
            ages[latestVoice] = ++newestAge;
            voices[latestVoice].start (note, tuningRatio);
            samplesToTick = 0;
            return;
        }
        keys.press (note, tuningRatio);
        if (keys.highest() == note)
            playHighest();
    }

    void noteOff (int note)
    {
        if (! juce::isPositiveAndBelow (note, 128))
            return;
        if (controls.isPoly)
        {
            for (auto& voice : voices)
                if (voice.isKeyDown() && voice.getNote() == note)
                    voice.release();
            return;
        }
        const auto wasPlaying = keys.highest() == note;
        keys.release (note);
        if (wasPlaying)
            playHighest();
    }

    // Suelta todas las teclas: las notas acaban con su caída
    void releaseAll()
    {
        keys.clear();
        for (auto& voice : voices)
            voice.release();
    }

    // Corta en seco
    void silence()
    {
        keys.clear();
        for (auto& voice : voices)
            voice.silence();
    }

    bool isActive() const noexcept
    {
        return std::any_of (voices.begin(), voices.end(), [] (const Voice& voice) { return voice.isActive(); });
    }

    // Escribe la señal, en mono. Una nota con los mandos por defecto llega a 0,3
    void render (float* output, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            if (--samplesToTick <= 0)
            {
                samplesToTick = controlInterval;
                tick();
            }
            auto sum = 0.0;
            for (auto& voice : voices)
                if (voice.isActive())
                    sum += voice.render (patch);
            if (controls.isPoly)
                sum = polyBus (sum);
            output[i] = (float) (sum * pedal.advance());
        }
        updateMonitor();
    }

    Monitor monitor;

private:
    // Mandos comunes y modulación, cada décima de milisegundo. El LFO y STRINGS corren también en silencio
    void tick()
    {
        glideTo (patch.filter.cutoff, filterTarget.cutoff);
        glideTo (patch.filter.resonance, filterTarget.resonance);
        glideTo (patch.filter.envelopeDepth, filterTarget.envelopeDepth);
        glideTo (patch.filter.tremoloDepth, filterTarget.tremoloDepth);
        for (size_t i = 0; i < patch.rowGains.size(); ++i)
            glideTo (patch.rowGains[i], rowTargets[i]);

        lfo.advance (tickSeconds, lfoShape);
        strings.advance (controls.hasStrings);
        patch.lfo = lfo.value (controls.lfoWave, lfoShape);
        updateSemitones();
        ++elapsedTicks;
        patch.seconds = (double) elapsedTicks * tickSeconds;
        for (auto& voice : voices)
            if (voice.isActive())
                voice.updateControls (patch);
    }

    void updateSemitones()
    {
        const auto common = pitchOffset + masterSemitones (controls.masterTune);
        const auto depth = juce::jlimit (0.0, 1.0, controls.vibratoDepth / 10.0);
        const auto vibrato = triangleVolts * semitonesPerWeakVolt * depth * patch.lfo; // 0,34 st con el triángulo [C]
        for (size_t i = 0; i < patch.semitones.size(); ++i)
        {
            const auto& own = controls.oscillators[i];
            patch.semitones[i] = common + tuneSemitones (own.tune) + strings.semitones (i);
            if (own.hasVibrato)
                patch.semitones[i] += vibrato;
        }
    }

    void updateTargets()
    {
        const auto dial = [] (float value) { return juce::jlimit (0.0, 10.0, (double) value); };
        filterTarget.cutoff = dial (controls.cutoff);
        filterTarget.resonance = dial (controls.resonance);
        filterTarget.envelopeDepth = dial (controls.envelopeDepth);
        filterTarget.tremoloDepth = dial (controls.tremoloDepth);
        filterTarget.numKeyboardButtons = (controls.keyboardControl1 ? 1 : 0) + (controls.keyboardControl2 ? 1 : 0);
        filterTarget.hasTremolo = controls.hasTremolo;
        patch.filter.numKeyboardButtons = filterTarget.numKeyboardButtons;
        patch.filter.hasTremolo = filterTarget.hasTremolo;
        rowTargets = mixerGains (controls);
    }

    void glideTo (double& value, double target) const { value += glide * (target - value); }

    void settleGlides()
    {
        patch.filter = filterTarget;
        patch.rowGains = rowTargets;
    }

    // Mono: suena la tecla más aguda, y al cambiar de tecla vuelve a atacar. Sin teclas, cae
    void playHighest()
    {
        const auto note = keys.highest();
        if (note < 0)
        {
            voices[0].release();
            return;
        }
        latestVoice = 0;
        voices[0].start (note, keys.ratioOf (note));
        samplesToTick = 0; // el tono y el corte de la nota, desde su primera muestra. Adelanta el LFO < 0,1 ms
    }

    // Poly: la voz que ya toca esa tecla; si no, una libre; si no, la soltada más antigua y, en último caso, la más
    // antigua
    size_t chooseVoice (int note) const
    {
        const auto count = (size_t) controls.numVoices;
        for (size_t i = 0; i < count; ++i)
            if (voices[i].isKeyDown() && voices[i].getNote() == note)
                return i;
        for (size_t i = 0; i < count; ++i)
            if (! voices[i].isActive())
                return i;
        size_t oldest = 0;
        for (size_t i = 1; i < count; ++i)
        {
            const auto isReleased = ! voices[i].isKeyDown();
            const auto isOldestReleased = ! voices[oldest].isKeyDown();
            if (isReleased != isOldestReleased ? isReleased : ages[i] < ages[oldest])
                oldest = i;
        }
        return oldest;
    }

    // Al bajar VOICES, las que sobran acaban su nota
    void releaseSpareVoices()
    {
        const auto count = controls.isPoly ? (size_t) controls.numVoices : (size_t) 1;
        for (auto i = count; i < voices.size(); ++i)
            voices[i].release();
    }

    // Bus de Poly, como en los demás motores: lineal hasta dos veces el pico de una nota y, por encima, una rodilla
    // hacia cuatro [E]
    static double polyBus (double sum)
    {
        constexpr double notePeak = 0.3;
        constexpr double knee = 2.0 * notePeak;
        const auto size = std::abs (sum);
        if (size <= knee)
            return sum;
        return std::copysign (knee + knee * std::tanh ((size - knee) / knee), sum);
    }

    void updateMonitor()
    {
        const auto& voice = voices[latestVoice];
        monitor.timbreEnvelope.store ((float) voice.timbreLevel(), std::memory_order_relaxed);
        monitor.volumeEnvelope.store ((float) voice.volumeLevel(), std::memory_order_relaxed);
        monitor.lfo.store ((float) patch.lfo, std::memory_order_relaxed);
        monitor.cutoffHertz.store ((float) voice.getCutoffHertz(), std::memory_order_relaxed);
        monitor.note.store (voice.isActive() ? voice.getNote() : -1, std::memory_order_relaxed);
    }

    double sampleRate = 48000.0;
    int controlInterval = 5;
    int samplesToTick = 0;
    double tickSeconds = 0.0001;
    double glide = 1.0;
    juce::int64 elapsedTicks = 0;

    Controls controls;
    Patch patch;
    FilterSettings filterTarget;
    RowGains rowTargets {};
    LfoTimes lfoShape;
    double pitchOffset = 0.0;

    std::array<Voice, maxVoices> voices;
    std::array<juce::uint64, maxVoices> ages {};
    juce::uint64 newestAge = 0;
    size_t latestVoice = 0;
    HeldKeys keys;
    Lfo lfo;
    StringsVibrato strings;
    Pedal pedal;
};

//==============================================================================
// Cartas de sonido de fábrica (anexo 11 del pasaporte) [V], para los presets. Las cartas solo dan cifra a parte de los
// mandos y dejan el resto a gusto del músico: son estimados [E] LFO RATE, las profundidades de vibrato y trémolo y los
// volúmenes sin cifra (su marca coincide con la del 10 de la carta 11)
struct FactoryCard
{
    const char* name;
    Controls controls;
};

inline OscillatorControls sounding (Footage footage, Wave wave, bool hasVibrato = false, float volume = 10.0f)
{
    return { .footage = footage, .wave = wave, .hasVibrato = hasVibrato, .volume = volume, .isOn = true };
}

static constexpr int numFactoryCards = 15;

inline std::array<FactoryCard, numFactoryCards> factoryCards()
{
    constexpr auto feet16 = Footage::feet16;
    constexpr auto feet8 = Footage::feet8;
    constexpr auto feet4 = Footage::feet4;
    constexpr auto feet2 = Footage::feet2;
    constexpr auto squareWave = Wave::square;
    constexpr auto pulseWave = Wave::pulse;
    constexpr auto sawWave = Wave::saw;
    constexpr float rate = 7.5f;    // 5,6 Hz
    constexpr float vibrato = 2.0f; // 7 cents

    // La carta 1 deja VIBRATO 1 a gusto del músico
    const Controls clarinet {
        .oscillators = {{ sounding (feet4, squareWave), {}, {} }}, .hasShortDecay = false, .lfoRate = rate,
        .vibratoDepth = vibrato, .cutoff = 9.0f, .resonance = 5.0f, .envelopeDepth = 3.0f, .keyboardControl1 = true,
        .timbre = { 2.0f, 3.0f, 6.0f }, .volume = { 3.0f, 1.0f, 6.0f } };
    const Controls horn {
        .oscillators = {{ sounding (feet2, pulseWave, true), {}, {} }}, .hasShortDecay = false, .lfoRate = rate,
        .vibratoDepth = vibrato, .cutoff = 6.0f, .resonance = 5.0f, .envelopeDepth = 3.0f,
        .timbre = { 0.0f, 3.0f, 5.0f }, .volume = { 1.0f, 1.0f, 6.0f } };
    const Controls bassoon {
        .oscillators = {{ sounding (feet8, pulseWave, true), {}, {} }}, .hasShortDecay = false, .lfoRate = rate,
        .vibratoDepth = vibrato, .cutoff = 6.0f, .resonance = 3.0f, .envelopeDepth = 3.0f, .keyboardControl1 = true,
        .timbre = { 1.0f, 0.0f, 0.0f }, .volume = { 1.0f, 1.0f, 8.0f } };
    const Controls trumpet {
        .oscillators = {{ sounding (feet4, sawWave, true), {}, {} }}, .hasShortDecay = false, .lfoRate = rate,
        .vibratoDepth = vibrato, .cutoff = 9.5f, .resonance = 3.0f, .envelopeDepth = 5.0f, .keyboardControl1 = true,
        .keyboardControl2 = true, .timbre = { 4.0f, 3.0f, 7.0f }, .volume = { 1.0f, 1.0f, 7.0f } };
    // La carta 5 marca la envolvente de volumen sin cifras, a la altura de las de la carta 4
    const Controls trombone {
        .oscillators = {{ sounding (feet4, sawWave, true), {}, {} }}, .hasShortDecay = false, .lfoRate = rate,
        .vibratoDepth = vibrato, .cutoff = 8.0f, .envelopeDepth = 2.0f, .keyboardControl1 = true,
        .timbre = { 2.0f, 3.0f, 7.0f }, .volume = { 1.0f, 1.0f, 7.0f } };
    const Controls bowedBass {
        .oscillators = {{ sounding (feet16, sawWave, true, 6.0f), sounding (feet16, sawWave, false, 2.0f), {} }},
        .hasShortDecay = false, .lfoRate = rate, .vibratoDepth = vibrato, .cutoff = 8.0f, .envelopeDepth = 2.0f,
        .keyboardControl1 = true, .timbre = { 3.0f, 3.0f, 5.0f }, .volume = { 1.0f, 1.0f, 6.0f } };
    const Controls pluckedBass {
        .oscillators = {{ sounding (feet16, sawWave, true), {}, {} }}, .hasShortDecay = false, .lfoRate = rate,
        .vibratoDepth = vibrato, .cutoff = 8.0f, .keyboardControl1 = true, .timbre = { 0.0f, 0.0f, 0.0f },
        .volume = { 2.0f, 2.0f, 1.0f } };
    const Controls guitar {
        .oscillators = {{ sounding (feet16, sawWave, true, 5.0f), sounding (feet16, squareWave, false, 6.0f), {} }},
        .hasShortDecay = false, .lfoRate = rate, .vibratoDepth = vibrato, .cutoff = 8.0f, .resonance = 2.0f,
        .envelopeDepth = 3.0f, .timbre = { 0.0f, 2.0f, 0.0f }, .volume = { 2.0f, 4.0f, 1.0f } };
    const Controls balalaika {
        .oscillators = {{ sounding (feet2, squareWave), {}, {} }}, .hasShortDecay = false, .lfoRate = 5.0f,
        .lfoWave = LfoWave::rampDown, .vibratoDepth = vibrato, .hasTremolo = true, .tremoloDepth = 10.0f,
        .cutoff = 2.0f, .resonance = 5.0f, .timbre = { 0.0f, 0.0f, 0.0f }, .volume = { 2.0f, 3.0f, 6.0f } };
    const Controls harpsichord {
        .oscillators = {{ sounding (feet4, squareWave, true), sounding (feet4, pulseWave), sounding (feet4, sawWave) }},
        .hasShortDecay = false, .lfoRate = rate, .vibratoDepth = vibrato, .hasTremolo = true, .tremoloDepth = 9.0f,
        .cutoff = 6.0f, .resonance = 2.0f, .envelopeDepth = 3.0f, .keyboardControl1 = true,
        .timbre = { 0.0f, 6.0f, 0.0f }, .volume = { 1.0f, 2.0f, 1.0f } };
    const Controls violins {
        .oscillators = {{ sounding (feet2, sawWave, true), sounding (feet2, pulseWave, false, 2.0f), {} }},
        .isUnison = true, .hasStrings = true, .hasShortDecay = false, .lfoRate = rate, .vibratoDepth = vibrato,
        .cutoff = 2.0f, .resonance = 4.0f, .keyboardControl2 = true, .timbre = { 0.0f, 0.0f, 0.0f },
        .volume = { 3.0f, 1.0f, 5.0f } };
    const Controls synthesizer {
        .oscillators = {{ sounding (feet8, squareWave, true), sounding (feet2, pulseWave), sounding (feet4, sawWave) }},
        .hasStrings = true, .hasShortDecay = false, .lfoRate = rate, .vibratoDepth = vibrato, .cutoff = 6.0f,
        .resonance = 5.0f, .envelopeDepth = 4.0f, .keyboardControl1 = true, .timbre = { 0.0f, 5.0f, 0.0f },
        .volume = { 0.0f, 1.0f, 5.0f } };
    const Controls withDecay {
        .oscillators = {{ sounding (feet2, squareWave, true), sounding (feet2, pulseWave), sounding (feet8, sawWave) }},
        .hasShortDecay = false, .lfoRate = rate, .vibratoDepth = vibrato, .cutoff = 10.0f, .envelopeDepth = 9.0f,
        .keyboardControl1 = true, .timbre = { 0.0f, 3.0f, 2.0f }, .volume = { 1.0f, 2.0f, 5.0f } };
    // La carta 14 enciende las tres voces, pero solo da onda a la primera: las otras dos, con la misma [E]
    const Controls trio {
        .oscillators = {{ sounding (feet8, squareWave, true, 2.0f), sounding (feet2, squareWave),
                          sounding (feet8, squareWave, false, 2.0f) }},
        .hasShortDecay = false, .lfoRate = rate, .lfoWave = LfoWave::square, .vibratoDepth = vibrato, .cutoff = 7.0f,
        .resonance = 4.0f, .envelopeDepth = 2.0f, .timbre = { 0.0f, 2.0f, 0.0f }, .volume = { 0.0f, 1.0f, 1.0f } };
    // La carta 15 pide «afinar los generadores a la cuarta y a la quinta de la fundamental»: voz 1 y voz 3 [E]
    Controls fourthAndFifth {
        .oscillators = {{ sounding (feet4, sawWave, true), sounding (feet4, sawWave), sounding (feet8, sawWave) }},
        .hasShortDecay = false, .lfoRate = rate, .vibratoDepth = vibrato, .cutoff = 10.0f, .resonance = 7.0f,
        .envelopeDepth = 4.0f, .timbre = { 1.0f, 5.0f, 3.0f }, .volume = { 0.0f, 4.0f, 1.0f } };
    fourthAndFifth.oscillators[0].tune = 3.71f; // cinco semitonos
    fourthAndFifth.oscillators[2].tune = 5.0f;  // siete

    return {{
        { "Clarinet", clarinet },
        { "Horn", horn },
        { "Bassoon", bassoon },
        { "Trumpet", trumpet },
        { "Trombone", trombone },
        { "Bowed Double Bass", bowedBass },
        { "Plucked Double Bass", pluckedBass },
        { "Electric Guitar (Bass Solo)", guitar },
        { "Balalaika (Mandolin)", balalaika },
        { "Harpsichord", harpsichord },
        { "Violins (Strings)", violins },
        { "Original Sound (Synthesizer)", synthesizer },
        { "Original Timbre (With Decay)", withDecay },
        { "Original Sound (Trio)", trio },
        { "Original Sound (Fourth and Fifth)", fourthAndFifth },
    }};
}
} // namespace Aelita
