// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, en su sitio, dentro de la misma unidad de compilación; usa las declaraciones previas
// (JUCE, Params, Ladder y polyBlep de Dsp/, KoniTuning, MinimoogLaw de Layout.h). No es una cabecera independiente.
#pragma once

//==============================================================================
// Minimoog Model D (Moog, 1970-1981): monofónico, 3 VCO, ruido blanco/rosa, entrada externa, mezclador que satura la entrada
// del filtro, escalera de transistores de 4 polos, dos contornos ADS(D), prioridad de la nota más grave y disparo único.
// Tres modelos (mmModel), con los esquemas del manual de servicio (SM, 46 p.) y los planos de R. A. Moog Co.; todo el cálculo
// en User/Minimoog/RESEARCH.md §11-13:
//   Model D (1978): placa de osciladores "D" desde el n.º de serie 10175 (SM fig. 9-2), uA726 termostatizado, sumador de
//     CV común (IC1A); filtro y VCA fig. 9-11; contornos y teclado fig. 9-7; ruido fig. 9-8.
//   Model D (1970): placa antigua (SM fig. 9-3) y planos de 1970-71 (filtro DWG 1446, contornos DWG 1437, teclado DWG 1436,
//     formas DWG 1448): un 741 por oscilador para sumar el CV (TUNE, rueda, modulación con resistencias propias del 1 %:
//     los intervalos no se mantienen exactos al doblar o modular), CA3046 sin termostato, ruido al mezclador por 12 kΩ,
//     realimentación del filtro por 150 Ω, un solo FET de glide (subida = bajada).
//   Model C (prototipo de 1970): no hay esquemas; su circuito se toma igual al del Model D (1970) [supuesto]. Cambia el panel.
// Unidades: los osciladores en unidades de 1,75 V (sierra y triángulo ±1, rectángulo 0 / -2); la entrada de la escalera en
// unidades de 2·VT (51,4 mV a 25 °C), donde el par diferencial Q29/Q30 da tanh(x - k·y) (Stinchcombe 2008, ec. 7).
// Sin sobremuestreo ni latencia (principio 6): la no linealidad de la escalera se calcula a la frecuencia del proyecto.
// Poly (mmPoly, apagado por defecto; el aparato es monofónico): hasta kMaxVoices voces completas (struct Voice: 3 osciladores,
// escalera, contornos, glide y deriva propios) con los mismos mandos; ruido, entrada externa, A-440 y VOLUME, comunes. En Mono
// suena solo la voz 0, con las mismas operaciones en el mismo orden que antes de Poly (render idéntico).
// [E] = estimación: el dato no está en las fuentes (cada una dice su supuesto).

struct MinimoogEngine
{
    // Aleatoriedad reproducible (Dsp/RandomClock.h): deriva, ruido y tolerancias del 1 % de la placa de 1970. La voz 0 toma
    // las suyas de rng, como antes de Poly (en Mono la secuencia de ruido y deriva no cambia); las voces de Poly, de otro
    // generador con la misma semilla
    void reseed (juce::int64 seed)
    {
        rng.setSeed (seed);
        juce::Random polyRng (seed ^ 0x504f4c59); // "POLY"
        for (size_t v = 0; v < tolerance.size(); ++v)
            for (auto& s : tolerance[v])
                s = 1.0 + 0.01 * (2.0 * (v == 0 ? rng : polyRng).nextDouble() - 1.0); // resistencias del 1 % (placa antigua) [E: uniforme]
    }

