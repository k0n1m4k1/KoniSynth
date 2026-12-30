// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Circuito de la Alisa 1387. Lo incluye Alisa.h, a mitad del fichero: usa las piezas comunes. No es una cabecera
// independiente.
#pragma once

//==============================================================================
// Alisa 1387: dos osciladores con registros que se suman, suboctavas por divisor, sincronismo, ruido y mezclador; un
// contorno de dos tramos para el filtro y otro de volumen, y una rueda de modulación. Bloques del plano: А (conversor
// exponencial), В (generadores), У (dobladores), С (ondas), Г (mezcla), Ф (filtro), И (contornos) y М (salida)
namespace Alisa
{
// Contorno: 1 µF que carga hacia 12 V y conmuta a la mitad, el umbral de una puerta CMOS [V]. Nivel de 0 a 1
class Contour1387
{
public:
    struct Rates
    {
        double attackPart = 1.0;
        double decayPart = 1.0;
        double releasePart = 1.0;
        double sustainLevel = 0.0;
    };

    static constexpr double peakVolts = 6.6;   // 6 V por la ganancia de 1,1 de A1 y A2 [C]
    static constexpr double chargeLevel = 2.0; // 12 V: el doble del umbral

    static Rates ratesFor (float attack, float decay, float release, bool hasSustain, double seconds)
    {
        constexpr double farads = 1.0e-6; // C1 y C2 [V]
        constexpr double potOhms = 1.0e6;
        Rates rates;
        rates.attackPart = chargedPart (seconds, 3.3e3 + potOhms * taper (clampedKnob (attack)), farads);
        rates.decayPart = chargedPart (seconds, 10.0e3 + potOhms * taper (clampedKnob (decay)), farads);
        rates.releasePart = chargedPart (seconds, 10.0e3 + potOhms * taper (clampedKnob (release)), farads);
        rates.sustainLevel = hasSustain ? 1.0 : 0.0; // R13 y R14 dejan el sostenimiento justo en el pico [V]
        return rates;
    }

    // stepSeconds: el tiempo entre muestras con el que se pidieron las velocidades
    static ContourTimes timesFor (const Rates& rates, double stepSeconds)
    {
        constexpr double partLeft = closingVolts / peakVolts;
        return { settlingSeconds (1.0 - rates.attackPart, 1.0 - 1.0 / chargeLevel, stepSeconds),
                 settlingSeconds (1.0 - rates.decayPart, partLeft, stepSeconds),
                 settlingSeconds (1.0 - rates.releasePart, partLeft, stepSeconds) };
    }

    void reset()
    {
        level = 0.0;
        isDown = false;
        isAttacking = false;
    }

    void press()
    {
        if (! isDown)
            isAttacking = true;
        isDown = true;
    }

    void release()
    {
        isDown = false;
        isAttacking = false;
    }

    // En voltios
    double run (const Rates& rates)
    {
        if (isAttacking)
        {
            level += rates.attackPart * (chargeLevel - level);
            if (level >= 1.0)
            {
                level = 1.0;
                isAttacking = false;
            }
        }
        else if (isDown)
        {
            level += rates.decayPart * (rates.sustainLevel - level);
        }
        else
        {
            level -= rates.releasePart * level;
        }
        return peakVolts * level;
    }

private:
    double level = 0.0;
    bool isDown = false;
    bool isAttacking = false;
};

//==============================================================================
// Registros: triángulo de 32' y dos dobladores de onda completa (bloque У) con diodos de germanio, que aplastan cada
// mínimo. Los tres salen por 220 ohmios al mismo nudo: pulsar varios los promedia
class Registers1387
{
public:
    static constexpr double coreVolts = 5.2; // pico del triángulo de 32' [C]

