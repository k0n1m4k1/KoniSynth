// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Circuito de la Alisa 1377. Lo incluye Alisa.h, a mitad del fichero: usa las piezas comunes. No es una cabecera
// independiente.
#pragma once

//==============================================================================
// Alisa 1377: un oscilador con cuatro ondas que se promedian, plegador de armónicos que sigue al volumen, dos contornos
// ADSR y un vibrato con interruptor general. Numeración de las piezas: placa A2 (generadores) y placa A3 (moduladores)
namespace Alisa
{
// Contorno: 1 µF que carga hacia 8 V y se descarga hacia 0 por dos caminos, caída y final [V]
class Contour1377
{
public:
    // La caída no va hacia el nivel de sostenimiento: va hacia 0 y se detiene al llegar a él
    struct Rates
    {
        double attackPart = 1.0;
        double decayKeep = 0.0;   // lo que queda tras una muestra con la tecla pulsada
        double releaseKeep = 0.0; // y con la tecla suelta
        double sustainVolts = 0.0;
    };

    static constexpr double peakVolts = 8.0 * 27.0 / 37.0; // umbral de A5 [C]
    static constexpr double chargeVolts = 7.9;             // 8 V menos el transistor V6

    static Rates ratesFor (float attack, float decay, float sustain, float release, double seconds)
    {
        constexpr double farads = 1.0e-6;               // C2 [V]
        constexpr double potOhms = 1.0e6;
        constexpr double sustainLimit = 12.5 * 100.0 / 220.0; // R8 con R2 [C]
        const auto decayOhms = 47.0e3 + potOhms * taper (clampedKnob (decay));
        const auto releaseOhms = 47.0e3 + potOhms * taper (clampedKnob (release));
        // Con la tecla suelta, el comparador de la caída sigue abierto: los dos caminos descargan a la vez. Por eso el
        // final nunca dura más que la caída. Con los dos mandos a 0 da 23,5 ms; medidos, 21,6 y 23,5 ms [M]
        const auto bothOhms = decayOhms * releaseOhms / (decayOhms + releaseOhms);
        Rates rates;
        rates.attackPart = chargedPart (seconds, 4.7e3 + potOhms * taper (clampedKnob (attack)), farads);
        rates.decayKeep = 1.0 - chargedPart (seconds, decayOhms, farads);
        rates.releaseKeep = 1.0 - chargedPart (seconds, bothOhms, farads);
        rates.sustainVolts = sustainLimit * clampedKnob (sustain);
        return rates;
    }

    // stepSeconds: el tiempo entre muestras con el que se pidieron las velocidades
    static ContourTimes timesFor (const Rates& rates, double stepSeconds)
    {
        constexpr double partLeft = closingVolts / peakVolts;
        return { settlingSeconds (1.0 - rates.attackPart, 1.0 - peakVolts / chargeVolts, stepSeconds),
                 settlingSeconds (rates.decayKeep, partLeft, stepSeconds),
                 settlingSeconds (rates.releaseKeep, partLeft, stepSeconds) };
    }

    void reset()
    {
        volts = 0.0;
        isDown = false;
        isAttacking = false;
    }

    // Solo ataca la primera tecla: con otra ya pulsada, el contorno sigue como estaba [C]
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

    double run (const Rates& rates)
    {
        if (isAttacking)
        {
            volts += rates.attackPart * (chargeVolts - volts);
            if (volts >= peakVolts)
            {
                volts = peakVolts;
                isAttacking = false;
            }
            return volts;
        }
        if (! isDown)
        {
            volts *= rates.releaseKeep;
            return volts;
        }
        const auto floor = std::min (volts, rates.sustainVolts);
        volts = std::max (floor, volts * rates.decayKeep);
        return volts;
    }

private:
    double volts = 0.0;
    bool isDown = false;
    bool isAttacking = false;
};

//==============================================================================
// Plegador de la cuarta onda (A15 a A24): el triángulo, con el volumen del contorno de amplitud, pasa por dos etapas
// iguales que lo doblan sobre sí mismo. Cuanto más alto el contorno, más pliegues: los armónicos desaparecen al
// apagarse la nota, como dice el pasaporte (p. 16) [V]
class FoldStage
{
public:
    void prepare (double sampleRate)
    {
        table(); // se llena aquí, fuera del hilo de audio
        // Polo del operacional: 1 MHz de producto ganancia por ancho de banda, como un LM301A con 33 pF, entre una
        // ganancia de 23 [C]. Su velocidad máxima, 0,5 V/µs, no se modela
        constexpr double bandwidth = 1.0e6 / 23.0;
        followPart = onePolePart (bandwidth, sampleRate);
        reset();
    }