    void prepare (double sr)
    {
        sampleRate = sr;
        const auto twoPi = juce::MathConstants<double>::twoPi;
        // Ruido rosa (placa 3, fig. 9-8): R16 10 kΩ en serie y dos derivaciones a masa, C3 0,12 µF + R8 3,3 kΩ y C2 0,033 µF +
        // R13 220 Ω. Con a = R8·C3 y b = R13·C2: H(s) = (1 + s(a+b) + s²ab) / (1 + s(a + b + R16(C2+C3)) + s²(ab + R16(a·C2 + b·C3))),
        // ganancia 1 en continua y -3,11 dB/oct de media entre 20 Hz y 20 kHz (calculado). Transformación bilineal
        {
            const double R = 10.0e3, C3 = 0.12e-6, C2 = 0.033e-6, a = 3.3e3 * C3, b = 220.0 * C2;
            const double n0 = 1.0, n1 = a + b, n2 = a * b;
            const double d0 = 1.0, d1 = a + b + R * (C2 + C3), d2 = a * b + R * (a * C2 + b * C3);
            const auto K = 2.0 * sr, K2 = K * K;
            const auto A0 = d0 + d1 * K + d2 * K2;
            pinkB = { (n0 + n1 * K + n2 * K2) / A0, (2.0 * n0 - 2.0 * n2 * K2) / A0, (n0 - n1 * K + n2 * K2) / A0 };
            pinkA = { (2.0 * d0 - 2.0 * d2 * K2) / A0, (d0 - d1 * K + d2 * K2) / A0 };
        }
        // Ruido rojo, fuente de modulación con PINK elegido: R12 10 kΩ + C7 0,15 µF, polo en 106 Hz (calculado). Su entrada,
        // el ruido blanco [E: el esquema no lo deja claro]
        redCoef = 1.0 - std::exp (-twoPi * 106.1 / sr);
        // Salida de la escalera al amplificador de recuperación: C5 y C1 0,22 µF con R31 y R38 47 kΩ, dos paso altos de 15,4 Hz
        hpCoef = std::exp (-twoPi * 15.39 / sr);
        // Deriva: ruido filtrado a 0,05 Hz [E], normalizado a valor eficaz 1 (varianza de un polo: σ²·c / (2 - c))
        driftCoef = 1.0 - std::exp (-twoPi * 0.05 / sr);
        driftNorm = 1.0 / (std::sqrt (1.0 / 3.0) * std::sqrt (driftCoef / (2.0 - driftCoef)));
        // Ruido de modulación a valor eficaz 0,5 (en unidades de 1,75 V) [E]: energía de la respuesta al impulso de cada filtro
        reset();
        double ePink = 0.0, eRed = 0.0;
        for (int i = 0; i < (int) (0.5 * sr); ++i)
        {
            const auto x = i == 0 ? 1.0 : 0.0;
            const auto p = pinkStep (x), r = redStep (x);
            ePink += p * p; eRed += r * r;
        }
        pinkModGain = 0.5 / std::sqrt (ePink / 3.0);
        redModGain = 0.5 / std::sqrt (eRed / 3.0);
        reset();
    }

    void reset()
    {
        numHeld = 0;
        for (auto& v : voices)
            v.reset();
        pinkX = pinkY = {};
        redY = 0.0;
        a440Phase = 0.0;
        lastOut = 0.0;
    }

    // input: la entrada de audio en mono (Input Gain ya aplicado), una muestra por muestra; nullptr = silencio
    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Params& p, const float* input)
    {
        const auto numSamples = out.getNumSamples();
        auto midiIt = midi.cbegin();
        for (int start = 0; start < numSamples; start += kChunk)
        {
            const auto n = std::min (kChunk, numSamples - start);
            readControls (p); // mandos una vez por trozo de 32 muestras (0,7 ms a 44,1 kHz)
            for (int i = 0; i < n; ++i)
            {
                for (; midiIt != midi.cend() && (*midiIt).samplePosition <= start + i; ++midiIt)
                    handleMidi ((*midiIt).getMessage());
                const auto y = (float) sample (p, input != nullptr ? (double) input[start + i] : 0.0);
                for (int ch = 0; ch < out.getNumChannels(); ++ch)
                    out.addSample (ch, start + i, y);
            }
        }
        overloadOut.store (overloadHold > 0.0 ? 1.0f : 0.0f, std::memory_order_relaxed);
    }

    // Lámpara OVERLOAD del preamplificador externo (para el panel): 1 mientras la señal pasa del umbral, con retención
    std::atomic<float> overloadOut { 0.0f };