    void prepare()
    {
        const auto firstMean = meanAfterDoubler();
        // El segundo doblador tiene su vértice donde el primero pasa por su media, y un codo a cada lado
        const auto lowCorner = undoubled (firstMean - diodeVolts);
        const auto middleCorner = undoubled (firstMean);
        const auto highCorner = undoubled (firstMean + diodeVolts);
        volts32 = { offsetVolts - coreVolts, -highCorner, -middleCorner, -lowCorner, -diodeVolts, 0.0,
                    diodeVolts, lowCorner, middleCorner, highCorner, offsetVolts + coreVolts };
        mix.numSegments = numPoints - 1;
        for (size_t i = 0; i < volts32.size(); ++i)
        {
            mix.places[i] = (volts32[i] - offsetVolts) / coreVolts;
            volts16[i] = doubled (volts32[i]) - firstMean; // el condensador de paso quita la media
            volts8[i] = doubled (volts16[i]);
        }
        const auto secondMean = meanOf (volts8);
        for (auto& volts : volts8)
            volts -= secondMean;
        update (0.0, 0.0, 1.0);
    }

    void update (double share32, double share16, double share8)
    {
        for (size_t i = 0; i < volts32.size(); ++i)
            mix.values[i] = share32 * volts32[i] + share16 * volts16[i] + share8 * volts8[i];
        mix.updateSlopes();
    }

    const BrokenLine& line() const noexcept { return mix; }

private:
    static constexpr int numPoints = 11;
    using Points = std::array<double, (size_t) numPoints>;

    static constexpr double diodeVolts = 0.17;  // Д9К a 0,1 mA [E]
    static constexpr double kneeSlope = 0.1;    // lo que el diodo deja pasar por debajo de su codo [E]
    static constexpr double doublerGain = 2.2;  // 2 por el divisor de 3,3 k y 330 ohmios [V]
    // Descentrado del triángulo: deja restos de la octava grave a unos -44 dB, del orden de los medidos (-37 a -51) [M]
    static constexpr double offsetVolts = 0.012;

    static double doubled (double volts)
    {
        const auto size = std::abs (volts);
        const auto aboveKnee = std::max (0.0, size - diodeVolts);
        return doublerGain * (aboveKnee + kneeSlope * std::min (size, diodeVolts));
    }

    // La inversa, por encima del codo
    static double undoubled (double volts)
    {
        return diodeVolts + volts / doublerGain - kneeSlope * diodeVolts;
    }

    // Media del primer doblador en un ciclo: a cada lado de 0, un triángulo hasta el codo y un trapecio desde él
    static double meanAfterDoubler()
    {
        const auto areaUpTo = [] (double end)
        {
            const auto atKnee = doubled (diodeVolts);
            return 0.5 * diodeVolts * atKnee + 0.5 * (end - diodeVolts) * (atKnee + doubled (end));
        };
        return (areaUpTo (coreVolts + offsetVolts) + areaUpTo (coreVolts - offsetVolts)) / (2.0 * coreVolts);
    }

    // Media de una función a trozos rectos, por trapecios: exacta
    double meanOf (const Points& volts) const
    {
        auto area = 0.0;
        for (size_t i = 0; i + 1 < volts.size(); ++i)
            area += 0.5 * (volts[i] + volts[i + 1]) * (mix.places[i + 1] - mix.places[i]);
        return 0.5 * area;
    }

    BrokenLine mix;
    Points volts32 {};
    Points volts16 {};
    Points volts8 {};
};

//==============================================================================
// Unión de un КТ315 en inversa, amplificada 68 veces (A14): paso alto de 48 Hz [V] y paso bajo de unos 15 kHz por el
// ancho de banda del operacional [C]. El nivel lo fija una resistencia que se elige al ajustar: 3 V eficaces [E]
class Noise1387
{
public:
    void prepare (double newSampleRate)
    {
        constexpr double lowPassHertz = 15000.0;
        constexpr double effectiveVolts = 3.0;
        const auto bandwidth = lowPassHertz * juce::MathConstants<double>::halfPi;
        // Misma densidad espectral a cualquier frecuencia de muestreo
        whiteVolts = effectiveVolts * std::sqrt (3.0 * newSampleRate / (2.0 * bandwidth));
        lowPart = onePolePart (lowPassHertz, newSampleRate);
        slowPart = onePolePart (48.0, newSampleRate);
    }

    void reset (juce::uint64 newSeed)
    {
        seed = newSeed;
        position = 0;
        low = 0.0;
        slow = 0.0;
    }