    void reset()
    {
        last = 0.0;
        output = 0.0;
    }

    // Con antiderivada de primer orden: retarda media muestra
    double process (double volts)
    {
        const auto change = volts - last;
        const auto& shape = table();
        auto target = 0.0;
        if (std::abs (change) < 1.0e-4)
            target = shape.curve.at (0.5 * (volts + last));
        else
            target = (shape.antiderivative (volts) - shape.antiderivative (last)) / change;
        last = volts;
        output += followPart * (target - output);
        return output;
    }

private:
    struct Table
    {
        static constexpr double largest = 13.0; // V
        static constexpr int numSteps = 4096;
        static constexpr double stepsPerVolt = numSteps / (2.0 * largest);

        Curve curve { &FoldStage::shapeAt, -largest, largest, numSteps };
        std::vector<double> integral;

        Table()
        {
            integral.reserve ((size_t) numSteps + 1);
            integral.push_back (0.0);
            for (int i = 0; i < numSteps; ++i)
                integral.push_back (integral.back() + 0.5 * (nodeAt (i) + nodeAt (i + 1)) / stepsPerVolt);
        }

        double nodeAt (int index) const { return curve.at (index / stepsPerVolt - largest); }

        double antiderivative (double volts) const
        {
            const auto place = juce::jlimit (0.0, (double) numSteps, (volts + largest) * stepsPerVolt);
            const auto index = std::min ((int) place, numSteps - 1);
            const auto part = place - index;
            const auto below = nodeAt (index);
            const auto change = nodeAt (index + 1) - below;
            return integral[(size_t) index] + part * (below + 0.5 * part * change) / stepsPerVolt;
        }
    };

    static const Table& table()
    {
        static const Table shape;
        return shape;
    }

    // La entrada + recibe la señal menos dos diodos, a la mitad y con tope en otros dos; la entrada -, la señal entera.
    // Sale una línea que baja, sube y vuelve a bajar [C]
    static double shapeAt (double volts)
    {
        constexpr double diodeVolts = 0.6;
        constexpr double negativeGain = 68.0 / 15.0;                    // R76 y R74 [V]
        constexpr double positiveGain = 1.0 + negativeGain + 68.0 / 3.9; // y R75 [V]
        const auto passed = std::copysign (std::max (0.0, std::abs (volts) - diodeVolts), volts);
        const auto clamped = juce::jlimit (-diodeVolts, diodeVolts, 0.5 * passed);
        return softRail (positiveGain * clamped - negativeGain * volts, 12.5);
    }

    double followPart = 1.0;
    double last = 0.0;
    double output = 0.0;
};

// El par de entrada (A15) y las dos etapas, a cuatro veces la frecuencia interna: a tope, un triángulo de 1 kHz ya da
// armónicos por encima de 100 kHz
class Folder
{
public:
    void prepare (double sampleRate)
    {
        first.prepare (sampleRate * numSteps);
        second.prepare (sampleRate * numSteps);
        reset();
    }

    void reset()
    {
        first.reset();
        second.reset();
        early.reset();
        late.reset();
        last = 0.0;
    }

    // triangle, en voltios; scale: voltios que da A17 con el par saturado
    double process (double triangle, double scale)
    {
        std::array<double, (size_t) numSteps> samples;
        for (int step = 0; step < numSteps; ++step)
        {
            const auto volts = last + (triangle - last) * (step + 1) / numSteps;
            samples[(size_t) step] = fold (scale * std::tanh (volts * inputShare / pairVolts));
        }
        last = triangle;
        const auto middle = early.process (samples[0], samples[1]);
        const auto end = early.process (samples[2], samples[3]);
        return late.process (middle, end);
    }

private:
    // Media de las dos etapas: lo que suman R79 y R103, iguales [V]
    double fold (double volts)
    {
        const auto once = first.process (volts);
        const auto twice = second.process (once);
        return 0.5 * (once + twice);
    }

    static constexpr int numSteps = 4;
    static constexpr double inputShare = 220.0 / 10220.0; // R56 y R55 [V]