private:
    static constexpr int kChunk = 32;
    // Niveles de mezcla (fig. 9-2, 9-16, tabla 7-3): cada fuente -> VOLUME 25 kΩ lineal (cursor) -> 33 kΩ -> nodo de 470 Ω
    // (R54) a la base de Q29. Un oscilador a 10: 1,75 V · 470 / 33 470 = 24,6 mV = 0,478 · 2VT (calculado)
    static constexpr double kPot = 25.0e3, kSeries = 33.0e3 + 470.0, kNode = 470.0, kTwoVt = 2.0 * 0.0257;
    static constexpr double kOscVolts = 1.75;
    // Ruido de audio: valor eficaz del generador [E: el SM da -5 ±3 dB en la salida sin referencia clara]
    static constexpr double kNoiseVolts = 0.5;
    // Preamplificador externo (circuito 12): ganancia 1 + R61 / (R63 + R62) = 101 (calculado; el texto del SM dice 200),
    // raíles de ±10 V: recorte suave en ±8,5 V [E]; lámpara a 1,2 V de pico (SM:L501-508). Su salida, al nodo por 33 kΩ [E]
    static constexpr double kPreGain = 101.0, kPreRail = 8.5, kOverload = 1.2;
    // Salida: escala del amplificador de recuperación a la salida HIGH (0,5 V típicos, SM:L360) [E: 1 unidad de 2VT -> 1 V]
    static constexpr double kOutVolts = 1.0;
    // Modulación (SM §5.18-5.19): con la rueda MOD a fondo y la cuadrada lenta de Osc 3 (recorrido de 2 unidades), el tono
    // se mueve de 13 a 23 semitonos (se toma 18: 9 st por unidad) y el corte de 440 Hz a >= 2,4 kHz (2,45 oct: 1,225 por unidad)
    static constexpr double kOscModSt = 9.0, kFilterModOct = 1.225;
    // AMOUNT OF CONTOUR a fondo: 440 Hz -> 35 kHz ±10 kHz en la calibración (SM §5.14) = 6,3 oct. La especificación dice
    // 0-4 oct: contradictorio; se usa la calibración, que es una medida del aparato
    static constexpr double kContourOct = 6.31;

    struct Env
    {
        int stage = 0;       // 0 parado, 1 ataque, 2 decay hacia el sustain, 3 caída final
        double level = 0.0;  // 1 = pico (5 V)
    };

    // Una voz: lo que en el aparato es único (osciladores, escalera, contornos, glide) y en Poly se repite por voz
    struct Voice
    {
        std::array<double, 3> phase {}, drift {};
        double osc3Mod = 0.0, keyNote = 60.0, glideNote = -1.0;
        bool gate = false, wasGate = false;
        int note = -1;          // Poly: tecla que la ocupa (-1 ninguna)
        juce::uint32 age = 0;   // Poly: orden de llegada (se roba la más antigua)
        Env fEnv, lEnv;
        Ladder ladder;
        double hp1 = 0.0, hp2 = 0.0, hpIn1 = 0.0, hpIn2 = 0.0;

        void reset()
        {
            gate = wasGate = false;
            note = -1;
            phase = {};
            drift = {};
            osc3Mod = 0.0;
            glideNote = -1.0;
            fEnv = {}; lEnv = {};
            ladder.reset();
            hp1 = hp2 = hpIn1 = hpIn2 = 0.0;
        }
        bool active() const { return gate || wasGate || lEnv.stage != 0; }
    };
    static constexpr int kMaxVoices = 16; // tope de mmVoices

    // Bus de Poly [E: supuesto de diseño, como el del VL-1]: las voces se suman como en el mezclador de un polifónico analógico,
    // lineal hasta kBusKnee y por encima una rodilla tanh hacia kBusLimit, sin escalón (pendiente 1 en la rodilla). Una voz
    // con los mandos por defecto da 0,49 unidades de pico (medido: -4,2 dBFS a la salida, con VOLUME 8 y el nivel fijo de
    // +4 dB): rodilla en unas 2 voces y tope en unas 4, la regla del VL-1 (2 y 4 veces el pico de una nota)
    static constexpr double kBusKnee = 1.0, kBusLimit = 2.0;
    static double polyBus (double y)
    {
        const auto a = std::abs (y);
        if (a <= kBusKnee) return y;
        return std::copysign (kBusKnee + (kBusLimit - kBusKnee) * std::tanh ((a - kBusKnee) / (kBusLimit - kBusKnee)), y);
    }

    // Lo que depende de los mandos, una vez por trozo
    struct Controls
    {
        int model = 1;
        bool old = true;                    // placa antigua: Model D (1970) y Model C
        std::array<double, 3> rangeOct {}, freqSt {}, vol {};
        std::array<int, 3> wave {};
        std::array<bool, 3> on {};
        double tuneSt = 0.0, glideCoef = 1.0, modMix = 0.0, wheel = 0.0, cutoffOct = 0.0, k = 0.0, contour = 0.0, track = 0.0;
        double fAttack = 1.0, fDecay = 1.0, fSustain = 0.0, lAttack = 1.0, lDecay = 1.0, lSustain = 1.0, release = 1.0;
        double ext = 0.0, noise = 0.0, volume = 0.0, driftOct = 0.0;
        bool oscMod = false, osc3Kbd = true, filterMod = false, extOn = false, noiseOn = false, pink = false, decayOn = false;
        bool feedback = false, a440 = false;
    } c;

    static double coefFor (double tau, double sr) { return 1.0 - std::exp (-1.0 / (std::max (1.0e-5, tau) * sr)); }

    // Corriente que entra al nodo desde una fuente por el VOLUME (25 kΩ lineal, cursor x) y la resistencia de suma R: el
    // potenciómetro visto desde el cursor vale 25k·x(1-x). Devuelve la tensión en la base de Q29 por voltio de la fuente
    static double mixGain (double dial, double series)
    {
        const auto x = juce::jlimit (0.0, 1.0, dial / 10.0);
        return kNode * x / (series + kPot * x * (1.0 - x));
    }

    void readControls (const Params& p)
    {
        const auto sr = sampleRate;
        // Poly: al cambiar de modo, las notas que suenan se sueltan con su caída (sin corte seco) y ya no reciben teclas
        if (const auto poly = p.mmPoly->load() > 0.5f; poly != polyOn)
        {
            polyOn = poly;
            numHeld = 0;
            for (auto& v : voices)
            {
                v.gate = false;
                v.note = -1;
            }
        }
        // Voices: las que usa Poly; al bajarlo, las que sobran se sueltan y terminan su caída
        if (const auto n = polyOn ? juce::jlimit (2, kMaxVoices, (int) p.mmVoices->load()) : 1; n != activeVoices)
        {
            for (auto k = (size_t) n; k < voices.size(); ++k)
            {
                voices[k].gate = false;
                voices[k].note = -1;
            }
            activeVoices = n;
        }
        c.model = juce::jlimit (0, 2, (int) p.mmModel->load());
        c.old = c.model < 2;
        static constexpr double rangeOct[6] = { -4.0, -2.0, -1.0, 0.0, 1.0, 2.0 }; // LO, 32', 16', 8', 4', 2'
        std::atomic<float>* ranges[3] = { p.mmRange1, p.mmRange2, p.mmRange3 };
        std::atomic<float>* waves[3] = { p.mmWave1, p.mmWave2, p.mmWave3 };
        std::atomic<float>* vols[3] = { p.mmVol1, p.mmVol2, p.mmVol3 };
        std::atomic<float>* ons[3] = { p.mmOn1, p.mmOn2, p.mmOn3 };
        for (int o = 0; o < 3; ++o)
        {
            c.rangeOct[(size_t) o] = rangeOct[juce::jlimit (0, 5, (int) ranges[o]->load())];
            c.wave[(size_t) o] = juce::jlimit (0, 5, (int) waves[o]->load());
            c.vol[(size_t) o] = mixGain (vols[o]->load(), kSeries) * kOscVolts / kTwoVt;
            c.on[(size_t) o] = ons[o]->load() > 0.5f;
        }
        c.osc3Kbd = p.mmOsc3Ctrl->load() > 0.5f;
        c.freqSt = { 0.0, (double) p.mmFreq2->load(),
                     (double) p.mmFreq3->load() * (c.osc3Kbd ? 1.0 : MinimoogLaw::osc3FreeRange / MinimoogLaw::freqRange) };
        // TUNE se suma a la afinación fina global
        c.tuneSt = (double) p.mmTune->load() + p.fineTune->load() / 100.0;
        // GLIDE (interruptor del controlador izquierdo): apagado, solo los 330 Ω de R61 sobre 1 µF (0,33 ms)
        c.glideCoef = coefFor (p.mmGlideOn->load() > 0.5f ? MinimoogLaw::glideTau (p.mmGlide->load()) : 330.0e-6, sr);
        c.modMix = juce::jlimit (0.0, 1.0, p.mmModMix->load() / 10.0);
        // Rueda MOD: potenciómetro de 50 kΩ audio (R1402, tabla 7-3)
        c.wheel = MinimoogLaw::audioTaper (p.modWheel.load());
        c.oscMod = p.mmOscMod->load() > 0.5f;
        c.filterMod = p.mmFilterMod->load() > 0.5f;
        c.cutoffOct = (double) p.mmCutoff->load() + 1.1;
        // Seguimiento de teclado: R53 300k y R54 150k -> 1/3 y 2/3; los dos, 1 oct/oct (§11.6)
        c.track = (p.mmKbd1->load() > 0.5f ? 1.0 / 3.0 : 0.0) + (p.mmKbd2->load() > 0.5f ? 2.0 / 3.0 : 0.0);
        // EMPHASIS: R14 50 kΩ audio inverso en serie con la realimentación (fig. 9-11): fracción (Rb + a) / (Rb + 1 kΩ + R14),
        // Rb = R76 330 Ω (D) o R608 150 Ω (1970), a = parte de REGEN CAL (1 kΩ) bajo el cursor, 500 Ω [E]. La calibración (SM
        // §5.12) fija el umbral de autooscilación entre 7,5 y 8,0 del dial: el lazo se normaliza para que k = 4 en 7,75
        {
            const auto rb = c.old ? 150.0 : 330.0, a = 500.0;
            const auto fraction = [rb, a] (double dial) { return (rb + a) / (rb + 1000.0 + 50.0e3 * MinimoogLaw::audioTaper (1.0 - dial / 10.0)); };
            c.k = 4.0 * fraction (p.mmEmphasis->load()) / fraction (7.75);
        }
        // AMOUNT OF CONTOUR y SUSTAIN: 5 kΩ lineales (tabla 7-3)
        c.contour = p.mmContour->load() / 10.0 * kContourOct;
        c.fAttack = coefFor (MinimoogLaw::contourTau (p.mmFAttack->load()), sr);
        c.fDecay = coefFor (MinimoogLaw::contourTau (p.mmFDecay->load()), sr);
        c.fSustain = p.mmFSustain->load() / 10.0;
        c.lAttack = coefFor (MinimoogLaw::contourTau (p.mmLAttack->load()), sr);
        c.lDecay = coefFor (MinimoogLaw::contourTau (p.mmLDecay->load()), sr);
        c.lSustain = p.mmLSustain->load() / 10.0;
        // DECAY (controlador izquierdo): encendido, al soltar cae con el mismo mando DECAY de cada contorno; apagado, Q12 descarga
        // el condensador por 1,5 kΩ (CR7): τ = 1,5 kΩ · 10 µF = 15 ms (SM:L1162-1173)
        c.decayOn = p.mmDecayOn->load() > 0.5f;
        c.release = coefFor (1.5e3 * 10.0e-6, sr);
        // EXTERNAL INPUT VOLUME: 1 MΩ audio a la entrada del preamplificador (R9)
        c.ext = MinimoogLaw::audioTaper (p.mmExt->load() / 10.0);
        c.extOn = p.mmExtOn->load() > 0.5f;
        c.feedback = p.mmFeedback->load() > 0.5f;
        // Ruido al nodo por 11 kΩ (D, R48 del panel) o 12 kΩ (1970, DWG 1446): +9,3 / +8,6 dB respecto a un oscilador
        c.noise = mixGain (p.mmNoise->load(), (c.old ? 12.0e3 : 11.0e3) + kNode) / kTwoVt;
        c.noiseOn = p.mmNoiseOn->load() > 0.5f;
        c.pink = (int) p.mmNoiseColor->load() == 1;
        // VOLUME de salida: 5 kΩ lineal [E: sin carga] y MAIN OUTPUT
        c.volume = p.mmMainOn->load() > 0.5f ? p.mmVolume->load() / 10.0 : 0.0;
        c.a440 = p.mmA440->load() > 0.5f;
        // Deriva [E]: la especificación da una estabilidad mejor que 0,25 % (±4,3 ct) a corto plazo; con el termostato de la
        // placa D se toma 1,5 ct eficaces y 4 ct sin él (1970)
        c.driftOct = (double) p.mmDrift->load() * (c.old ? 4.0 : 1.5) / 1200.0;
    }

    void handleMidi (const juce::MidiMessage& m)
    {
        if (polyOn)
        {
            polyMidi (m);
            return;
        }
        if (m.isNoteOn())
        {
            if (numHeld < (int) held.size())
                held[(size_t) numHeld++] = m.getNoteNumber();
        }
        else if (m.isNoteOff())
        {
            int j = 0;
            for (int k = 0; k < numHeld; ++k)
                if (held[(size_t) k] != m.getNoteNumber()) held[(size_t) j++] = held[(size_t) k];
            numHeld = j;
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            numHeld = 0;
            if (m.isAllSoundOff()) reset();
        }
    }

    // Poly: una voz por tecla. Tecla ya sonando: esa misma voz; si no, una voz en silencio; si no hay, la soltada más antigua
    // y, si todas están pulsadas, la más antigua (robo: su contorno vuelve a atacar desde el nivel en que esté). Solo las
    // activeVoices primeras
    void polyMidi (const juce::MidiMessage& m)
    {
        if (m.isNoteOn())
        {
            const auto note = m.getNoteNumber();
            Voice* target = nullptr;
            for (int k = 0; k < activeVoices && target == nullptr; ++k)
                if (voices[(size_t) k].gate && voices[(size_t) k].note == note) target = &voices[(size_t) k];
            if (target != nullptr)
                return;
            for (int k = 0; k < activeVoices && target == nullptr; ++k)
                if (! voices[(size_t) k].active()) target = &voices[(size_t) k];
            if (target == nullptr)
                for (const auto released : { true, false })
                {
                    for (int k = 0; k < activeVoices; ++k)
                    {
                        auto& v = voices[(size_t) k];
                        if ((! released || ! v.gate) && (target == nullptr || v.age < target->age)) target = &v;
                    }
                    if (target != nullptr) break;
                }
            target->note = note;
            target->gate = true;
            target->wasGate = false; // flanco de disparo: los contornos atacan desde su nivel actual
            target->age = ++ageCounter;
        }
        else if (m.isNoteOff())
        {
            for (auto& v : voices)
                if (v.gate && v.note == m.getNoteNumber())
                {
                    v.gate = false;
                    v.note = -1;
                }
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            for (auto& v : voices)
            {
                v.gate = false;
                v.note = -1;
            }
            if (m.isAllSoundOff()) reset();
        }
    }

    // Contorno (placa 2): el ataque carga hacia +9,3 V y conmuta al decay en 5 V (pico = 1); el decay va hacia el sustain; al
    // soltar, hacia 0 con el DECAY (interruptor encendido) o con los 15 ms de Q12
    void envStep (Env& e, double attack, double decay, double sustain)
    {
        switch (e.stage)
        {
            case 1: e.level += attack * (MinimoogLaw::attackTarget - e.level); if (e.level >= 1.0) { e.level = 1.0; e.stage = 2; } break;
            case 2: e.level += decay * (sustain - e.level); break;
            case 3: e.level += (c.decayOn ? decay : c.release) * (0.0 - e.level); if (e.level < 1.0e-6) { e.level = 0.0; e.stage = 0; } break;
            default: break;
        }
    }

    double pinkStep (double x)
    {
        const auto y = pinkB[0] * x + pinkB[1] * pinkX[0] + pinkB[2] * pinkX[1] - pinkA[0] * pinkY[0] - pinkA[1] * pinkY[1];
        pinkX = { x, pinkX[0] }; pinkY = { y, pinkY[0] };
        return y;
    }
    double redStep (double x) { redY += redCoef * (x - redY); return redY; }

    // Una forma del oscilador o en unidades de 1,75 V, para el mezclador (sin continua: el mezclador acopla en alterna) y,
    // si mod != nullptr, el valor para la modulación (acoplada en continua e invertida por el amplificador Q7/Q17/Q18)
    double wave (int o, double ph, double dt, double* mod) const
    {
        const auto saw = 2.0 * ph - 1.0 - (double) polyBlep (ph, dt);
        // Triángulo: la sierra plegada (mínimo en su salto). Forma medida en dos Model D (OscillatorCore.h, TriShape): redondeo
        // r = 0,29 / 0,52 y asimetría a = 0,115 / 0,105; se toma r = 0,40, a = 0,11 (D) y r = 0,55 en la placa antigua, que lo
        // pliega con transistores (Q1/Q2) [E]
        const auto tri = [this, ph]
        {
            const auto x = 1.0 - 2.0 * std::abs (2.0 * ph - 1.0);
            const auto r = c.old ? 0.55 : 0.40, a = 0.11;
            const auto m = (1.0 - r) * (1.0 - r) / 3.0 + 0.5 * r * r + 8.0 * r * (1.0 - r) / (juce::MathConstants<double>::pi * juce::MathConstants<double>::pi);
            const auto y = (1.0 - r) * x + r * std::sin (juce::MathConstants<double>::halfPi * x);
            return y + a * (y * y - m);
        };
        // Rectángulo 0 / -3,5 V: alto (0 V) durante la fracción d; anchos 50 / 29 / 15 % (divisor 1,5k / 1k / 7,5k a -10 V).
        // Model D (1978): medidos en dos aparatos (vídeo de YouTube CD89Mt1TRnU, 24:25-25:40, Do3 y Do4; ajuste de h2..h12 al
        // espectro de un pulso, User/Minimoog/fit_duty.py): cuadrada 48,3-49,0 % en los dos (pares a -24/-30 dB; el ideal no
        // tiene), ancho 29-30 %, estrecho 17,8-18,3 % (un aparato; el otro, toma dudosa). Se toman 48,6 / 29 / 18 %. La placa
        // antigua conserva los del divisor (sin medidas)
        const auto rect = [ph, dt] (double d)
        {
            const auto sq = (ph < d ? 1.0 : -1.0) + (double) polyBlep (ph, dt) - (double) polyBlep (std::fmod (ph + 1.0 - d, 1.0), dt);
            return -(sq + 1.0); // 0 .. -2
        };
        double v = 0.0, d = -1.0;
        switch (c.wave[(size_t) o])
        {
            case 0:  v = tri(); break;
            case 1:  v = o == 2 ? -saw : 0.825 * tri() + 0.175 * saw; break; // Osc 3: sierra invertida; Osc 1 y 2: tri-saw (10k / 47k)
            case 2:  v = saw; break;
            case 3:  d = c.old ? 0.50 : 0.486; break;
            case 4:  d = 0.29; break;
            default: d = c.old ? 0.15 : 0.18; break;
        }
        if (d > 0.0)
        {
            const auto r = rect (d);
            if (mod != nullptr) *mod = -r;      // 0 .. +2
            return r + 2.0 * d;                 // sin continua
        }
        if (mod != nullptr) *mod = -v;
        return v;
    }

    double sample (const Params& p, double input)
    {
        // Teclado (Mono): prioridad de la más grave (la cadena de resistencias fija la tensión de la tecla más baja) y disparo
        // único (el bus de disparo sigue alto mientras quede una tecla: los contornos se rearman al soltarlas todas). Sin
        // teclas, el muestreo y retención conserva la última tensión. Poly: cada voz, su tecla (polyMidi)
        // Afinación del proyecto (Scala / MTS-ESP): la nota pasa a una "nota virtual" con su desviación, antes del glide
        if (! polyOn)
        {
            auto& v = voices[0];
            v.gate = numHeld > 0;
            if (v.gate)
            {
                int lo = 128;
                for (int k = 0; k < numHeld; ++k) lo = std::min (lo, held[(size_t) k]);
                v.keyNote = lo + 12.0 * std::log2 (KoniTuning::ratio (lo));
            }
        }
        else
            for (auto& v : voices)
                if (v.gate)
                    v.keyNote = v.note + 12.0 * std::log2 (KoniTuning::ratio (v.note));

        // Ruido común a todas las voces: fuente de modulación rosa (con WHITE elegido) o rojo (con PINK) y ruido de audio
        const auto white = 2.0 * rng.nextDouble() - 1.0;
        const auto pink = pinkStep (white), red = redStep (white);
        const auto noiseMod = c.pink ? red * redModGain : pink * pinkModGain;
        const auto bendSt = (double) p.pitchBend.load();
        // Entrada externa (común): la del proyecto o, con Output Feedback, la propia salida (el cable de la salida a EXT. INPUT)
        double ext = 0.0;
        {
            auto pre = kPreGain * c.ext * (c.feedback ? lastOut : input);
            pre = kPreRail * std::tanh (pre / kPreRail);
            if (std::abs (pre) > kOverload) overloadHold = 0.1 * sampleRate; // retención de la lámpara (CR14) [E: 0,1 s]
            else if (overloadHold > 0.0) overloadHold -= 1.0;
            if (c.extOn)
                ext = pre * kNode / kSeries / kTwoVt;
        }

        // Mono: la voz 0 siempre (como antes de Poly); el resto solo mientras acaba su caída tras pasar de Poly a Mono.
        // Poly: las voces con nota o en caída, sumadas por el bus
        double out = 0.0;
        for (int k = 0; k < kMaxVoices; ++k)
            if ((k == 0 && ! polyOn) || voices[(size_t) k].active())
                out += voiceSample (voices[(size_t) k], k, white, pink, noiseMod, bendSt, ext);
        if (polyOn)
            out = polyBus (out);
        auto v = out;
        // A-440: oscilador de puente de Wien, seno de 440 Hz a -8 dB (SM:L2797-2811) respecto a la salida típica de 0,5 V [E],
        // inyectado en el VCA: suena sin tocar ninguna tecla
        if (c.a440)
        {
            a440Phase += 440.0 / sampleRate; a440Phase -= std::floor (a440Phase);
            v += 0.5 * 0.398 * std::sin (juce::MathConstants<double>::twoPi * a440Phase);
        }
        v *= c.volume;
        lastOut = v;
        return v;
    }

    // Una voz, hasta la salida de su VCA
    double voiceSample (Voice& vc, int index, double white, double pink, double noiseMod, double bendSt, double ext)
    {
        const auto wasGate = vc.wasGate;
        vc.wasGate = vc.gate;
        if (vc.gate && ! wasGate)
            vc.fEnv.stage = vc.lEnv.stage = 1; // desde el nivel en que esté (el condensador no se descarga al redisparar)
        if (! vc.gate && wasGate)
            for (auto* e : { &vc.fEnv, &vc.lEnv })
                if (e->stage != 0) e->stage = 3;
        // Glide (C6 1 µF por el mando GLIDE): RC exponencial sobre la tensión del teclado, igual al subir y al bajar (placa
        // antigua: un solo FET; la D tiene dos FET, subida y bajada, con valores iguales en el esquema)
        if (vc.glideNote < 0.0) vc.glideNote = vc.keyNote;
        vc.glideNote += c.glideCoef * (vc.keyNote - vc.glideNote);
        const auto glideNote = vc.glideNote;

        // Fuentes de modulación: Osc 3 (su valor de la muestra anterior) y el ruido, mezclados por MODULATION MIX (0 = Osc 3,
        // 10 = ruido; panorámica lineal [E]) y escalados por la rueda MOD
        const auto modAmount = c.wheel * ((1.0 - c.modMix) * vc.osc3Mod + c.modMix * noiseMod);
        const auto oscModOct = c.oscMod ? modAmount * kOscModSt / 12.0 : 0.0;

        // Osciladores. CV en octavas respecto a A4 = 440 Hz con 8'; LO es 32' menos 2 oct (con Osc 3 libre y FREQUENCY al
        // mínimo da clics cada 2-5 s, SM:L3191-3205)
        auto& phase = vc.phase;
        auto& drift = vc.drift;
        double mix = 0.0;
        for (int o = 0; o < 3; ++o)
        {
            drift[(size_t) o] += driftCoef * ((2.0 * rng.nextDouble() - 1.0) - drift[(size_t) o]);
            const auto free3 = o == 2 && ! c.osc3Kbd;
            // Placa antigua: cada oscilador suma TUNE, rueda y modulación con sus propias resistencias (1 %): tolerance
            const auto tol = c.old ? tolerance[(size_t) index][(size_t) o] : 1.0;
            // Osc 3 sin teclado: queda en 0 V (la tecla más grave, F1 a 8'); en la placa antigua pierde también la rueda y la
            // modulación (SM §2.13); en la D las conserva (sumador común)
            const auto note = free3 ? 29.0 : glideNote;
            const auto perOsc = (free3 && c.old) ? c.tuneSt / 12.0 : tol * ((c.tuneSt + bendSt) / 12.0 + oscModOct);
            const auto cv = (note - 69.0) / 12.0 + c.rangeOct[(size_t) o] + c.freqSt[(size_t) o] / 12.0 + perOsc
                          + c.driftOct * driftNorm * drift[(size_t) o];
            const auto dt = std::min (0.49, 440.0 * std::exp2 (cv) / sampleRate);
            double mod = 0.0;
            const auto v = wave (o, phase[(size_t) o], dt, o == 2 ? &mod : nullptr);
            phase[(size_t) o] += dt;
            phase[(size_t) o] -= std::floor (phase[(size_t) o]);
            if (o == 2) vc.osc3Mod = mod; // el interruptor de audio de Osc 3 no afecta a la modulación (OM:L500-501)
            if (c.on[(size_t) o])
                mix += v * c.vol[(size_t) o];
        }
        // Ruido de audio: blanco o rosa
        if (c.noiseOn)
            mix += (c.pink ? pink : white) * kNoiseVolts * std::sqrt (3.0) * c.noise;
        // Entrada externa (calculada una vez para todas las voces en sample)
        if (c.extOn)
            mix += ext;

        // Ruido propio de la entrada de la escalera (par Q29/Q30): sin él, una escalera ideal sin señal no autooscila nunca. Unos
        // nV/√Hz en 20 kHz dan del orden de 1 µV = 2e-5 · 2VT [E]: a -94 dB de un oscilador a 10, inaudible
        mix += 2.0e-5 * white;

        // Contornos
        auto& fEnv = vc.fEnv;
        auto& lEnv = vc.lEnv;
        envStep (fEnv, c.fAttack, c.fDecay, c.fSustain);
        envStep (lEnv, c.lAttack, c.lDecay, c.lSustain);

        // Corte en octavas: mando + teclado (desde la tecla más grave, 0 V) + contorno + modulación
        const auto modFilter = c.filterMod ? modAmount * kFilterModOct : 0.0;
        const auto fc = std::clamp (440.0 * std::exp2 (c.cutoffOct + c.track * (glideNote - 29.0) / 12.0 + c.contour * fEnv.level + modFilter),
                                    5.0, 0.45 * sampleRate);
        const auto g = (float) std::tan (juce::MathConstants<double>::pi * fc / sampleRate);
        // Escalera: par de entrada Q29/Q30 = tanh(x - k·y4) y cuatro etapas (Ladder, Dsp: TPT/ZDF de Zavalishin)
        const auto y = (double) vc.ladder.process ((float) mix, g, (float) c.k, Ladder::lp24);
        // Amplificador de recuperación con sus dos paso altos de 15,4 Hz
        vc.hp1 = hpCoef * (vc.hp1 + y - vc.hpIn1);      vc.hpIn1 = y;
        vc.hp2 = hpCoef * (vc.hp2 + vc.hp1 - vc.hpIn2); vc.hpIn2 = vc.hp1;
        // VCA: lineal con el contorno de volumen (par de transconductancia Q15/Q16 con la corriente de Q18)
        return vc.hp2 * std::max (0.0, lEnv.level) * kOutVolts;
    }

    double sampleRate = 44100.0;
    std::array<Voice, kMaxVoices> voices {};
    std::array<std::array<double, 3>, kMaxVoices> tolerance = [] { std::array<std::array<double, 3>, kMaxVoices> t {}; for (auto& v : t) v.fill (1.0); return t; }();
    bool polyOn = false;
    int activeVoices = 1;        // voces en uso: 1 en Mono; en Poly, mmVoices
    juce::uint32 ageCounter = 0;
    std::array<int, 16> held {};
    int numHeld = 0;
    double hpCoef = 0.0;
    std::array<double, 3> pinkB {};
    std::array<double, 2> pinkA {}, pinkX {}, pinkY {};
    double redCoef = 0.0, redY = 0.0, pinkModGain = 1.0, redModGain = 1.0;
    double driftCoef = 0.0, driftNorm = 1.0, a440Phase = 0.0, lastOut = 0.0, overloadHold = 0.0;
    juce::Random rng;
};