    double run()
    {
        const auto white = whiteVolts * KoniRandom::unit (KoniRandom::key (seed, position));
        ++position;
        low += lowPart * (white - low);
        slow += slowPart * (low - slow);
        return low - slow;
    }

private:
    double whiteVolts = 0.0;
    double lowPart = 1.0;
    double slowPart = 0.0;
    juce::uint64 seed = 1;
    juce::uint64 position = 0;
    double low = 0.0;
    double slow = 0.0;
};

//==============================================================================
// Lo que se desliza al mover un mando
struct Settings1387
{
    double level = 0.0;
    double cutoffOctaves = 0.0;    // sobre 1 Hz
    double trackingOctaves = 0.0;  // del corte, por voltio de teclado
    double vibratoOctaves = 0.0;   // del corte, por voltio del modulador
    double sweepOctaves = 0.0;     // del corte, por voltio del contorno
    double resonance = 0.0;        // oscila desde 2
    double tuneOctaves = 0.0;
    double frequencyOctaves = 0.0; // del tono, por voltio del modulador
    double thresholdVolts = 0.0;
    double pulseModulation = 0.0;  // voltios de umbral por voltio del modulador
    double intervalRatio = 1.0;
    double firstTriangle = 0.0;    // pesos en el potenciómetro del generador 1
    double firstSaw = 0.0;
    double firstPulse = 0.0;
    double firstSubharmonic = 0.0;
    double secondTriangle = 0.0;   // y en el del generador 2
    double secondPulse = 0.0;
    double secondSubharmonic = 0.0;
    double firstLevel = 0.0;
    double secondLevel = 0.0;
    double noiseLevel = 0.0;
    double share32 = 0.0;
    double share16 = 0.0;
    double share8 = 1.0;
    double contourShare = 0.0;     // 1: el contorno del filtro manda el nivel del generador 2 y del ruido

    static const auto& members()
    {
        using S = Settings1387;
        static constexpr std::array<double S::*, 25> list {
            &S::level, &S::cutoffOctaves, &S::trackingOctaves, &S::vibratoOctaves, &S::sweepOctaves, &S::resonance,
            &S::tuneOctaves, &S::frequencyOctaves, &S::thresholdVolts, &S::pulseModulation, &S::intervalRatio,
            &S::firstTriangle, &S::firstSaw, &S::firstPulse, &S::firstSubharmonic, &S::secondTriangle, &S::secondPulse,
            &S::secondSubharmonic, &S::firstLevel, &S::secondLevel, &S::noiseLevel, &S::share32, &S::share16,
            &S::share8, &S::contourShare
        };
        return list;
    }
};

// Lo que cambia de golpe, una vez por bloque
struct PerBlock1387
{
    Contour1387::Rates amplitude;
    Contour1387::Rates filter;
    bool portamentoOn = false;
    double portamentoPart = 1.0;
    bool sync = false;
};

//==============================================================================
class Voice1387
{
public:
    static constexpr double lowestNote = 48.0;     // el Do de la izquierda en 8' [E]
    static constexpr double voltsPerOctave = 1.0;  // [E]

    void prepare (double sampleRate, int newOversampling)
    {
        oversampling = newOversampling;
        fastRate = sampleRate * oversampling;
        noise.prepare (fastRate);
        // A9 y A10, con ganancia 10 y 11: unos 50 kHz entre los dos [E]. Paso alto de C2 con R17 [V]
        ladder.prepare (recoveryAmplifier(), 50000.0, 2.3, fastRate);
        couplingPart = onePolePart (1.45, fastRate); // C2 del bloque Ф con 11 k [V]
        fullTail = tail.amperes (Contour1387::peakVolts);
        fixedAmperes = Tail::with (66.0e3).amperes (12.0); // R15 y R72 desde -12 V [V]
    }

    void reset (juce::uint64 seed, const BrokenLine& line)
    {
        first.reset (0.5 + 0.5 * KoniRandom::unit (KoniRandom::key (seed, 1)), line);
        second.reset (0.5 + 0.5 * KoniRandom::unit (KoniRandom::key (seed, 2)), line);
        noise.reset (KoniRandom::key (seed, 3));
        drift.reset (KoniRandom::key (seed, 4));
        secondDrift.reset (KoniRandom::key (seed, 5));
        portamento.reset();
        silence();
    }

    void press (double newNote, double resonance)
    {
        note = newNote;
        portamento.begin (keyVolts());
        amplitude.press();
        filter.press();
        isDown = true;
        if (isSounding)
            return;
        isSounding = true;
        ladder.wake (resonance, 0.6); // donde empieza a saturar A10
    }