    FoldStage first;
    FoldStage second;
    WideHalfBand early;
    WideHalfBand late;
    double last = 0.0;
};

//==============================================================================
// Lo que se desliza al mover un mando
struct Settings1377
{
    double level = 0.0;
    double cutoffOctaves = 0.0;    // sobre 1 Hz
    double keyboardShare = 1.0;    // 1, el corte sigue al teclado; 0, al contorno
    double vibratoOctaves = 0.0;   // del corte, por voltio del modulador
    double resonance = 0.0;        // oscila desde 2
    double tuneOctaves = 0.0;
    double frequencyOctaves = 0.0; // del tono, por voltio del modulador
    double thresholdVolts = 0.0;
    double pulseModulation = 0.0;  // voltios de umbral por voltio del modulador
    double triangle = 0.0;         // pesos en el nudo de mezcla
    double saw = 0.0;
    double pulse = 0.0;
    double folded = 0.0;
    double foldShare = 0.0;        // parte del contorno de amplitud que llega al plegador
    double foldShift = 0.0;        // su corriente de cola: ver Tail
    double foldScale = 0.0;

    static const auto& members()
    {
        using S = Settings1377;
        static constexpr std::array<double S::*, 16> list {
            &S::level, &S::cutoffOctaves, &S::keyboardShare, &S::vibratoOctaves, &S::resonance, &S::tuneOctaves,
            &S::frequencyOctaves, &S::thresholdVolts, &S::pulseModulation, &S::triangle, &S::saw, &S::pulse, &S::folded,
            &S::foldShare, &S::foldShift, &S::foldScale
        };
        return list;
    }
};

// Lo que cambia de golpe, una vez por bloque
struct PerBlock1377
{
    Contour1377::Rates amplitude;
    Contour1377::Rates filter;
    double portamentoPart = 1.0;
    double registerOctaves = 0.0;
    double couplingPart = 0.0; // paso alto de C28
};

//==============================================================================
class Voice1377
{
public:
    static constexpr double triangleVolts = 3.4;   // con el ajuste R65 a la mitad [C]
    static constexpr double voltsPerOctave = 1.1;  // del teclado, con R13 a la mitad [E]
    static constexpr double lowestNote = 53.0;     // la tecla Fa de la izquierda, con +2 pulsado: Fa de 174,6 Hz [V]

    void prepare (double sampleRate, int newOversampling)
    {
        oversampling = newOversampling;
        fastRate = sampleRate * oversampling;
        folder.prepare (fastRate);
        ladder.prepare (recoveryAmplifier(), 8670.0, 1.6, fastRate); // C9 con R36, dentro del lazo [V]; C13 con R42 [V]
        outputPart = onePolePart (10610.0, fastRate);                // C17 con R57 [V]
        fullTail = tail.amperes (Contour1377::peakVolts);
    }