    void release()
    {
        amplitude.release();
        filter.release();
        isDown = false;
    }

    void silence()
    {
        release();
        amplitude.reset();
        filter.reset();
        stopSound();
    }

    bool isActive() const noexcept { return isSounding; }

    void render (FastSamples& sums, const Settings1387& settings, const PerBlock1387& perBlock, const BrokenLine& line,
                 const Movement& movement, double seconds)
    {
        // Los condensadores siguen su curso aunque la voz calle
        const auto loudness = amplitude.run (perBlock.amplitude);
        const auto sweep = filter.run (perBlock.filter);
        const auto glidingVolts = runPortamento (perBlock);
        if (! isSounding)
            return;
        const auto amperes = tail.amperes (loudness);
        if (! isDown && amperes < silentShare * fullTail)
        {
            stopSound();
            return;
        }

        ladder.setCutoff (std::exp2 (settings.cutoffOctaves + settings.trackingOctaves * glidingVolts
                                     + settings.sweepOctaves * sweep + settings.vibratoOctaves * movement.lfoVolts));
        updatePitch (settings, movement, glidingVolts / voltsPerOctave, seconds);
        threshold = settings.thresholdVolts + settings.pulseModulation * movement.lfoVolts;
        // Contorno del filtro desconectado: pasa a mandar el amplificador del generador 2 y del ruido (S2.2) [V]
        const auto contourAmperes = tail.amperes (sweep);
        secondAmperes = fixedAmperes + settings.contourShare * (contourAmperes - fixedAmperes);
        for (size_t i = 0; i < (size_t) oversampling; ++i)
            sums[i] += filterAndAmplify (mixGenerators (settings, line, perBlock.sync), settings.resonance, amperes);
    }

private:
    static constexpr double pairOhms = 100.0e3;           // R71 y R68; en la salida, R24 y R23 [V]
    static constexpr double filterVolts = 110.0 * 3.0 * pairVolts; // A9 y A10, y tres uniones por tramo [V]

    // Lineal hasta la alimentación. En unidades del filtro y con ganancia 1
    static const Curve& recoveryAmplifier()
    {
        static const Curve curve ([] (double input) { return softRail (input * filterVolts, 10.5) / filterVolts; },
                                  -1.0, 1.0, 4096);
        return curve;
    }

    double keyVolts() const noexcept { return (note - lowestNote) / 12.0 * voltsPerOctave; }

    double runPortamento (const PerBlock1387& perBlock)
    {
        if (perBlock.portamentoOn)
            return portamento.run (keyVolts(), perBlock.portamentoPart);
        portamento.follow (keyVolts());
        return keyVolts();
    }

    // Los dos generadores comparten conversor: derivan juntos, y el segundo un poco por su cuenta [E]
    void updatePitch (const Settings1387& settings, const Movement& movement, double keyOctaves, double seconds)
    {
        constexpr double ownDriftShare = 0.3;
        constexpr double octavesBelow = 2.0; // el triángulo se genera en 32'
        const auto pitch = keyOctaves + settings.tuneOctaves + movement.bendOctaves
                           + settings.frequencyOctaves * movement.lfoVolts
                           + drift.octaves (seconds, movement.driftDepth);
        const auto hertz = referenceHertz * std::exp2 ((lowestNote - 69.0) / 12.0 + pitch - octavesBelow);
        const auto ownDrift = std::exp2 (secondDrift.octaves (seconds, ownDriftShare * movement.driftDepth));
        firstDistance = juce::jlimit (1.0e-9, 0.5, 4.0 * hertz / fastRate);
        secondDistance = juce::jlimit (1.0e-9, 0.9, firstDistance * settings.intervalRatio * ownDrift);
    }