    void reset (juce::uint64 seed, const BrokenLine& line)
    {
        oscillator.reset (0.5 + 0.5 * KoniRandom::unit (KoniRandom::key (seed, 1)), line);
        drift.reset (KoniRandom::key (seed, 2));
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
        ladder.wake (resonance, 0.13); // donde empieza a saturar A13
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

    void render (FastSamples& sums, const Settings1377& settings, const PerBlock1377& perBlock, const BrokenLine& line,
                 const Movement& movement, double seconds)
    {
        // Los condensadores siguen su curso aunque la voz calle
        const auto loudness = amplitude.run (perBlock.amplitude);
        const auto sweep = filter.run (perBlock.filter);
        const auto octaves = portamento.run (keyVolts(), perBlock.portamentoPart) / voltsPerOctave;
        if (! isSounding)
            return;
        const auto amperes = tail.amperes (loudness);
        if (! isDown && amperes < silentShare * fullTail)
        {
            stopSound();
            return;
        }

        ladder.setCutoff (cutoffHertz (settings, octaves, sweep, movement.lfoVolts));
        const auto pitch = octaves + perBlock.registerOctaves + settings.tuneOctaves + movement.bendOctaves
                           + settings.frequencyOctaves * movement.lfoVolts
                           + drift.octaves (seconds, movement.driftDepth);
        const auto hertz = referenceHertz * std::exp2 ((lowestNote - 69.0) / 12.0 + pitch);
        const auto distance = juce::jlimit (1.0e-9, 1.0, 4.0 * hertz / fastRate);
        const auto threshold = settings.thresholdVolts + settings.pulseModulation * movement.lfoVolts;
        const auto foldVolts = settings.foldScale * tailCurve().at (loudness * settings.foldShare + settings.foldShift);
        const WaveWeights weights { settings.triangle, settings.saw, settings.pulse, 0.0 };
        for (size_t i = 0; i < (size_t) oversampling; ++i)
        {
            const auto wave = oscillator.run (distance, line, weights, threshold, noTurns);
            auto mix = wave.mix;
            if (settings.folded > 1.0e-6)
                mix += settings.folded * folder.process (wave.triangle, foldVolts);
            sums[i] += filterAndAmplify (mix, settings.resonance, amperes, perBlock.couplingPart);
        }
    }

private:
    // A13: ganancia 48,3 con dos diodos (V14 y V15) que la bajan a unas 12 desde 0,18 V. Es lo que limita la
    // autooscilación. La tabla va en unidades del filtro y con ganancia 1 en señal pequeña
    static constexpr double differenceGain = 27.0;             // A7: 270 k y 10 k [V]
    static constexpr double recoveryGain = 12.0 + 11.0 * 3.3;  // A13 [C]
    static constexpr double filterVolts = recoveryGain * differenceGain * pairVolts;

    static const Curve& recoveryAmplifier()
    {
        static const Curve curve ([] (double input)
        {
            return recoveredVolts (input * differenceGain * pairVolts) / filterVolts;
        }, -1.075, 1.075, 4096);
        return curve;
    }

    static double recoveredVolts (double volts)
    {
        constexpr double diodeAmperes = 2.5e-9;               // diodo de silicio pequeño [E]
        constexpr double diodeSlope = 1.75 * thermalVolts;
        const auto inputFor = [] (double drop)
        {
            return 10.0e3 * (drop / 33.0e3 + 2.0 * diodeAmperes * std::sinh (drop / diodeSlope));
        };
        const auto size = std::abs (volts);
        const auto drop = solveIncreasing (inputFor, size, 0.0, 1.2);
        return std::copysign (softRail (12.0 * size + 11.0 * drop, 12.5), volts);
    }

    double keyVolts() const noexcept { return (note - lowestNote) / 12.0 * voltsPerOctave; }

    double cutoffHertz (const Settings1377& settings, double keyOctaves, double sweepVolts, double lfoVolts) const
    {
        // El teclado y el contorno entran por la misma resistencia: un voltio mueve lo mismo venga de donde venga [V]
        const auto sweepOctaves = sweepVolts / voltsPerOctave;
        const auto control = settings.keyboardShare * keyOctaves + (1.0 - settings.keyboardShare) * sweepOctaves;
        return std::exp2 (settings.cutoffOctaves + control + settings.vibratoOctaves * lfoVolts);
    }

    double filterAndAmplify (double mix, double resonance, double amperes, double couplingPart)
    {
        constexpr double inputShare = 10.0 / 6.2e3;                 // R28 y R104: 3,6 mV de triángulo [V]
        constexpr double amplifierShare = 39.0 / 27039.0;           // R47 y R48 [V]
        constexpr double loadOhms = 100.0e3;                        // R57 y R58 [V]
        inputOffset += couplingPart * (mix - inputOffset);
        const auto drive = (mix - inputOffset) * inputShare / pairVolts;
        const auto filtered = filterVolts * ladder.process (drive, resonance);
        const auto amplified = loadOhms * amperes * std::tanh (filtered * amplifierShare / pairVolts);
        outputVolts += outputPart * (amplified - outputVolts);
        return outputVolts;
    }

    void stopSound()
    {
        isSounding = false;
        drift.refresh();
        folder.reset();
        ladder.reset();
        inputOffset = 0.0;
        outputVolts = 0.0;
    }

    static constexpr double silentShare = 1.0e-5; // -100 dB
    static constexpr Turns noTurns {};

    int oversampling = 4;
    double fastRate = 192000.0;
    double outputPart = 1.0;
    double fullTail = 1.0;
    double note = lowestNote;
    bool isDown = false;
    bool isSounding = false;
    double inputOffset = 0.0;
    double outputVolts = 0.0;
    Tail tail = Tail::with (22.0e3); // R54 [V]
    Contour1377 amplitude;
    Contour1377 filter;
    Portamento portamento { 12.5 };
    Oscillator oscillator { Subharmonic::followsPulse };
    Folder folder;
    Ladder ladder;
    Drift drift;
};

//==============================================================================
// De los mandos del panel a los ajustes de las voces
class Circuit1377
{
public:
    using Voice = Voice1377;
    using Settings = Settings1377;
    using PerBlock = PerBlock1377;