    // Nudo de entrada del filtro, en voltios
    double mixGenerators (const Settings1387& settings, const BrokenLine& line, bool sync)
    {
        constexpr double nodeSiemens = 1.0 / 11.0e3 + 2.0 / 100.0e3; // R23 y R3 del filtro; R70 y R73 [V]
        constexpr double secondShare = 219.0 / 68.0e3;               // R59 con R55 o R53 [V]
        constexpr double smallest = 1.0e-6;
        const WaveWeights firstWeights { settings.firstTriangle, settings.firstSaw, settings.firstPulse,
                                         settings.firstSubharmonic };
        const auto firstVolts = first.run (firstDistance, line, firstWeights, threshold, noTurns).mix;
        auto base = 0.0;
        if (settings.secondLevel > smallest)
            base += settings.secondLevel * runSecond (settings, line, sync);
        if (settings.noiseLevel > smallest)
            base += settings.noiseLevel * noise.run();
        const auto secondVolts = pairOhms * secondAmperes * std::tanh (base * secondShare / pairVolts);
        return (settings.firstLevel * firstVolts + secondVolts) / 100.0e3 / nodeSiemens;
    }

    // Sincronismo: cada vuelta del generador 1 lleva un impulso al comparador del 2 y le impone el sentido contrario,
    // sin tocar su tensión. No es un reinicio [C]
    double runSecond (const Settings1387& settings, const BrokenLine& line, bool sync)
    {
        constexpr double squareThreshold = -2.16; // R43 y R44: la «cuadrada» es un impulso del 71 % [C]
        Turns forced;
        if (sync)
        {
            const auto& turns = first.lastTurns();
            for (int i = 0; i < turns.count; ++i)
                forced.add (turns.items[(size_t) i].time, -turns.items[(size_t) i].direction);
        }
        const WaveWeights weights { settings.secondTriangle, 0.0, settings.secondPulse, settings.secondSubharmonic };
        return second.run (secondDistance, line, weights, squareThreshold, forced).mix;
    }

    double filterAndAmplify (double mix, double resonance, double amperes)
    {
        constexpr double inputShare = 1.0 / 11.0;             // R23 y R3 [V]
        constexpr double amplifierShare = 220.0 / 68220.0;    // R18 y R17 [V]
        inputOffset += couplingPart * (mix - inputOffset);
        const auto drive = (mix - inputOffset) * inputShare / pairVolts;
        const auto filtered = filterVolts * ladder.process (drive, resonance);
        return pairOhms * amperes * std::tanh (filtered * amplifierShare / pairVolts);
    }

    void stopSound()
    {
        isSounding = false;
        drift.refresh();
        secondDrift.refresh();
        ladder.reset();
        inputOffset = 0.0;
    }

    static constexpr double silentShare = 1.0e-5; // -100 dB
    static constexpr Turns noTurns {};

    int oversampling = 4;
    double fastRate = 192000.0;
    double couplingPart = 0.0;
    double fullTail = 1.0;
    double fixedAmperes = 0.0;
    double note = lowestNote;
    bool isDown = false;
    bool isSounding = false;
    double firstDistance = 0.01;
    double secondDistance = 0.01;
    double threshold = 0.0;
    double secondAmperes = 0.0;
    double inputOffset = 0.0;
    Tail tail = Tail::with (33.0e3); // R21 del bloque М y R72 del Г, iguales [V]
    Contour1387 amplitude;
    Contour1387 filter;
    Portamento portamento { 10.8 };
    Oscillator first { Subharmonic::followsPulse };
    Oscillator second { Subharmonic::square };
    Noise1387 noise;
    Ladder ladder;
    Drift drift;
    Drift secondDrift;
};

//==============================================================================
// De los mandos del panel a los ajustes de las voces
class Circuit1387
{
public:
    using Voice = Voice1387;
    using Settings = Settings1387;
    using PerBlock = PerBlock1387;

    // Cada tecla enciende las celdas CMOS de todas las que tiene debajo: gana la más aguda [C]
    static constexpr bool lowestKeyWins = false;

    // Lo máximo que da el amplificador: 182 µA por 100 k con A10 en su tope [C]
    static constexpr double largestVolts = 10.5;

    void prepare() { registers.prepare(); }

    void update (const Settings& settings)
    {
        registers.update (settings.share32, settings.share16, settings.share8);
    }

    const BrokenLine& line() const noexcept { return registers.line(); }

    static LfoLaw lfoLaw (const Controls& controls)
    {
        constexpr double farads = 0.1e-6;                 // C5 [V]
        constexpr double swing = 68.0 / 100.0;            // R17 y R22 [V]
        constexpr double chargeShare = 3.3 / (68.0 + 3.3); // R28 y R25 [V]
        const auto ohms = 3.15e3 + 1.0e6 * taper (1.0 - clampedKnob (controls.lfoRate));
        LfoLaw law;
        law.hertz = chargeShare / (4.0 * swing * farads * ohms);
        law.triangleVolts = 10.8 * swing;
        law.squareVolts = 5.9;       // R26 cargada por la rueda y el mando de ancho [C]
        law.squareSeconds = 0.0026;  // y C9
        law.isSquare = controls.lfoIsSquare;
        return law;
    }

    static Settings settingsFor (const Controls& controls)
    {
        Settings settings;
        settings.level = outputLevel (controls);
        // El umbral de oscilación, a 8: donde empieza el arco impreso en el panel [E]
        settings.resonance = 2.0 * taper (clampedKnob (controls.resonance)) / taper (0.8);
        settings.tuneOctaves = juce::jlimit (-1.0, 1.0, (double) controls.tune) * 12.0 * pitchOctavesPerAmpere / 1.0e6;
        settings.intervalRatio = intervalRatio (clampedKnob (controls.interval));
        settings.contourShare = controls.filterContourOn ? 0.0 : 1.0;
        setCutoff (settings, controls);
        setModulation (settings, controls);
        setFirstWaves (settings, controls);
        setSecondWaves (settings, controls);
        setRegisters (settings, controls);
        settings.firstLevel = taper (clampedKnob (controls.firstLevel));
        settings.secondLevel = taper (clampedKnob (controls.secondLevel));
        settings.noiseLevel = taper (clampedKnob (controls.noiseLevel));
        return settings;
    }

    static PerBlock perBlockFor (const Controls& controls, double sampleRate, double /*fastRate*/)
    {
        const auto seconds = 1.0 / sampleRate;
        PerBlock perBlock;
        perBlock.amplitude = Contour1387::ratesFor (controls.attack, controls.decay, controls.release,
                                                    controls.sustainOn, seconds);
        // El del filtro no sostiene ni tiene final propio: con la tecla o sin ella, cae por el mismo mando [V]
        perBlock.filter = Contour1387::ratesFor (controls.filterAttack, controls.filterDecay, controls.filterDecay,
                                                 false, seconds);
        perBlock.portamentoOn = controls.portamentoOn;
        perBlock.portamentoPart = Portamento::partFor (clampedKnob (controls.portamento), seconds);
        perBlock.sync = controls.sync;
        return perBlock;
    }

private:
    static constexpr double pitchOctavesPerAmpere = 205.0 / octaveVolts;   // nudo del conversor de tono [C]
    static constexpr double cutoffOctavesPerAmpere = 2009.0 / octaveVolts; // y del filtro [C]
    static constexpr double mixerOhms = 10.0e3;                            // R69 y R54 [V]

    // Corriente por el ajuste, 82 k y el mando de 100 k frente a la del generador 1: de unísono a +11,7 semitonos con
    // los dos ajustes hacia la mitad [C]
    static double intervalRatio (double position)
    {
        constexpr double totalKilohms = 203.5;
        return totalKilohms / (totalKilohms - 100.0 * position);
    }

    static double outputLevel (const Controls& controls)
    {
        return controls.outputOn ? taper (clampedKnob (controls.level)) * 10.0 / 11.0 : 0.0; // R30 y R28 [V]
    }

    // Suma de corrientes en el nudo de control. El plano da «Fн = 100 Гц» y un margen de -60 a +100 mV [V]: se toman
    // esos 100 Hz como el corte más bajo con el contorno suelto [E]
    static void setCutoff (Settings& settings, const Controls& controls)
    {
        constexpr double cutoffAmperes = 12.0 / 330.0e3; // R6, y R14 con el contorno suelto [V]
        auto amperes = cutoffAmperes * (2.0 * clampedKnob (controls.cutoff) - 1.0);
        if (controls.filterContourOn)
        {
            const auto amount = juce::jlimit (-1.0, 1.0, (double) controls.contourAmount / 10.0);
            const auto ohms = 100.0e3 + 100.0e3 * wiperShare (0.5 + 0.5 * amount);
            settings.sweepOctaves = amount / ohms * cutoffOctavesPerAmpere;
        }
        else
        {
            amperes += cutoffAmperes;
        }
        settings.cutoffOctaves = std::log2 (100.0) + amperes * cutoffOctavesPerAmpere;
        const auto tracking = clampedKnob (controls.tracking);
        settings.trackingOctaves = tracking / (100.0e3 * (1.0 + wiperShare (tracking))) * cutoffOctavesPerAmpere;
    }