    // Cadena de resistencias de 220 ohmios: gana la tecla más cercana al principio [C]
    static constexpr bool lowestKeyWins = true;

    // Lo máximo que da el amplificador: 237 µA por 100 k con A13 en su tope [C]
    static constexpr double largestVolts = 8.0;

    void prepare()
    {
        // En las grabaciones no asoma ningún resto de la octava grave: los dobladores se toman como perfectos [M] y las
        // octavas son un cambio de frecuencia
        straight.places = { -1.0, 1.0 };
        straight.values = { -Voice1377::triangleVolts, Voice1377::triangleVolts };
        straight.numSegments = 1;
        straight.updateSlopes();
    }

    void update (const Settings&) {}
    const BrokenLine& line() const noexcept { return straight; }

    static LfoLaw lfoLaw (const Controls& controls)
    {
        constexpr double farads = 1.0e-6;    // C14 [V]
        constexpr double swing = 56.0 / 100.0; // R35 y R38: el triángulo gira al 56 % de la salida del comparador [V]
        const auto ohms = 100.0e3 * (1.0 - clampedKnob (controls.lfoRate)) + 4.27e3;
        const auto fastHertz = 1.0 / (4.0 * swing * farads * ohms);
        LfoLaw law;
        law.hertz = controls.lfoIsFast ? fastHertz : fastHertz / 11.0; // R32 y R33 dividen la carga por 11 [C]
        law.triangleVolts = 12.5 * swing;
        law.squareVolts = 8.6;                                         // R39 cargada por los tres mandos [C]
        law.squareSeconds = 0.0027;                                    // y C16
        law.isSquare = controls.lfoIsSquare;
        law.lampIsOn = controls.lfoOn;
        return law;
    }

    static Settings settingsFor (const Controls& controls)
    {
        Settings settings;
        settings.level = outputLevel (controls);
        settings.cutoffOctaves = std::log2 (restCutoff (clampedKnob (controls.cutoff)));
        settings.keyboardShare = controls.filterContourOn ? 0.0 : 1.0;
        // El umbral de oscilación, a 7: ahí empieza la zona ГЕН. del panel [M]
        settings.resonance = 2.0 * taper (clampedKnob (controls.resonance)) / taper (0.7);
        settings.tuneOctaves = juce::jlimit (-1.0, 1.0, (double) controls.tune) * 14.0 * octavesPerAmpere / 1.0e6;
        setModulation (settings, controls);
        setWaves (settings, controls);
        setFolder (settings, clampedKnob (controls.harmonics));
        return settings;
    }

    static PerBlock perBlockFor (const Controls& controls, double sampleRate, double fastRate)
    {
        const auto seconds = 1.0 / sampleRate;
        PerBlock perBlock;
        perBlock.amplitude = Contour1377::ratesFor (controls.attack, controls.decay, controls.sustain, controls.release,
                                                    seconds);
        perBlock.filter = Contour1377::ratesFor (controls.filterAttack, controls.filterDecay, controls.filterSustain,
                                                 controls.filterRelease, seconds);
        perBlock.portamentoPart = Portamento::partFor (clampedKnob (controls.portamento), seconds);
        perBlock.registerOctaves = -2.0; // 32'
        if (controls.octaveUp1)
            perBlock.registerOctaves = -1.0;
        if (controls.octaveUp2)
            perBlock.registerOctaves = 0.0; // anula a +1 [V, pasaporte p. 16]
        perBlock.couplingPart = onePolePart (couplingHertz (controls), fastRate);
        return perBlock;
    }

private:
    // Nudo de control del convertidor exponencial: 215 ohmios
    static constexpr double octavesPerAmpere = 215.0 / octaveVolts;

    // Una onda en el nudo de mezcla: su tensión y la resistencia por la que llega [V]
    struct Source
    {
        bool isOn;
        double volts; // por voltio de la onda; el impulso, de pico
        double ohms;
    };

    static constexpr double mixLoadOhms = 6.2e3; // R104 [V]

    static std::array<Source, 4> sourcesFor (const Controls& controls)
    {
        constexpr double pulseShare = 3.9 / 18.9; // R95 y R101
        return { { { controls.triangle, 1.0, 3.3e3 },
                   { controls.saw, 1.0, 10.0e3 },
                   { controls.pulse, 12.5 * pulseShare, 15.0e3 * pulseShare },
                   { controls.harmonicsOn, 1.0, 3.4e3 } } };
    }

    static double sourceSiemens (const std::array<Source, 4>& sources)
    {
        auto total = 0.0;
        for (const auto& source : sources)
            if (source.isOn)
                total += 1.0 / source.ohms;
        return total;
    }

    // Suma pasiva: «pulsar varios botones promedia el sonido» (pasaporte, p. 16) [V]
    static void setWaves (Settings& settings, const Controls& controls)
    {
        const auto sources = sourcesFor (controls);
        const auto total = sourceSiemens (sources) + 1.0 / mixLoadOhms;
        const auto weight = [total] (const Source& source)
        {
            return source.isOn ? source.volts / source.ohms / total : 0.0;
        };
        settings.triangle = weight (sources[0]);
        settings.saw = weight (sources[1]);
        settings.pulse = weight (sources[2]);
        settings.folded = weight (sources[3]);
    }

    // C28 (1 µF) con R104 y las ondas pulsadas
    static double couplingHertz (const Controls& controls)
    {
        const auto total = sourceSiemens (sourcesFor (controls));
        const auto sourceOhms = total > 0.0 ? 1.0 / total : 3.3e3;
        return 1.0 / (juce::MathConstants<double>::twoPi * 1.0e-6 * (mixLoadOhms + sourceOhms));
    }

    static void setModulation (Settings& settings, const Controls& controls)
    {
        const auto width = clampedKnob (controls.pulseWidth);
        // De la cuadrada, a 0, a un impulso del 5 %, a 10. El sentido es del pasaporte [V]; el tope depende de dos
        // ajustes internos [E]
        settings.thresholdVolts = -0.9 * Voice1377::triangleVolts * width;
        if (! controls.lfoOn)
            return; // S3 conecta las tres modulaciones a la vez [V]

        settings.frequencyOctaves = taper (clampedKnob (controls.frequencyModulation)) * octavesPerAmpere / 100.0e3;
        const auto vibrato = clampedKnob (controls.filterVibrato);
        settings.vibratoOctaves = vibrato / (1.0 + wiperShare (vibrato)) / Voice1377::voltsPerOctave;

        // La modulación entra por la resistencia del mando СКВАЖНОСТЬ: con el impulso estrecho casi no hace nada [C].
        // R105 se elige al ajustar: 22 k para que un triángulo a tope no apague la cuadrada [E]
        const auto depth = clampedKnob (controls.pulseModulation);
        const auto wiperOhms = 100.0e3 * (1.0 - width) * (100.0e3 * width + 180.0e3) / 280.0e3 + 2.5e3;
        const auto seriesOhms = 100.0e3 + 100.0e3 * wiperShare (depth);
        settings.pulseModulation = depth * 100.0 / 122.0 * wiperOhms / (wiperOhms + seriesOhms);
    }

    // Mando ГАРМОНИКИ: 100 k con 10 k a masa desde el contorno de amplitud, y 15 k al par [V]
    static void setFolder (Settings& settings, double amount)
    {
        const auto lowerOhms = 10.0e3 + 100.0e3 * amount;
        const auto totalOhms = 110.0e3;
        const auto tail = Tail::with (15.0e3 + lowerOhms * (totalOhms - lowerOhms) / totalOhms);
        settings.foldShare = lowerOhms / totalOhms;
        settings.foldShift = tail.shiftVolts;
        settings.foldScale = 27.0e3 * tail.scale; // R66 y R68
    }

    // Mando НАСТРОЙКА del filtro, en Hz con la tecla más grave o el contorno a 0: 100 k de ley В al revés y 0,91 k, que
    // dan un margen de 111 a 1 [C]. Abajo, 100 Hz: el ajuste R33 no se conoce y se toma la nota «Fн = 100 Гц» del plano
    // de la 1387 [E]
    static double restCutoff (double position)
    {
        constexpr double fixedOhms = 0.91e3;
        constexpr double potOhms = 100.0e3;
        constexpr double lowestHertz = 100.0;
        return lowestHertz * (fixedOhms + potOhms) / (fixedOhms + potOhms * taper (1.0 - position));
    }

    // Mando УРОВЕНЬ, 20 k de ley В, con 10 k en serie y 10 k a masa [V]
    static double outputLevel (const Controls& controls)
    {
        if (! controls.outputOn)
            return 0.0;
        const auto position = taper (clampedKnob (controls.level));
        return 10.0 * position / (20.0 + 20.0 * wiperShare (position));
    }

    BrokenLine straight;
};
} // namespace Alisa