    static void setModulation (Settings& settings, const Controls& controls)
    {
        // El modulador llega al ancho del impulso antes de la rueda [V]
        const auto width = clampedKnob (controls.pulseWidth);
        const auto depth = clampedKnob (controls.pulseModulation);
        const auto wiperOhms = 100.0e3 * width * (100.0e3 * (1.0 - width) + 180.0e3) / 280.0e3 + 2.2e3;
        const auto seriesOhms = 100.0e3 + 100.0e3 * wiperShare (depth);
        settings.pulseModulation = depth * 100.0 / 133.0 * wiperOhms / (wiperOhms + seriesOhms);
        // A 0, impulso del 10 %; a 10, cuadrada: al revés que en la 1377. El sentido lo dan los rótulos del plano [V];
        // el tope, los ajustes internos [E]
        settings.thresholdVolts = -0.8 * Registers1387::coreVolts * (1.0 - width);

        const auto wheel = juce::jlimit (0.0, 1.0, (double) controls.modulationWheel / 10.0);
        const auto wheelShare = wheel / (1.0 + wiperShare (wheel));
        if (! controls.modulatesFilter)
        {
            // La resistencia no se lee en el plano: 100 k, como en la 1377 [E]
            settings.frequencyOctaves = wheelShare / 100.0e3 * pitchOctavesPerAmpere;
            return;
        }
        const auto vibrato = clampedKnob (controls.filterVibrato);
        const auto ohms = 180.0e3 + 100.0e3 * wiperShare (vibrato);
        settings.vibratoOctaves = wheelShare * vibrato / ohms * cutoffOctavesPerAmpere;
    }

    // Las resistencias dan el mismo valor eficaz a las tres ondas [V]
    static void setFirstWaves (Settings& settings, const Controls& controls)
    {
        const auto triangle = controls.triangle ? 1.0 / 100.0e3 : 0.0;
        const auto saw = controls.saw ? 1.0 / 68.0e3 : 0.0;
        const auto pulse = controls.pulse ? 1.0 / 393.0e3 : 0.0;
        const auto subharmonic = controls.subharmonic ? 1.0 / 330.0e3 : 0.0;
        const auto total = 1.0 / mixerOhms + triangle + saw + pulse + subharmonic;
        settings.firstTriangle = triangle / total;
        settings.firstSaw = saw / total;
        settings.firstPulse = pulseVolts * pulse / total;
        settings.firstSubharmonic = dividerVolts * subharmonic / total;
    }

    static void setSecondWaves (Settings& settings, const Controls& controls)
    {
        const auto triangle = controls.secondIsSquare ? 0.0 : 1.0 / 68.0e3;
        const auto pulse = controls.secondIsSquare ? 1.0 / 458.0e3 : 0.0;
        const auto subharmonic = controls.subharmonic ? 1.0 / 330.0e3 : 0.0;
        const auto total = 1.0 / mixerOhms + triangle + pulse + subharmonic;
        settings.secondTriangle = triangle / total;
        settings.secondPulse = pulseVolts * pulse / total;
        settings.secondSubharmonic = dividerVolts * subharmonic / total;
    }

    static void setRegisters (Settings& settings, const Controls& controls)
    {
        const auto share32 = controls.register32 ? 1.0 : 0.0;
        const auto share16 = controls.register16 ? 1.0 : 0.0;
        const auto share8 = controls.register8 ? 1.0 : 0.0;
        const auto total = std::max (1.0, share32 + share16 + share8);
        settings.share32 = share32 / total;
        settings.share16 = share16 / total;
        settings.share8 = share8 / total;
    }

    static constexpr double pulseVolts = 10.9;  // pico de los comparadores, entre 9,8 y -12 V [C]
    static constexpr double dividerVolts = 6.0; // alimentación de los divisores [V]

    Registers1387 registers;
};
} // namespace Alisa
