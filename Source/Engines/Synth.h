// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Includes material from constants and presets of STK by Perry R. Cook and Gary P. Scavone (MIT-STK); that material keeps its own copyright and licence (see THIRD-PARTY-NOTICES.txt)
// Extraído de KoniSynth.cpp (2026-10-21): se incluye desde allí, en el mismo punto, dentro de la misma unidad de
// compilación; usa las declaraciones previas de KoniSynth.cpp (JUCE, Params, utilidades). No es una cabecera independiente.
#pragma once

// LFO por voz. Formas: seno, triángulo (−1 en fase 0, +1 en ½), sierra descendente, cuadrada, S&H (valor nuevo al
// empezar cada ciclo) y Random (de un valor aleatorio al siguiente con transición de coseno a lo largo del ciclo).
struct VoiceLfo
{
    void reset (juce::Random& rng)
    {
        phase = 0.0;
        prev = 2.0f * rng.nextFloat() - 1.0f;
        next = 2.0f * rng.nextFloat() - 1.0f;
    }

    float process (int shape, double inc, juce::Random& rng)
    {
        const auto p = (float) phase;
        float v;
        switch (shape)
        {
            case 1:  v = 1.0f - 4.0f * std::abs (p - 0.5f); break;
            case 2:  v = 2.0f * p - 1.0f; break;  // Saw Up
            case 3:  v = 1.0f - 2.0f * p; break;  // Saw Down (la "Saw" de antes del formato 13)
            case 4:  v = p < 0.5f ? 1.0f : -1.0f; break;
            case 5:  v = next; break;
            case 6:  v = prev + (next - prev) * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * p)); break;
            default: v = (float) std::sin (juce::MathConstants<double>::twoPi * phase); break;
        }
        phase += inc;
        if (phase >= 1.0)
        {
            phase -= std::floor (phase);
            prev = next;
            next = 2.0f * rng.nextFloat() - 1.0f;
        }
        return v;
    }

    double phase = 0.0;
    float prev = 0.0f, next = 0.0f;
};

// Voz: VCO (con drift) -> VCF (ladder + envolvente AD) -> VCA (ADSR). LFO propio con key sync.
struct SynthVoice : KoniVoice // Engines/VoiceManager.h
{
    // Slots: sample de la fuente Sample, de Osc 2 y de Osc 3; wavetable de la fuente Wavetable, de Osc 2 y de Osc 3; receta de Modal
    SynthVoice (const Params& p, const SampleSlot& s, const SampleSlot& s2, const SampleSlot& s3,
                const WavetableSlot& w, const WavetableSlot& w2, const WavetableSlot& w3, const ModalSlot& m)
        : params (p), sampleSlot (s), osc2SampleSlot (s2), osc3SampleSlot (s3), modalSlot (m), wavetableSlot (w), osc2WavetableSlot (w2),
          osc3WavetableSlot (w3) { rng.setSeedRandomly(); }

    void reseed (juce::int64 seed) { rng.setSeed (seed); } // anclaje del transporte (Dsp/RandomClock.h)

    void startNote (int note, float velocity, int currentPitchWheelPosition) override
    {
        // MPE: bend y CC74 que ya tenía el canal de la nota antes del note-on
        memberBend = (float) (currentPitchWheelPosition - 8192) / 8192.0f;
        for (int ch = 1; ch <= 16; ++ch)
            if (isPlayingChannel (ch))
            {
                mpeTimbre = timbreSmoothed = params.channelTimbre[(size_t) ch - 1].load();
                break;
            }
        const auto sampleRate = getSampleRate();
        const auto drift = params.drift->load();
        // Modo Locked: la nota toma su semilla de la posición de su note-on (Dsp/RandomClock.h); Free: sigue la secuencia libre
        auto& clock = params.randomClock;
        const auto stacked = stackGain < 1.0f; // Unison: esta voz es una de las 8 de la nota
        if (clock.locked) // en Unison, cada voz con su semilla (si no, las 8 arrancarían iguales: fases y deriva en fase)
            rng.setSeed ((juce::int64) (clock.noteKey (note) ^ (stacked ? KoniRandom::mix (0x554E49ull + (juce::uint64) cardIndex) : 0ull)));

        // Glide: parte de la última nota pulsada (cualquier voz); offset en semitonos que decae exponencialmente
        // Unison: la voz se desafina stackCents; el glide y la nota recordada usan el tono sin desafinar (mismo glide en las 8)
        const auto baseHz = juce::MidiMessage::getMidiNoteInHertz (note) * KoniTuning::ratio (note); // microafinación (Dsp/Tuning.h)
        const auto newHz = stackCents != 0.0f ? baseHz * std::exp2 ((double) stackCents / 1200.0) : baseHz;
        // Glide Mode Per Voice: desde la nota anterior de esta voz (glide polifónico); Last Note: desde la última pulsada
        // Si esta misma voz sigue sonando (legato o redisparo en Mono/Legato), el glide parte de su tono instantáneo, como el
        // RC de un monofónico analógico: un glide interrumpido continúa desde donde iba. Antes partía del tono nominal de la
        // nota anterior y el tono saltaba (p. ej. glide de 1,3 s cortado a los 0,2 s: salto de casi todo el intervalo)
        const auto continuing = (pendingLegato || pendingRetrigger) && voiceLastHz > 0.0;
        const auto lastHz = continuing ? voiceLastHz * std::exp2 ((double) glideSemis / 12.0)
                          : (int) params.glideMode->load() == 1 ? voiceLastHz : params.lastNoteHz.load();
        const auto glideMs = params.glide->load();
        glideSemis = glideMs > 0.0f && lastHz > 0.0 ? (float) (12.0 * std::log2 (lastHz / baseHz)) : 0.0f;
        params.lastNoteHz = baseHz;
        voiceLastHz = baseHz;

        // Legato (modo Legato y la tecla anterior aún pulsada al robar la voz): solo cambia el tono; envolventes,
        // fases y filtros siguen
        const auto legato = std::exchange (pendingLegato, false) && params.activeVoiceMode() == 2;

        // Posición estéreo de la voz (Voice Pan); en legato se conserva la de la nota anterior
        if (! legato)
        {
            const auto amount = params.voicePan->load();
            const auto mode = (int) params.voicePanMode->load();
            const auto pos = mode == 0 ? ((params.panAlternate++ & 1u) ? 1.0f : -1.0f)
                           : mode == 1 ? juce::jlimit (-1.0f, 1.0f, (float) (note - 60) / 24.0f)
                                       : 2.0f * rng.nextFloat() - 1.0f;
            panBase = amount * pos;
            const auto angle = (amount * pos + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            voicePanL = juce::MathConstants<float>::sqrt2 * std::cos (angle);
            voicePanR = juce::MathConstants<float>::sqrt2 * std::sin (angle);
        }
        if (legato)
        {
            frequency = newHz;
            keyOctaves = (float) (note - 60) / 12.0f;
            return;
        }
        pitchEnvValue = 1.0f;

        // Redisparo en Mono/Legato (stopNote): tono, velocity y envolventes de la nota nueva sin reiniciar fases, filtro, deriva
        // ni unísono; las envolventes arrancan su ataque desde el nivel que tenían y el nivel de velocity se alcanza en 5 ms
        paraClosing = false;
        paraGate = 1.0f;
        if (std::exchange (pendingRetrigger, false) && monoLike())
        {
            frequency = newHz;
            keyOctaves = (float) (note - 60) / 12.0f;
            levelTarget = 0.2f * velocity * stackGain;
            noteVelocity = velocity;
            startSample (note);
            startString (juce::MidiMessage::getMidiNoteInHertz (note) * KoniTuning::ratio (note), true);
            updateEnvelopes();
            adsr.noteOn();
            filterEnv.noteOn();
            startNoiseEnv (false); // el ataque del ruido arranca desde el nivel que tenía, como las envolventes
            return;
        }

        // Unísono: el número de osciladores se fija al pulsar la nota. Con más de uno, fases aleatorias:
        // evita que todos arranquen en fase (pico de nivel y filtrado en peine al inicio) y abre el estéreo.
        // Free Running (Osc Phase): fases y relaciones de la nota anterior antes de reiniciarlas abajo
        // (copia explícita: lanes.phase y lanes.ratio son arrays de C y 'auto' se quedaría con un puntero a los valores que se reinician)
        std::array<double, konisimd::kLanes> prevPhases {}, prevRatios {};
        std::copy (std::begin (lanes.phase), std::end (lanes.phase), prevPhases.begin());
        std::copy (std::begin (lanes.ratio), std::end (lanes.ratio), prevRatios.begin());
        const auto prevOsc2 = osc2Phase, prevSub = subPhase, prevSync = syncPhase;
        // Super Saw: sus siete sierras son siete carriles (el unísono de Osc 1 no se multiplica con ella)
        numUnison = isSuperSaw ((int) params.wave->load()) ? 7 : juce::jlimit (1, maxUnison, (int) params.unisonVoices->load());
        for (int u = 0; u < konisimd::kLanes; ++u) // carriles inactivos: ganancia 0, relación 1 (la ruta AVX2 los calcula igual)
        {
            lanes.ratio[u] = 1.0;
            lanes.gainL[u] = lanes.gainR[u] = 0.0f;
        }
        for (auto& ph : lanes.phase)
            ph = numUnison > 1 ? rng.nextDouble() : 0.0;

        // Drift: fase inicial aleatoria, desafinación estática ±3 cents y tolerancia de cutoff ±10 % (a 100 %)
        // Unison: fase aleatoria también sin Drift (osciladores libres, como en el analógico): las 8 voces en fase sumarían
        // en coherencia al arrancar (hasta +9 dB sobre una voz con la ganancia 1/√8)
        if (numUnison == 1)
            lanes.phase[0] = drift > 0.0f || stacked ? rng.nextDouble() : 0.0;
        staticCents = drift * 3.0f * (2.0f * rng.nextFloat() - 1.0f);
        cutoffSpread = 1.0f + drift * 0.1f * (2.0f * rng.nextFloat() - 1.0f);

        // Deriva física (personalidad propia del motor Synth, no un aparato concreto): semillas de los procesos 1/f de la voz y
        // de su Osc 2, desafinación fija de Osc 2 respecto a Osc 1 (±2 ct a Drift 100 %) y coeficiente térmico residual de la
        // voz: uniforme ±0,52 ct por octava desde C4 y por unidad de temperatura (σ 0,3; tras la compensación de +3300 ppm/K
        // del convertidor exponencial, AS3310: valor residual estimado, no medido)
        const auto voiceSeed = (juce::uint64) rng.nextInt64();
        voicePink.init (voiceSeed, 0.05, 10);
        // Fuente Random de la matriz, fija durante la nota: hash de la semilla de la voz (sin otra extracción del generador,
        // que desplazaría el resto de la secuencia de la nota)
        noteRandom = (float) KoniRandom::unit (KoniRandom::mix (voiceSeed ^ 0x52414E44ull));
        vcaFeedFactor = (float) KoniRandom::unit (KoniRandom::mix (voiceSeed ^ 0x564341ull)); // VCA Click: signo y cantidad de esta nota
        thermalState = (juce::uint32) KoniRandom::mix (voiceSeed ^ 0x54484Dull) | 1u; // ruido térmico de la entrada del filtro
        // Unison Humanize: cada carril de cada oscilador con su vibrato (5-7 Hz, fase al azar) y su deriva (sale de 0 desviación
        // típica 1 en pocos segundos: arranca en un valor al azar de su distribución para no empezar todos afinados)
        for (size_t o = 0; o < laneHuman.size(); ++o)
            for (size_t u = 0; u < (size_t) konisimd::kLanes; ++u)
            {
                auto& h = laneHuman[o][u];
                const auto k = KoniRandom::mix (voiceSeed ^ (0x48554D00ull + o * 16u + u));
                h.vibPhase = 0.5 + 0.5 * KoniRandom::unit (KoniRandom::mix (k ^ 1u));
                h.vibRate = 6.0 + KoniRandom::unit (KoniRandom::mix (k ^ 2u)); // 5-7 Hz
                h.drift = (float) (1.7320508 * KoniRandom::unit (KoniRandom::mix (k ^ 3u))); // uniforme de varianza 1
                h.rng = (juce::uint32) KoniRandom::mix (k ^ 4u) | 1u;
            }
        humanCountdown = 0;
        breathRng = (juce::uint32) KoniRandom::mix (voiceSeed ^ 0x425245ull) | 1u; // ruido de aliento de la tabla Glottal
        satL.reset ((int) params.voiceSatMode->load());
        satR.reset ((int) params.voiceSatMode->load());
        fbL = fbR = 0.0f; // Feedback: sin la cola de la nota anterior
        fbHpL = fbHpR = {};
        osc2Pink.init ((juce::uint64) rng.nextInt64(), 0.05, 10);
        osc2StaticCents = drift * 2.0f * (2.0f * rng.nextFloat() - 1.0f);
        // Osc 3: deriva propia, como Osc 2 (±2 ct fijos y 1/f de σ 2 ct a Drift 100 %); semillas del hash de la de la voz, sin
        // extraer del generador (no desplaza el resto de la secuencia de la nota)
        osc3Pink.init (KoniRandom::mix (voiceSeed ^ 0x4F534333ull), 0.05, 10);
        osc3StaticCents = drift * 2.0f * (float) KoniRandom::unit (KoniRandom::mix (voiceSeed ^ 0x4F533353ull));
        tempco = 0.52f * (2.0f * rng.nextFloat() - 1.0f);
        if ((int) params.voiceTolerance->load() == 1) // Per Voice Card: fijas por voz física (las extracciones de arriba se mantienen)
        {
            const auto card = KoniRandom::key (clock.seed, 0xCA2Dull, (juce::uint64) cardIndex);
            const auto u = [card] (juce::uint64 k) { return (float) KoniRandom::unit (KoniRandom::key (card, k)); };
            staticCents = drift * 3.0f * u (1);
            cutoffSpread = 1.0f + drift * 0.1f * u (2);
            osc2StaticCents = drift * 2.0f * u (3);
            osc3StaticCents = drift * 2.0f * u (6);
            tempco = 0.52f * u (4);
            vcaFeedFactor = u (5);
        }
        keyOctaves = (float) (note - 60) / 12.0f;
        updateDrift (clock.eventOffset, driftCents, osc2DriftCents, osc3DriftCents);
        driftStep = osc2DriftStep = osc3DriftStep = 0.0f;
        driftCountdown = 0;

        lfo1.reset (rng);
        lfo2.reset (rng);
        frequency = newHz;
        keyOctaves = (float) (note - 60) / 12.0f;
        level = levelTarget = 0.2f * velocity * stackGain; // 0.2 deja margen para 5 voces a velocity 1 sin clipping
        noteVelocity = velocity;
        osc2Phase = drift > 0.0f || stacked ? rng.nextDouble() : 0.0;
        subPhase = syncPhase = 0.0;
        // Osc Phase: Auto = lo calculado arriba (aleatoria con Drift, 0 sin él)
        switch ((int) params.oscPhase->load())
        {
            case 1: // Reset
                for (auto& ph : lanes.phase) ph = 0.0;
                osc2Phase = 0.0;
                break;
            case 2: // Free Running: cada oscilador avanza lo que habría girado desde el último render de la voz
            {
                const auto frac = [] (double x) { return x - std::floor (x); };
                const auto elapsed = (double) std::max<juce::int64> (0, clock.timeline + clock.eventOffset - lastRenderEnd);
                for (int u = 0; u < konisimd::kLanes; ++u)
                    lanes.phase[u] = frac (prevPhases[(size_t) u] + elapsed * lastDt * prevRatios[(size_t) u]);
                osc2Phase = frac (prevOsc2 + elapsed * lastDt2);
                subPhase = frac (prevSub + elapsed * lastDt * lastSubRatio);
                syncPhase = frac (prevSync + elapsed * lastDt);
                break;
            }
            case 3: // Random
                for (auto& ph : lanes.phase) ph = rng.nextDouble();
                osc2Phase = rng.nextDouble();
                break;
            default: break;
        }
        // Mod Phase (Complex): Osc 1 empieza en ese punto de su ciclo y el modulador en 0, en lugar de la fase de Osc Phase. Se fija
        // la portadora y no el modulador: en la FM lineal la fase inicial del modulador añade una constante a la de la portadora
        // (I·∫m), que volvería a cambiar el timbre. Con unísono o Unison, las fases siguen libres (en fase sumarían en coherencia)
        if (const auto degrees = params.modPhase->load(); degrees >= 0.0f && params.complexOn->load() > 0.5f && numUnison == 1 && ! stacked)
        {
            const auto turns = (double) degrees / 360.0;
            lanes.phase[0] = turns - std::floor (turns);
            const auto source = (int) params.complexModSource->load();
            if (source == 1 || source == 4 || source == 5) osc2Phase = 0.0;
            if (source == 2 || source == 6 || source == 7) subPhase = 0.0;
        }
        pink = {};
        noiseToneZ = 0.0f;
        noiseBandIc1 = noiseBandIc2 = 0.0f;
        crackleEnv = 0.0f;
        startNoiseEnv (true);

        startSample (note);
        startString (juce::MidiMessage::getMidiNoteInHertz (note) * KoniTuning::ratio (note));
        bendSmoothed = params.pitchBend.load();
        padSmoothed = params.padBend.load() + touchBend();
        touchGainSmoothed = touchGain();
        modSmoothed  = params.modWheel.load() * params.modWheelDepth->load();
        cutoffKnob = cutoffKnobTarget = params.cutoff->load(); // la nota nueva empieza en el Cutoff actual, sin rampa
        filter.reset();
        filterR.reset();
        osL = {};
        osR = {};
        for (auto& ph : lanes.modPhase)
            ph = 0.0; // modulador en fase con el principal: timbre de FM repetible nota a nota
        std::fill (std::begin (modLpLane), std::end (modLpLane), 0.0);
        modLpExt = 0.0;
        decimator.reset();
        foldDc = {};
        osc1Blep.reset();
        complexBlep.reset();
        resetLaneFold();
        fold259Lp = {};
        fold259Last = {};
        monoBlep.reset();
        uniBlep.reset();
        adsr.setSampleRate (sampleRate);
        filterEnv.setSampleRate (sampleRate);
        updateEnvelopes();
        adsr.noteOn();
        filterEnv.noteOn();

        // Unísono de Osc 2 / Osc 3: copias fijadas al pulsar la nota, como el de Osc 1. Al final del arranque: las extracciones
        // del generador para sus fases no desplazan las del resto de la nota; con 1 copia no hay ninguna (la ruta de siempre)
        const auto phaseMode = (int) params.oscPhase->load();
        const auto elapsed = (double) std::max<juce::int64> (0, clock.timeline + clock.eventOffset - lastRenderEnd);
        startUnisonLanes (osc2Lanes, numUnison2, isSuperSaw ((int) params.osc2Wave->load()) ? 7 : (int) params.osc2UnisonVoices->load(),
                          phaseMode, elapsed * lastDt2);
        startUnisonLanes (osc3Lanes, numUnison3, isSuperSaw ((int) params.osc3Wave->load()) ? 7 : (int) params.osc3UnisonVoices->load(),
                          phaseMode, elapsed * lastDt * lastSubRatio);
        ssHpf1.reset(); // pasa-altos de la Super Saw: sin la cola de la nota anterior
        ssHpf2.reset();
        ssHpf3.reset();
    }

    // Fases de los carriles del unísono de Osc 2 / Osc 3 al empezar la nota. Como en Osc 1: libres (aleatorias) aunque no haya
    // Drift (en fase sumarían en coherencia al arrancar); Osc Phase Reset = 0, Free Running = lo que habrían girado (cycles =
    // ciclos del oscilador sin desafinar desde el último render, con la relación de cada carril de la nota anterior)
    void startUnisonLanes (konisimd::UnisonLanes& l, int& count, int voices, int phaseMode, double cycles)
    {
        const auto previous = count;
        count = juce::jlimit (1, maxUnison, voices);
        if (count == 1)
            return;
        for (int u = 0; u < konisimd::kLanes; ++u)
        {
            if (u >= count)
                l.phase[u] = 0.0;
            else if (phaseMode == 1)
                l.phase[u] = 0.0;
            else if (phaseMode == 2 && previous > 1)
            {
                const auto p = l.phase[u] + cycles * l.ratio[u];
                l.phase[u] = p - std::floor (p);
            }
            else
                l.phase[u] = rng.nextDouble();
        }
        for (int u = 0; u < konisimd::kLanes; ++u) // relaciones y ganancias: las pone el bloque (setUnisonLanes); inactivos, 1 y 0
        {
            l.ratio[u] = 1.0;
            l.gainL[u] = l.gainR[u] = 0.0f;
        }
    }

    // Unísono: desafinación lineal simétrica ±Detune cents y panorama equal-power ±Spread (×√2: el oscilador centrado queda a
    // ganancia 1 por canal). Suma normalizada por 1/√N: osciladores desafinados se suman en potencia, no en amplitud
    // Unison Humanize (h = 0..1): cada carril de Osc 1, 2 y 3 se desafina c = h·(14·d + 10·sen φ) cents sobre su relación
    // base. d: deriva, ruido uniforme por un polo de 0,3 Hz [E], normalizado a desviación típica 1: 14 cents es la dispersión
    // entre voces que los oyentes aún toleran en un unísono coral (Ternström 1993; la preferida es 0-5 y la medida en coros
    // reales, 20-30). φ: vibrato propio de ±10 cents a 5-7 Hz, el de un cantante de coro (Sundberg 1994: 5-7 Hz; extensión
    // coral ≤ 0,1 st, de fuentes secundarias). Avanza cada 16 muestras (advance); sin avanzar, solo reaplica el estado
    void stepHumanize (float h, double sampleRate, bool advance) noexcept
    {
        konisimd::UnisonLanes* set[3] = { &lanes, &osc2Lanes, &osc3Lanes };
        const int counts[3] = { numUnison, numUnison2, numUnison3 };
        const auto step = 16.0 / sampleRate;
        const auto c = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * 0.3 * step));
        const auto norm = std::sqrt (3.0f * (2.0f - c) / c); // uniforme ±1 (varianza 1/3) por el polo: σ² = c/(2 - c)/3
        for (int o = 0; o < 3; ++o)
        {
            if (counts[o] < 2) continue;
            for (int u = 0; u < counts[o]; ++u)
            {
                auto& s = laneHuman[(size_t) o][(size_t) u];
                if (advance)
                {
                    s.vibPhase += s.vibRate * step;
                    if (s.vibPhase >= 1.0) s.vibPhase -= 1.0;
                    s.rng = s.rng * 1664525u + 1013904223u;
                    const auto x = (float) (s.rng >> 8) * (2.0f / 16777216.0f) - 1.0f;
                    s.drift += c * (norm * x - s.drift);
                }
                const auto cents = h * (14.0f * s.drift + 10.0f * (float) std::sin (juce::MathConstants<double>::twoPi * s.vibPhase));
                set[o]->ratio[u] = laneBaseRatio[(size_t) o][(size_t) u] * std::exp2 ((double) cents / 1200.0);
            }
        }
    }

    static void setUnisonLanes (konisimd::UnisonLanes& l, int count, float detune, float spread)
    {
        const auto unisonNorm = 1.0f / std::sqrt ((float) count);
        for (int u = 0; u < count; ++u)
        {
            const auto pos = count > 1 ? 2.0f * (float) u / (float) (count - 1) - 1.0f : 0.0f; // -1..1
            l.ratio[(size_t) u] = std::exp2 (detune * pos / 1200.0);
            const auto angle = (spread * pos + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            l.gainL[(size_t) u] = juce::MathConstants<float>::sqrt2 * std::cos (angle) * unisonNorm;
            l.gainR[(size_t) u] = juce::MathConstants<float>::sqrt2 * std::sin (angle) * unisonNorm;
        }
    }

    // Super Saw (OscillatorCore.h, SuperSaw): relaciones 1 + offset·d(Detune) y niveles de Mix del JP-8000; panorama
    // equal-power ±Spread como el unísono (el JP-8000 es mono por voz: Spread 0 lo deja así), por posición de la sierra
    static void setSuperSawLanes (konisimd::UnisonLanes& l, float detune, float mix, float spread)
    {
        const auto d = SuperSaw::detuneCurve ((double) detune);
        const auto gc = SuperSaw::centreGain (mix), gs = SuperSaw::sideGain (mix);
        for (int u = 0; u < 7; ++u)
        {
            const auto pos = (float) u / 3.0f - 1.0f; // -1..1
            l.ratio[(size_t) u] = 1.0 + SuperSaw::offsets[u] * d;
            const auto g = u == 3 ? gc : gs;
            const auto angle = (spread * pos + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            l.gainL[(size_t) u] = juce::MathConstants<float>::sqrt2 * std::cos (angle) * g;
            l.gainR[(size_t) u] = juce::MathConstants<float>::sqrt2 * std::sin (angle) * g;
        }
    }

    void stopNote (float, bool allowTailOff) override
    {
        stringGate = false; // Bow y E-Bow: el arco o el electroimán se retiran y la cuerda sigue con su Decay
        if (allowTailOff)
        {
            adsr.noteOff();
            filterEnv.noteOff();
            // Paraphonic: con otras teclas pulsadas, esta nota calla en 5 ms (la envolvente sigue para las demás); si era la
            // última, sigue con el release de la envolvente compartida
            if (params.activeVoiceMode() == 4 && params.paraHeld > 0)
                paraClosing = true;
        }
        else if (params.activeVoiceMode() == 2 && isKeyDown())
        {
            // Robo en modo Legato con la tecla aún pulsada: llegará startNote de la nota nueva sin renderizar entre
            // medias. Las envolventes no se reinician; si no llega (panic), renderNextBlock las reinicia.
            pendingLegato = true;
            clearCurrentNote();
        }
        else if (monoLike() && adsr.isActive())
        {
            // Robo en Mono/Legato de la voz que aún suena (en su release: notas sin solapar, como al arrastrar por el
            // teclado). Antes se cortaba a 0 y se reiniciaban filtro y fases: un escalón (clic medido de +25 dB sobre los
            // saltos propios de la sierra). Como en un monofónico analógico, la nota nueva redispara las envolventes desde
            // su nivel actual con el filtro y los osciladores en marcha. Si no llega (panic), renderNextBlock las reinicia
            pendingRetrigger = true;
            clearCurrentNote();
        }
        else
        {
            adsr.reset();
            filterEnv.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int value) override { memberBend = (float) (value - 8192) / 8192.0f; } // bend del canal de la nota (MPE)
    void controllerMoved (int cc, int value) override { if (cc == 74) mpeTimbre = (float) value / 127.0f; } // timbre MPE (canal de la nota)
    void aftertouchChanged (int value) override      { polyPressure = (float) value / 127.0f; }
    void channelPressureChanged (int value) override { channelPressure = (float) value / 127.0f; }

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive())
        {
            // legato o redisparo pendiente que no llegó (panic, cambio de modo)
            if (std::exchange (pendingLegato, false) | std::exchange (pendingRetrigger, false))
            {
                adsr.reset();
                filterEnv.reset();
            }
            return;
        }

        updateEnvelopes(); // los potenciómetros se leen una vez por bloque
        publishSourcePeaks();

        const auto sampleRate = getSampleRate();
        const auto wave       = waveFromChoice ((int) params.wave->load()); // mezclas: opciones 5..10 -> códigos 6..11
        const auto osc1Sign   = waveSign ((int) params.wave->load());       // Saw Down: -1
        const auto drift      = params.drift->load();
        const auto lfoOn      = params.lfoOn->load() > 0.5f;
        const auto pitchEnvAmount = params.pitchEnvAmount->load();
        const auto pitchEnvCoef = std::exp (-1.0f / (0.001f * params.pitchEnvDecay->load() * (float) sampleRate));
        const auto glideMs = params.glide->load();
        const auto glideCoef = glideMs > 0.0f ? std::exp (-1.0f / (0.001f * glideMs * (float) sampleRate)) : 0.0f;
        bendTarget  = params.pitchBend.load();
        padTarget   = params.padBend.load() + touchBend();
        const auto touchGainTarget = touchGain();
        modTarget   = params.modWheel.load() * params.modWheelDepth->load();
        wheelTarget = params.modWheel.load();
        const auto mpe = params.mpeOn->load() > 0.5f;
        const auto memberBendSemis = mpe ? memberBend * params.mpeBendRange->load() : 0.0f;
        matrix.load (params);
        const auto bendRangeNow = (float) params.bendRange->load();
        const auto driveBase = params.filterDrive->load();
        controlCoef = 1.0f - std::exp (-1.0f / (0.005f * (float) sampleRate));
        // VCA analógico: feedthrough = 0,05 · Click · (signo y 0,5..1 por voz) · nivel de control; fuga constante (no depende de
        // la velocidad) de 0,2 · 10^(dB/20). Acoplamiento de salida del feedthrough: paso alto de un polo a 10 Hz
        const auto vcaLeakDb = params.vcaLeak->load();
        const auto vcaLeakGain = vcaLeakDb > -99.5f ? 0.2f * juce::Decibels::decibelsToGain (vcaLeakDb) : 0.0f;
        const auto vcaFeed = 0.05f * params.vcaClick->load() * (vcaFeedFactor >= 0.0f ? 1.0f : -1.0f) * (0.5f + 0.5f * std::abs (vcaFeedFactor));
        const auto vcaAnalog = vcaLeakGain > 0.0f || vcaFeed != 0.0f || vcaHpfY != 0.0f;
        const auto vcaHpfCoef = 1.0f - juce::MathConstants<float>::twoPi * 10.0f / (float) sampleRate;
        // Saturación por voz (Dsp/VoiceSaturator.h): ganancia y compensación interpoladas a lo largo del bloque (sin escalones)
        const auto fbGain = params.voiceFeedback->load(); // Feedback (salida -> mezclador)
        // Ley del preamplificador externo del Minimoog (formato 27): ganancia en pequeña señal 27,6·audioTaper(Feedback),
        // con audioTaper(x) = (81^x - 1)/80 (Layout.h:93). 27,6 = 2 · 101 (ganancia del preamplificador, Minimoog.h:122) ·
        // 470/33470/0,0514 (resistencia al nodo, en unidades de 2VT) · 1/2 (la toma del Synth es 2·y·env y la salida del
        // Minimoog y·env con VOLUME a 10). Recorte suave en ±4,64: los ±8,5 V del preamplificador en la escala del mezclador
        // del Synth (un oscilador a nivel 1 = 0,956 osciladores del Minimoog a 10): unas 5 veces un oscilador, como el real
        const auto fbDrive = 27.6f * (std::pow (81.0f, fbGain) - 1.0f) / 80.0f;
        // Paso altos del lazo: los dos de 15,39 Hz del amplificador de recuperación del Minimoog (C5 y C1 0,22 µF con R31 y R38
        // 47 kΩ; Minimoog.h:57-58, 565-567), antes del VCA. Con ganancia de lazo > 1 el lazo divide la frecuencia y estos
        // paso altos deciden en qué subarmónico se engancha: con uno solo de 10 Hz tras el VCA (hasta ahora) el Synth caía
        // 1-2 octavas por debajo del Minimoog con la misma realimentación (Saw Stack Bass C4: 21,8 frente a 65,4 Hz, medido)
        const auto fbHpCoef = (float) std::exp (-juce::MathConstants<double>::twoPi * 15.39 / sampleRate);
        const auto satDriveDb = params.voiceSatDrive->load();
        const auto satMode = (int) params.voiceSatMode->load();
        const auto satOn = satDriveDb >= 0.05f || satWet > 0.0f;
        const auto satPre = (int) params.voiceSatPos->load() == 1; // Pre-filter: antes del filtro
        const auto satStages = 1 + params.satQuality.load (std::memory_order_relaxed); // 2x, 4x u 8x
        const auto satWetTarget = juce::jlimit (0.0f, 1.0f, satDriveDb / 3.0f);
        const auto satGTarget = (double) juce::Decibels::decibelsToGain (satDriveDb);
        // Controles generales: Bias, Focus (voiceSatTone; estantes a 500 Hz, k hasta 3 = +12 dB), Mix y Output, interpolados igual
        const auto satBiasTarget = (double) params.voiceSatBias->load();
        const auto satToneTarget = (double) params.voiceSatTone->load();
        const auto satMixTarget = (double) params.voiceSatMix->load();
        const auto satTrimTarget = juce::Decibels::decibelsToGain (params.voiceSatOutput->load());
        const auto satPlateTarget = (double) params.voiceSatPlate->load();
        satShape.clipCutoff = (double) params.voiceSatClipFreq->load(); // sin interpolar: cambia el filtro, no da saltos
        satShape.clipStep = 1.0 / (sampleRate * (double) (1 << satStages));
        const auto satOutTarget = VoiceSat::makeup (satMode, satGTarget, satBiasTarget, satPlateTarget);
        if (satOn && satGain <= 0.0)
        {
            satGain = satGTarget; satOut = satOutTarget;
            satShape.bias = satBiasTarget; satTone = satToneTarget; satShape.mix = satMixTarget; satShape.trim = satTrimTarget;
            satShape.plate = satPlateTarget;
        }
        satShape.lpCoef = std::exp (-juce::MathConstants<double>::twoPi * 500.0 / sampleRate);
        const auto satStepDiv = 1.0 / juce::jmax (1, num);
        const auto satGStep = (satGTarget - satGain) * satStepDiv, satOutStep = (satOutTarget - satOut) * satStepDiv;
        const auto satWetStep = (satWetTarget - satWet) * (float) satStepDiv;
        const auto satBiasStep = (satBiasTarget - satShape.bias) * satStepDiv, satToneStep = (satToneTarget - satTone) * satStepDiv;
        const auto satMixStep = (satMixTarget - satShape.mix) * satStepDiv;
        const auto satPlateStep = (satPlateTarget - satShape.plate) * satStepDiv;
        const auto satTrimStep = (satTrimTarget - satShape.trim) * (float) satStepDiv;
        // Un paso de los controles generales: exactos al llegar (sin restos de coma flotante que rompan la transparencia)
        const auto stepSatShape = [&]
        {
            satShape.bias = std::abs (satBiasTarget - satShape.bias) <= std::abs (satBiasStep) ? satBiasTarget : satShape.bias + satBiasStep;
            satTone = std::abs (satToneTarget - satTone) <= std::abs (satToneStep) ? satToneTarget : satTone + satToneStep;
            satShape.mix = std::abs (satMixTarget - satShape.mix) <= std::abs (satMixStep) ? satMixTarget : satShape.mix + satMixStep;
            satShape.plate = std::abs (satPlateTarget - satShape.plate) <= std::abs (satPlateStep) ? satPlateTarget : satShape.plate + satPlateStep;
            satShape.trim = std::abs (satTrimTarget - satShape.trim) <= std::abs (satTrimStep) ? satTrimTarget : satShape.trim + satTrimStep;
            satShape.kLow = 3.0 * std::max (0.0, -satTone);
            satShape.kHigh = 3.0 * std::max (0.0, satTone);
        };
        const auto lfoTarget  = (int) params.lfoTarget->load(); // 0 vibrato, 1 tremolo, 2 filter
        const auto lfoDepth   = params.lfoDepth->load();
        const auto lfoInc     = params.lfoHz ((int) params.lfoSync->load(), params.lfoRate->load()) / sampleRate;
        const auto lfoShape   = (int) params.lfoShape->load();
        const auto lfo2On     = params.lfo2On->load() > 0.5f;
        const auto lfo2Target = (int) params.lfo2Target->load(); // 0 vibrato, 1 tremolo, 2 filtro, 3 PWM, 4 tono de Osc 2
        const auto lfo2Shape  = (int) params.lfo2Shape->load();
        const auto lfo2Depth  = params.lfo2Depth->load();
        const auto lfo2Inc    = params.lfoHz ((int) params.lfo2Sync->load(), params.lfo2Rate->load()) / sampleRate;
        const auto fineSemis  = params.fineTune->load() / 100.0f;
        const auto atFilter   = params.atFilter->load(), atVibrato = params.atVibrato->load(), atAmp = params.atAmp->load();
        const auto usePressure = atFilter > 0.0f || atVibrato > 0.0f || atAmp > 0.0f;

        const auto filterOn   = params.filterOn->load() > 0.5f;
        const auto filterMode = (int) params.filterMode->load();
        const auto filterSpread = params.filterSpread->load();
        // Calidad del ladder (solo LP 24, LP 12, BP 12 y HP 12; los demás modelos no se sobremuestrean). No cambia mientras
        // suene alguna voz (KoniSynth.cpp la aplica en silencio)
        const auto ladderQuality = filterMode < VoiceFilters::svfLp ? params.ladderQuality.load (std::memory_order_relaxed) : 0;
        // k = 4 es el umbral lineal (Reso ≈ 91 %); hasta 4,4 la oscilación crece hasta que la acota tanh
        // (medido en réplica numérica: pico 0,29, afinación < 0,1 Hz de error a 440 Hz–5 kHz)
        const auto k          = 4.4f * params.resonance->load();
        // Bass Comp: compensa la caída de graves del ladder con resonancia (ganancia en continua 1/(1+k): -14 dB con k = 4).
        // Entrada × (1 + c·k): 0 = sin compensar (la pérdida del Moog), 50 % = la de siempre, 100 % = continua a 0 dB
        const auto bassComp   = params.filterBassComp->load();
        const auto inputComp  = 1.0f + bassComp * k;
        const auto driveGain  = juce::Decibels::decibelsToGain (26.0f * params.filterDrive->load()); // 0..26 dB
        const auto driveNorm  = 1.0f / std::sqrt (driveGain);                // -13 dB a drive máximo: no dispara el nivel
        // Clean Drive: mezcla lineal -> tanh según el Drive (0 % lineal, 25 % o más = la etapa de siempre); continuo en el Drive
        const auto cleanDrive = params.filterCleanDrive->load() > 0.5f;
        const auto cleanWet   = juce::jmin (1.0f, 4.0f * params.filterDrive->load());
        // Ruta AVX2 solo con 3+ osciladores de unísono: con 1–2, los 8 carriles fijos cuestan más que el escalar
        // AVX2: el pasa-bajos del modulador interno (estado por carril) solo está en la ruta escalar
        const auto simd = numUnison >= 3 && simdActive() && ! (params.complexOn->load() > 0.5f && params.modLp->load() < 19999.0f
                                                                && (int) params.complexModSource->load() == 0);

        // Velocity -> cantidad de envolvente de filtro: Vel 100 % escala la envolvente por la velocity (0..1)
        const auto velAmount  = params.velToFilter->load();
        const auto envOctaves = 5.0f * params.filterEnv->load() * (1.0f - velAmount + velAmount * noteVelocity);

        // Pestañas de fuentes: con Solo solo suena esa fuente; si no, cada una según su Mute (sin Mute ni Solo, ×1,0: bit a bit igual)
        const auto solo = params.soloSource.load (std::memory_order_relaxed);
        const auto unmuted = [solo] (int source, const std::atomic<float>* mute)
        {
            return solo >= 0 ? (solo == source ? 1.0f : 0.0f) : (mute->load() > 0.5f ? 0.0f : 1.0f);
        };
        // Factores de Mute/Solo de las fuentes con destino en la matriz: se aplican también tras la modulación (si no, la matriz
        // devolvería el nivel a una fuente silenciada)
        const auto osc1Gate = unmuted (Params::srcOsc1, params.osc1Mute);
        const auto osc2Gate = unmuted (Params::srcOsc2, params.osc2Mute);
        const auto osc3Gate = unmuted (Params::srcOsc3, params.osc3Mute);
        const auto noiseGate = unmuted (Params::srcNoise, params.noiseMute);
        mix.osc1Level  = params.osc1Level->load() * osc1Gate;
        mix.pulseWidth = params.pulseWidth->load();
        mix.osc2Pw     = params.osc2PulseWidth->load(); // formato 27: ancho propio de Osc 2 y Osc 3
        mix.osc3Pw     = params.osc3PulseWidth->load();
        mix.osc1Tri.set (params.osc1TriSym->load(), params.osc1TriRound->load());
        mix.osc2Tri.set (params.osc2TriSym->load(), params.osc2TriRound->load());
        mix.osc3Tri.set (params.osc3TriSym->load(), params.osc3TriRound->load());
        const auto tri1 = mix.osc1Tri.active && wave == triangle; // el oscilador complejo no la usa
        mix.pwmDepth   = params.pwmDepth->load();
        mix.osc2Wave   = osc2WaveFromChoice ((int) params.osc2Wave->load());
        mix.osc2Sign   = waveSign ((int) params.osc2Wave->load());
        mix.osc2Ratio  = std::exp2 ((double) params.osc2Octave->load()
                                    + ((double) params.osc2Semi->load() + (double) params.osc2Fine->load() / 100.0) / 12.0);
        mix.osc2Level  = params.osc2Level->load() * osc2Gate;
        mix.osc2Sync   = params.osc2Sync->load() > 0.5f;
        mix.subLevel   = params.subLevel->load() * osc3Gate;
        mix.subRatio   = osc3Ratio();
        const auto osc3Fixed = params.osc3Keyboard->load() > 0.5f; // formato 27: Osc 3 sin teclado
        // Mismos códigos que Osc 2 (opciones 0..9 = waveFromChoice, bit a bit; 10 Wavetable, 11 Sample)
        mix.subWave    = osc2WaveFromChoice ((int) params.osc3Wave->load());
        mix.subSign    = waveSign ((int) params.osc3Wave->load());
        mix.osc3Sync   = params.osc3Sync->load() > 0.5f;
        mix.noiseLevel = params.noiseLevel->load() * noiseGate;
        mix.noiseColor = (int) params.noiseColor->load();
        prepareNoise (sampleRate);
        const auto sampleLevel = params.sampleLevel->load() * unmuted (Params::srcSample, params.sampleMute);
        // None (stringExcite 0): capa apagada también para las notas que ya suenan
        // Compensación de nivel por excitación y por tabla (LayerMakeup, Engines/SynthData.h): al 100 %, a la altura de Osc 1
        const auto stringLevel = params.stringExcite->load() < 0.5f ? 0.0f
                               : params.stringLevel->load() * unmuted (Params::srcString, params.stringMute)
                                 * LayerMakeup::gain (LayerMakeup::stringDb ((int) params.stringExcite->load()));
        const auto wtLevel = params.wtLevel->load() * unmuted (Params::srcWavetable, params.wtMute)
                             * LayerMakeup::gain (LayerMakeup::tableDb ((int) params.wtTable->load()));
        const auto wtPositionBase = params.wtPosition->load();
        breath1 = params.wtBreath->load(); breath2 = params.osc2WtBreath->load(); breath3 = params.osc3WtBreath->load();
        const auto* blockWavetable = wtLevel > 0.0f ? wavetableSlot.current.load (std::memory_order_acquire) : nullptr;
        // Familias de Osc 2 y Osc 3 (formato 8): su Wavetable (tabla propia, con la fase del oscilador y su posición) y su Sample
        // (fichero propio), fuentes con su nivel y su Mute. Se leen si tienen nivel o si son el modulador del Complex
        // (complexModSource 4..7: Osc 2 WT, Osc 2 Sample, Osc 3 WT, Osc 3 Sample); sin tabla o sin fichero, callan
        const auto modChoice = params.complexOn->load() > 0.5f ? (int) params.complexModSource->load() : 0;
        const auto osc2WtPositionBase = params.osc2WtPosition->load();
        mix.osc2WtLevel = params.osc2WtLevel->load() * unmuted (Params::srcOsc2Wt, params.osc2WtMute)
                          * LayerMakeup::gain (LayerMakeup::tableDb ((int) params.osc2WtTable->load()));
        mix.osc2SmpLevel = params.osc2SampleLevel->load() * unmuted (Params::srcOsc2Sample, params.osc2SampleMute);
        mix.osc3WtLevel = params.osc3WtLevel->load() * unmuted (Params::srcOsc3Wt, params.osc3WtMute)
                          * LayerMakeup::gain (LayerMakeup::tableDb ((int) params.osc3WtTable->load()));
        mix.osc3SmpLevel = params.osc3SampleLevel->load() * unmuted (Params::srcOsc3Sample, params.osc3SampleMute);
        // El Sample avanza (como una fase) con su nivel puesto aunque esté en Mute o fuera del Solo: al volver, sigue donde iba
        mix.osc2SampleOn = params.osc2SampleLevel->load() > 0.0f || modChoice == 5;
        mix.osc3SampleOn = params.osc3SampleLevel->load() > 0.0f || modChoice == 7;
        mix.osc2Table = params.osc2WtLevel->load() > 0.0f || modChoice == 4 ? osc2WavetableSlot.current.load (std::memory_order_acquire) : nullptr;
        mix.osc2Sample = mix.osc2SampleOn ? osc2SampleSlot.current.load (std::memory_order_acquire) : nullptr;
        mix.osc3Table = params.osc3WtLevel->load() > 0.0f || modChoice == 6 ? osc3WavetableSlot.current.load (std::memory_order_acquire) : nullptr;
        mix.osc3WtPos = juce::jlimit (0.0f, 1.0f, params.osc3WtPosition->load());
        mix.osc3Sample = mix.osc3SampleOn ? osc3SampleSlot.current.load (std::memory_order_acquire) : nullptr;
        updateStringParams();
        sample.loop = params.sampleLoop->load() > 0.5f;
        osc2Sample.loop = params.osc2SampleLoop->load() > 0.5f;
        osc3Sample.loop = params.osc3SampleLoop->load() > 0.5f;
        sample.setEdit (params.sampleEdit[0]); // bucle propio, fundido y Ping-Pong en vivo (el resto vale desde la pulsación)
        osc2Sample.setEdit (params.sampleEdit[1]);
        osc3Sample.setEdit (params.sampleEdit[2]);
        const auto* blockSample = sampleSlot.current.load (std::memory_order_acquire);
        cutoffKnobTarget = params.cutoff->load();
        const auto cutoffKeyMul = std::exp2 (params.filterKey->load() * keyOctaves);
        const auto filterKeyPerSemi = params.filterKey->load() / 12.0f; // octavas de corte por semitono de glide
        const auto baseCutoff = cutoffKnobTarget * cutoffSpread * cutoffKeyMul;
        const auto maxCutoff  = 0.45f * (float) sampleRate;

        complex.on        = params.complexOn->load() > 0.5f;
        complex.wave      = wave;
        complex.modWave   = waveFromChoice ((int) params.modWave->load());
        complex.sign      = osc1Sign;
        complex.modSign   = (double) waveSign ((int) params.modWave->load());
        complex.ratio     = params.modRatio->load();
        complex.fmIndex   = params.fmIndex->load();
        complex.am        = params.amDepth->load();
        complex.timbre    = params.timbre->load();
        complex.symmetry  = params.symmetry->load();
        complex.timbreMod = params.timbreMod->load();
        complex.sync      = params.modSync->load() > 0.5f;
        complex.modSource = (int) params.complexModSource->load(); // 0 interno, 1 Osc 2, 2 Osc 3, 3 ruido
        complex.fixedDtM  = params.modFixed->load() > 0.5f ? (double) params.modFixedHz->load() / (2.0 * sampleRate) : 0.0;
        complex.fold259   = (int) params.foldModel->load() == 1;
        complex.foldCoef  = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * Buchla259::filterHz / (2.0 * sampleRate)));
        if (const auto each = params.foldPerVoice->load() > 0.5f && numUnison > 1; each != foldEach)
        {
            foldEach = each; // al cambiar a mitad de nota, sin las colas de la otra ruta
            complexBlep.reset();
            resetLaneFold();
        }
        {
            // Pasa-bajos de un polo del modulador a 2·fs: c = 1 - e^(-2π·fc / (2·fs)); arriba del todo, apagado (c = 0)
            const auto fc = params.modLp->load();
            complex.modLpCoef = fc >= 19999.0f ? 0.0 : 1.0 - std::exp (-juce::MathConstants<double>::twoPi * fc / (2.0 * getSampleRate()));
        }
        const auto externalMod = complex.on && complex.modSource != 0;
        const auto noiseModulates = externalMod && complex.modSource == 3;
        // Osc 2 u Osc 3 de modulador: sus fases avanzan aunque no suenen (el ruido no tiene fase)
        // Fases de Osc 2 / Osc 3 en marcha aunque su nivel sea 0: modulador del Complex o fuente de la matriz
        const auto keepOscPhases = (externalMod && ! noiseModulates) || matrix.uses[ModMatrix::srcOsc2] || matrix.uses[ModMatrix::srcOsc3];
        const auto fmIndexBase = complex.fmIndex; // la matriz modula alrededor de estos valores
        const auto timbreBase = complex.timbre;
        const auto amBase = complex.am, symmetryBase = complex.symmetry, timbreModBase = complex.timbreMod;

        // Unísono de Osc 1 y, con 2+ copias, el de Osc 2 / Osc 3 (setUnisonLanes)
        // Super Saw: sus siete carriles con las relaciones y niveles del JP-8000 (si la nota empezó con ella: 7 carriles)
        const auto spread = params.unisonSpread->load();
        ss1 = isSuperSaw ((int) params.wave->load()) && numUnison == 7;
        if (ss1) setSuperSawLanes (lanes, params.superSawDetune->load(), params.superSawMix->load(), spread);
        else setUnisonLanes (lanes, numUnison, params.unisonDetune->load(), spread);
        const auto spread2 = params.osc2UnisonSpread->load(), spread3 = params.osc3UnisonSpread->load();
        ss2 = isSuperSaw ((int) params.osc2Wave->load()) && numUnison2 == 7;
        ss3 = isSuperSaw ((int) params.osc3Wave->load()) && numUnison3 == 7;
        if (ss2) setSuperSawLanes (osc2Lanes, params.osc2SuperSawDetune->load(), params.osc2SuperSawMix->load(), spread2);
        else if (numUnison2 > 1) setUnisonLanes (osc2Lanes, numUnison2, params.osc2UnisonDetune->load(), spread2);
        if (ss3) setSuperSawLanes (osc3Lanes, params.osc3SuperSawDetune->load(), params.osc3SuperSawMix->load(), spread3);
        else if (numUnison3 > 1) setUnisonLanes (osc3Lanes, numUnison3, params.osc3UnisonDetune->load(), spread3);
        // Unison Humanize: las relaciones que acaba de poner setUnisonLanes son la base; las de cada carril se recalculan cada
        // 16 muestras (stepHumanize) y aquí, sin avanzar, para que el bloque no empiece con las copias fijas
        const auto humanize = params.unisonHumanize->load();
        const auto humanOn = humanize > 0.0f && (numUnison > 1 || numUnison2 > 1 || numUnison3 > 1);
        if (humanOn)
        {
            std::copy (std::begin (lanes.ratio), std::end (lanes.ratio), laneBaseRatio[0].begin());
            std::copy (std::begin (osc2Lanes.ratio), std::end (osc2Lanes.ratio), laneBaseRatio[1].begin());
            std::copy (std::begin (osc3Lanes.ratio), std::end (osc3Lanes.ratio), laneBaseRatio[2].begin());
            stepHumanize (humanize, sampleRate, false);
        }
        const auto stereo = (numUnison > 1 && spread > 0.0f) || busInput // la voz del bus parafónico filtra en estéreo
                            || (numUnison2 > 1 && spread2 > 0.0f) || (numUnison3 > 1 && spread3 > 0.0f);

        // Paraphonic: las envolventes son las compartidas del bloque (params.paraAmp / paraFilter, índice = muestra del bloque)
        const auto para = params.activeVoiceMode() == 4 && ! params.paraAmp.empty();
        // Duophonic: Osc 2 a la tecla más aguda (params.duoHigh, por muestra), relativa a la nota de la voz (la más grave)
        const auto duo = params.activeVoiceMode() == 5 && params.duoHigh.size() == params.paraAmp.size() && ! params.duoHigh.empty();
        const auto paraStep = (float) (1.0 / (0.005 * sampleRate)); // cierre de 5 ms de una tecla suelta
        const auto paraLast = (int) params.paraAmp.size() - 1;
        float paraRaw = 0.0f;
        // Filtro único: las voces de las notas mandan su mezcla al bus (toBus) y saltan filtro, saturación y VCA; la voz del
        // bus (busInput) toma el bus como mezcla y hace filtro, saturación, feedback y VCA con las envolventes compartidas
        const auto toBus = para && ! busInput && (int) params.paraBusL.size() > paraLast;
        const auto fromBus = para && busInput && (int) params.paraBusL.size() > paraLast;
        while (--num >= 0)
        {
            if (humanOn && --humanCountdown <= 0)
            {
                humanCountdown = 16;
                stepHumanize (humanize, sampleRate, true);
            }
            auto freq = frequency;
            auto ampEnvValue = adsr.getNextSample();
            auto filterEnvValue = filterEnv.getNextSample(); // también fuente de la matriz (antes solo con el filtro encendido)
            if (para)
            {
                const auto pk = (size_t) juce::jlimit (0, paraLast, start);
                if (paraClosing)
                    paraGate = juce::jmax (0.0f, paraGate - paraStep);
                paraRaw = params.paraAmp[pk];
                ampEnvValue = paraRaw * paraGate;
                filterEnvValue = params.paraFilter[pk];
            }
            if (level != levelTarget) // solo tras un redisparo con otra velocity (polo de 5 ms, como la rueda)
                level += controlCoef * (levelTarget - level);
            if (touchGainSmoothed != touchGainTarget) // en reposo, 1: la salida no cambia ni un bit
                touchGainSmoothed += controlCoef * (touchGainTarget - touchGainSmoothed);
            auto amp  = level * ampEnvValue * touchGainSmoothed;
            float lfoOctaves = 0.0f, lfoValue = 0.0f;
            if (noiseEnvActive)
                advanceNoiseEnv(); // aunque Noise esté a 0: la matriz puede subir su nivel a mitad de nota

            // Pitch bend y rueda: suavizados con un polo de 5 ms (el MIDI llega con resolución de bloque)
            bendSmoothed += controlCoef * (bendTarget - bendSmoothed);
            padSmoothed  += controlCoef * (padTarget - padSmoothed); // aparte: la fuente Pitch Bend de la matriz es solo la rueda
            modSmoothed  += controlCoef * (modTarget - modSmoothed);
            wheelSmoothed += controlCoef * (wheelTarget - wheelSmoothed);
            timbreSmoothed += controlCoef * (mpeTimbre - timbreSmoothed);
            memberBendSmoothed += controlCoef * (memberBendSemis - memberBendSmoothed);
            // Cutoff movido (automatización, MIDI, ratón): polo de 5 ms en octavas, como la rueda. Antes saltaba una vez por
            // bloque (escalones a la tasa de bloque, audibles con resonancia alta). Quieto, el cálculo es el de siempre
            if (cutoffKnob != cutoffKnobTarget)
            {
                cutoffKnob *= std::exp2 (controlCoef * std::log2 (cutoffKnobTarget / cutoffKnob));
                if (std::abs (cutoffKnob / cutoffKnobTarget - 1.0f) < 1.0e-4f)
                    cutoffKnob = cutoffKnobTarget;
            }
            auto semis = bendSmoothed + padSmoothed + memberBendSmoothed + glideSemis + pitchEnvAmount * pitchEnvValue + fineSemis;
            // Seguimiento de teclado del filtro con el glide: la tensión de teclado ya deslizada mueve también el corte, como
            // en el Minimoog (Minimoog.h:560). Antes el corte saltaba a la nota nueva al pulsar y el tono llegaba después
            const auto glideFilterOct = filterKeyPerSemi * glideSemis;
            const auto glideNow = glideSemis; // Osc 3 Fixed lo descuenta
            glideSemis *= glideCoef;
            pitchEnvValue *= pitchEnvCoef;

            // Aftertouch suavizado (5 ms, como la rueda)
            if (usePressure || matrix.uses[ModMatrix::srcAftertouch])
                pressureSmoothed += controlCoef * (juce::jmax (polyPressure, channelPressure) - pressureSmoothed);
            const auto pressureVibrato = usePressure ? atVibrato * pressureSmoothed : 0.0f;
            if (usePressure)
                amp *= 1.0f + atAmp * pressureSmoothed;

            // LFO 1 (también fuente del PWM, de la rueda de modulación y del vibrato por aftertouch)
            if (lfoOn || modSmoothed > 1.0e-4f || mix.pwmDepth > 0.0f || pressureVibrato > 1.0e-4f || matrix.uses[ModMatrix::srcLfo1])
            {
                const auto lfo = lfo1.process (lfoShape, lfoInc, rng);
                lfoValue = lfo;
                semis += (modSmoothed + pressureVibrato) * lfo; // rueda / aftertouch: vibrato ±1 st
                if (lfoOn)
                {
                    if (lfoTarget == 0)      semis += 2.0f * lfoDepth * lfo;
                    else if (lfoTarget == 1) amp *= 1.0f - lfoDepth * (0.5f - 0.5f * lfo);
                    else                     lfoOctaves = 2.0f * lfoDepth * lfo;
                }
            }

            // LFO 2: mismos alcances que el 1 (±2 st, tremolo total, ±2 oct); PWM ±0,45 de ancho; Osc 2 ±2 st
            float pwmFromLfo2 = 0.0f, osc2Semis = 0.0f, osc1Semis = 0.0f, wtPosMod = 0.0f;
            if (usePressure)
                lfoOctaves += 3.0f * atFilter * pressureSmoothed;
            float lfo2Value = 0.0f;
            if (lfo2On || matrix.uses[ModMatrix::srcLfo2])
                lfo2Value = lfo2.process (lfo2Shape, lfo2Inc, rng);
            if (lfo2On)
            {
                const auto l2 = lfo2Value;
                switch (lfo2Target)
                {
                    case 0:  semis += 2.0f * lfo2Depth * l2; break;
                    case 1:  amp *= 1.0f - lfo2Depth * (0.5f - 0.5f * l2); break;
                    case 2:  lfoOctaves += 2.0f * lfo2Depth * l2; break;
                    case 3:  pwmFromLfo2 = 0.45f * lfo2Depth * l2; break;
                    case 5:  wtPosMod = 0.5f * lfo2Depth * l2; break;
                    default: osc2Semis = 2.0f * lfo2Depth * l2; break;
                }
            }
            // Matriz de modulación (Dsp/ModMatrix.h): fuentes de esta voz -> desplazamientos por destino
            std::array<float, ModMatrix::numDestinations> mtx {};
            if (matrix.active())
            {
                std::array<float, ModMatrix::numSources> src {};
                src[ModMatrix::srcLfo1] = lfoValue;
                src[ModMatrix::srcLfo2] = lfo2Value;
                src[ModMatrix::srcFilterEnv] = filterEnvValue;
                src[ModMatrix::srcAmpEnv] = ampEnvValue;
                src[ModMatrix::srcVelocity] = noteVelocity;
                src[ModMatrix::srcKeyTrack] = juce::jlimit (-1.0f, 1.0f, keyOctaves / 5.0f);
                src[ModMatrix::srcModWheel] = wheelSmoothed;
                src[ModMatrix::srcAftertouch] = pressureSmoothed;
                src[ModMatrix::srcTimbre] = timbreSmoothed;
                // Random Fade f: el desvío aleatorio de la nota se escala con 1 - f + f·envolvente de filtro (0..1). Con f = 1, ataque
                // 0 y sustain 0 empieza entero y llega a 0 con el decay: cada nota sale de un sitio distinto y converge en el suyo
                const auto fade = params.mtxRandomFade->load();
                src[ModMatrix::srcRandom] = noteRandom * (1.0f - fade + fade * filterEnvValue);
                src[ModMatrix::srcPitchBend] = mpe ? memberBend
                                                   : bendRangeNow > 0.0f ? juce::jlimit (-1.0f, 1.0f, bendSmoothed / bendRangeNow) : 0.0f;
                if (matrix.uses[ModMatrix::srcNoise])
                {
                    // Fuente Noise: el generador con su color (sin Tone, Band ni envolvente), el mismo valor que suena en esta
                    // muestra. dt de la muestra anterior (la de esta depende de la matriz): una muestra de retraso en el reloj
                    // del LFSR. LFSR ±0,577 -> ±1; rosa y Crackle recortados a ±1
                    if (! noiseModReady)
                    {
                        noiseMod = nextNoise (lastDt);
                        noiseModReady = true;
                    }
                    const auto lfsrNoise = mix.noiseColor == 2 || mix.noiseColor == 3;
                    src[ModMatrix::srcNoise] = juce::jlimit (-1.0f, 1.0f, noiseMod * (lfsrNoise ? 1.7321f : 1.0f));
                }
                // Fuentes Osc 2 / Osc 3: su forma (con su signo de Saw Down y el PW de Osc 1 en Osc 2; Osc 3 al 50 %) en la fase
                // de esta muestra, antes de avanzar (la misma que suena ahora), con PolyBLEP y el incremento de la muestra
                // anterior (el de esta depende de la matriz). Sin su nivel ni su Mute: el oscilador como fuente de modulación,
                // como el Osc 3 del Minimoog. Sin la forma del triángulo (TriSym/TriRound; tiene estado y ya la avanza el audio)
                if (matrix.uses[ModMatrix::srcOsc2])
                    src[ModMatrix::srcOsc2] = mix.osc2Sign * oscillator (mix.osc2Wave, osc2Phase, lastDt2,
                                                                         juce::jlimit (0.05f, 0.95f, mix.osc2Pw), true);
                if (matrix.uses[ModMatrix::srcOsc3])
                    src[ModMatrix::srcOsc3] = mix.subSign * oscillator (mix.subWave, subPhase, lastDt * lastSubRatio, mix.osc3Pw, true);
                matrix.compute (src, mtx);
                lastMtx = mtx;
                lastSrc = src;
                semis += mtx[ModMatrix::dstPitch];
                osc1Semis = mtx[ModMatrix::dstOsc1Pitch];
                osc2Semis += mtx[ModMatrix::dstOsc2Pitch];
                lfoOctaves += mtx[ModMatrix::dstCutoff];
                wtPosMod += mtx[ModMatrix::dstWtPosition];
                amp *= juce::jmax (0.0f, 1.0f + mtx[ModMatrix::dstVolume]);
            }
            if (semis != 0.0f)
                freq *= std::exp2 (semis / 12.0);
            // Osc 1 Pitch (matriz): mueve Osc 1 (y su oscilador complejo); Osc 2 y Osc 3, que siguen a Osc 1, lo descuentan
            // (osc2Mul y mix.subRatio más abajo). El sync de Osc 2 sigue a Osc 1: Poly-Mod con sync, como el Prophet-5
            const auto osc1Mul = osc1Semis != 0.0f ? std::exp2 (osc1Semis / 12.0) : 1.0;
            freq *= osc1Mul;

            if (drift > 0.0f)
            {
                // Deriva evaluada cada 64 muestras (1,3 ms a 48 kHz) en el instante siguiente, con rampa lineal entre medias
                if (--driftCountdown <= 0)
                {
                    driftCountdown = driftHop;
                    float nextVoice, nextOsc2, nextOsc3;
                    updateDrift (start + driftHop, nextVoice, nextOsc2, nextOsc3);
                    driftStep = (nextVoice - driftCents) / (float) driftHop;
                    osc2DriftStep = (nextOsc2 - osc2DriftCents) / (float) driftHop;
                    osc3DriftStep = (nextOsc3 - osc3DriftCents) / (float) driftHop;
                }
                driftCents += driftStep;
                osc2DriftCents += osc2DriftStep;
                osc3DriftCents += osc3DriftStep;
                freq *= std::exp2 ((staticCents + drift * driftCents) / 1200.0);
            }

            const auto dt = freq / sampleRate;
            lastDt = dt;
            float left = 0.0f, right = 0.0f;

            // PWM desde el LFO (cualquier destino): ancho ±pwmDepth alrededor de Pulse Width, acotado a 5–95 %
            // La misma modulación mueve el ancho de Osc 2 alrededor del suyo (osc2PulseWidth); Osc 3, sin modulación
            const auto pwMod = mix.pwmDepth * lfoValue + pwmFromLfo2 + mtx[ModMatrix::dstPulseWidth];
            const auto pw = juce::jlimit (0.05f, 0.95f, mix.pulseWidth + pwMod);
            const auto pw2 = juce::jlimit (0.05f, 0.95f, mix.osc2Pw + pwMod);
            complex.pw = pw;
            if (matrix.targets[ModMatrix::dstFmIndex]) complex.fmIndex = fmIndexBase + mtx[ModMatrix::dstFmIndex];
            if (matrix.targets[ModMatrix::dstTimbre])  complex.timbre = juce::jlimit (0.0f, 1.0f, timbreBase + mtx[ModMatrix::dstTimbre]);
            if (matrix.targets[ModMatrix::dstAmDepth])   complex.am = juce::jlimit (0.0f, 1.0f, amBase + mtx[ModMatrix::dstAmDepth]);
            if (matrix.targets[ModMatrix::dstSymmetry])  complex.symmetry = juce::jlimit (-1.0f, 1.0f, symmetryBase + mtx[ModMatrix::dstSymmetry]);
            if (matrix.targets[ModMatrix::dstTimbreMod]) complex.timbreMod = juce::jlimit (0.0f, 1.0f, timbreModBase + mtx[ModMatrix::dstTimbreMod]);
            // Osc 2: deriva propia (desafinación fija y 1/f) además de seguir a Osc 1, y su posición WT. Antes de Osc 1: el
            // Complex puede usarlo como modulador (mismos valores que lee renderMonoSources más abajo)
            const auto osc2Drift = drift > 0.0f ? std::exp2 ((osc2StaticCents + drift * osc2DriftCents) / 1200.0) : 1.0;
            auto osc2Mul = (osc2Semis != 0.0f ? std::exp2 (osc2Semis / 12.0) : 1.0) * osc2Drift / osc1Mul;
            if (duo)
                if (const auto hi = params.duoHigh[(size_t) juce::jlimit (0, (int) params.duoHigh.size() - 1, start)]; hi > (float) getCurrentlyPlayingNote())
                    osc2Mul *= std::exp2 ((hi - (float) getCurrentlyPlayingNote()) / 12.0);
            if (mix.osc2Table != nullptr)
                mix.osc2WtPos = juce::jlimit (0.0f, 1.0f, osc2WtPositionBase + mtx[ModMatrix::dstOsc2WtPosition]);
            // Osc 3 desde la matriz, solo en esta muestra (se restauran tras renderMonoSources): afinación y posición WT. Antes del
            // Complex, que lo lee como modulador (externalModulator usa mix.subRatio y mix.osc3WtPos)
            const auto savedSubRatio = mix.subRatio;
            // Osc 3 Fixed: relación respecto a C4 en lugar de a la nota (sin su glide); la rueda, la deriva y la matriz siguen
            const auto baseSub = osc3Fixed ? savedSubRatio * 261.6256 / (frequency * std::exp2 ((double) glideNow / 12.0)) : savedSubRatio;
            mix.subRatio = baseSub;
            const auto savedOsc3WtPos = mix.osc3WtPos;
            // Deriva propia de Osc 3 (además de seguir a Osc 1, como Osc 2)
            const auto osc3Drift = drift > 0.0f ? std::exp2 ((osc3StaticCents + drift * osc3DriftCents) / 1200.0) : 1.0;
            if (drift > 0.0f)
                mix.subRatio = baseSub * osc3Drift;
            if (matrix.targets[ModMatrix::dstOsc3Pitch])
                mix.subRatio = baseSub * osc3Drift * std::exp2 (mtx[ModMatrix::dstOsc3Pitch] / 12.0);
            if (osc1Mul != 1.0)
                mix.subRatio /= osc1Mul; // Osc 3 no sigue a Osc 1 Pitch
            if (matrix.targets[ModMatrix::dstOsc3WtPosition])
                mix.osc3WtPos = juce::jlimit (0.0f, 1.0f, savedOsc3WtPos + mtx[ModMatrix::dstOsc3WtPosition]);
            // Ruido de modulador: una muestra del generador de la voz (su color), retenida en las dos submuestras del Complex; la
            // salida de Noise de renderMonoSources usa la misma (el generador avanza una vez por muestra)
            if (noiseModulates && ! noiseModReady) // con la fuente Noise de la matriz ya está calculado
            {
                noiseMod = nextNoise (dt);
                noiseModReady = true;
            }

            if (complex.on)
            {
                // Oscilador complejo a 2x: dos submuestras (FM, AM, sync y wavefolder a 2·fs) y diezmado por FIR
                // de media banda. Medido en réplica (folder, Timbre 100 %, seno 1,27 kHz): aliasing audible
                // -53 dB a 1x -> -88 dB a 2x. Latencia del FIR: 15 muestras a 2·fs = 0,16 ms a 48 kHz.
                for (int sub = 0; sub < 2; ++sub)
                {
                    float subL = 0.0f, subR = 0.0f, firstMod = 0.0f;
                    double ph0[konisimd::kLanes], mp0[konisimd::kLanes];
                    std::copy (std::begin (lanes.phase), std::end (lanes.phase), ph0);
                    std::copy (std::begin (lanes.modPhase), std::end (lanes.modPhase), mp0);
                    konisimd::ComplexArgs args { complex.wave, complex.modWave, complex.ratio, complex.fmIndex,
                                                 (double) complex.am, (double) complex.pw, complex.sync };
                    args.modSign = complex.modSign;
                    args.fixedDtM = complex.fixedDtM;
                    args.laneOut = foldEach;
                    if (externalMod)
                    {
                        externalModulator (sub, dt, osc2Mul, pw2, args);
                        if (complex.modLpCoef > 0.0) // Mod LP sobre el modulador externo (un solo valor para todos los carriles)
                        {
                            modLpExt += complex.modLpCoef * (args.extMod - modLpExt);
                            args.extMod = modLpExt;
                        }
                    }
                    if (simd)
                    {
                        konisimd::complexStepAvx2 (lanes, args, 0.5 * dt, subL, subR, firstMod);
                    }
                    else
                    {
                        for (size_t u = 0; u < (size_t) numUnison; ++u)
                        {
                            float mod;
                            const auto s = complexSample (u, 0.5 * dt * (numUnison == 1 ? 1.0 : lanes.ratio[u]), mod, args);
                            if (u == 0)
                                firstMod = mod;
                            if (foldEach)
                                lanes.out[u] = s;
                            subL += s * (numUnison == 1 ? 1.0f : lanes.gainL[u]);
                            subR += s * (numUnison == 1 ? 1.0f : lanes.gainR[u]);
                        }
                    }

                    // minBLEP a 2·fs: la cola de los saltos anteriores y luego los saltos de este paso (vuelta, flancos y
                    // reinicio del sync), escalados por la AM y por la ganancia de cada carril
                    if (foldEach)
                        for (size_t pair = 0; pair < laneBlep.size(); ++pair)
                            laneBlep[pair].pop (lanes.out[2 * pair], lanes.out[2 * pair + 1]);
                    else
                        complexBlep.pop (subL, subR);
                    if (complex.sign < 0.0f) // portadora Saw Down: la sierra invertida (antes del wavefolder, que no es impar)
                    {
                        subL = -subL;
                        subR = -subR;
                    }
                    for (int u = 0; u < numUnison; ++u)
                    {
                        // Instante de la vuelta del modulador dentro de la submuestra: interno, desde su fase inicial; externo,
                        // desde lo recorrido tras la vuelta (extPhaseEnd / extDtM submuestras)
                        const auto dtM = args.external ? args.extDtM : complex.fixedDtM > 0.0 ? complex.fixedDtM
                                                       : 0.5 * dt * lanes.ratio[u] * complex.ratio;
                        const auto wrapped = args.external ? args.extWrapped : mp0[u] + dtM >= 1.0;
                        const auto at = args.external ? juce::jlimit (0.0, 1.0, 1.0 - args.extPhaseEnd / dtM) : (1.0 - mp0[u]) / dtM;
                        const auto amGain = (1.0f - complex.am) + complex.am * (float) lanes.mod[u];
                        if (foldEach) // cada carril, en su canal de laneBlep (dos por cola) y sin su ganancia
                        {
                            MinBlep::syncedStep (laneBlep[(size_t) u / 2], complex.wave, ph0[u], lanes.inc[u], complex.sync && wrapped,
                                                 wrapped ? at : 1.0, complex.pw, u % 2 == 0 ? amGain : 0.0f, u % 2 == 0 ? 0.0f : amGain);
                            continue;
                        }
                        const auto gL = (numUnison == 1 ? 1.0f : lanes.gainL[u]) * amGain;
                        const auto gR = (numUnison == 1 ? 1.0f : lanes.gainR[u]) * amGain;
                        MinBlep::syncedStep (complexBlep, complex.wave, ph0[u], lanes.inc[u], complex.sync && wrapped,
                                             wrapped ? at : 1.0, complex.pw, gL, gR);
                    }

                    // Wavefolder (Timbre) con modulación de timbre desde el modulador del primer oscilador
                    const auto t = juce::jlimit (0.0f, 1.0f, complex.timbre + complex.timbreMod * 0.5f * firstMod);
                    if (foldEach)
                        foldLanes (subL, subR);
                    else if (complex.fold259)
                    {
                        float wetL = 0.0f, wetR = 0.0f;
                        subL = foldBuchla (subL, t, fold259Last[0], wetL);
                        subR = numUnison > 1 ? foldBuchla (subR, t, fold259Last[1], wetR) : subL;
                        fold259Lp[0] += complex.foldCoef * (wetL - fold259Lp[0]);
                        fold259Lp[1] = numUnison > 1 ? fold259Lp[1] + complex.foldCoef * (wetR - fold259Lp[1]) : fold259Lp[0];
                        subL += fold259Lp[0];
                        subR += fold259Lp[1];
                    }
                    else if (t > 0.0f)
                    {
                        subL = fold (subL, t);
                        subR = numUnison > 1 ? fold (subR, t) : subL;
                    }
                    decimator.push (subL, subR);
                }

                decimator.output (left, right);
                left  = blockDc (left, foldDc[0]);
                right = numUnison > 1 ? blockDc (right, foldDc[1]) : left;
            }
            else if (numUnison == 1)
            {
                left = right = oscillator (wave, lanes.phase[0], dt, pw, false);
                if (tri1)
                    left = right = mix.osc1Tri (left);
            }
            else if (simd)
            {
                double ph0[konisimd::kLanes];
                std::copy (std::begin (lanes.phase), std::end (lanes.phase), ph0);
                if (tri1)
                    konisimd::unisonStepAvx2 (lanes, wave, dt, (double) pw, left, right, mix.osc1Tri.a, mix.osc1Tri.r, mix.osc1Tri.m);
                else
                    konisimd::unisonStepAvx2 (lanes, wave, dt, (double) pw, left, right); // avanza las fases
                osc1Blep.pop (left, right);
                for (int u = 0; u < numUnison; ++u)
                    MinBlep::segment (osc1Blep, wave, ph0[u], dt * lanes.ratio[u], 0.0, 1.0, pw, lanes.gainL[u], lanes.gainR[u]);
            }
            else
            {
                for (size_t u = 0; u < (size_t) numUnison; ++u)
                {
                    auto s = oscillator (wave, lanes.phase[u], dt * lanes.ratio[u], pw, false);
                    if (tri1)
                        s = mix.osc1Tri (s);
                    left  += s * lanes.gainL[u];
                    right += s * lanes.gainR[u];
                }
            }

            if (! complex.on && ! simd)
                osc1Blep.pop (left, right);
            if (! complex.on && osc1Sign < 0.0f) // Saw Down: la sierra invertida (con sus correcciones minBLEP)
            {
                left = -left;
                right = -right;
            }
            if (ss1) // Super Saw: pasa-altos en la fundamental de la sierra central (también con el Complex)
                ssHpf1.process (dt, left, right);

            // Mezclador: Osc 1 (con unísono/complejo, estéreo) + Osc 2, sub, ruido y sample (mono, al centro)
            // (nyquistGain: la fundamental de Osc 1 no se pliega por encima de Nyquist; el Complex, con FM / AM / sync y su propio
            // sobremuestreo, va aparte)
            const auto osc1Gain = (matrix.targets[ModMatrix::dstOsc1Level] ? juce::jlimit (0.0f, 1.0f, mix.osc1Level + mtx[ModMatrix::dstOsc1Level]) * osc1Gate
                                                                           : mix.osc1Level)
                                * (complex.on ? 1.0f : nyquistGain (dt));
            left  *= osc1Gain;
            right *= osc1Gain;
            tapSource (Params::srcOsc1, std::max (std::abs (left), std::abs (right)));
            const auto savedOsc2Level = mix.osc2Level, savedSubLevel = mix.subLevel, savedNoiseLevel = mix.noiseLevel; // la matriz los mueve solo en esta muestra
            if (matrix.targets[ModMatrix::dstOsc2Level])  mix.osc2Level = juce::jlimit (0.0f, 1.0f, savedOsc2Level + mtx[ModMatrix::dstOsc2Level]) * osc2Gate;
            if (matrix.targets[ModMatrix::dstOsc3Level])  mix.subLevel = juce::jlimit (0.0f, 1.0f, savedSubLevel + mtx[ModMatrix::dstOsc3Level]) * osc3Gate;
            if (matrix.targets[ModMatrix::dstNoiseLevel]) mix.noiseLevel = juce::jlimit (0.0f, 1.0f, savedNoiseLevel + mtx[ModMatrix::dstNoiseLevel]) * noiseGate;
            noisePostSample = 0.0f;
            float uniL = 0.0f, uniR = 0.0f; // unísono de Osc 2 / Osc 3 (estéreo; 0 con 1 copia)
            auto monoSources = renderMonoSources (dt, pw2, osc2Mul, keepOscPhases, uniL, uniR);
            noiseModReady = false; // sin usar (Noise a 0 o renderMonoSources sin trabajo): la muestra siguiente calcula otra
            mix.osc2Level = savedOsc2Level;
            mix.subLevel = savedSubLevel;
            mix.noiseLevel = savedNoiseLevel;
            mix.subRatio = savedSubRatio;
            mix.osc3WtPos = savedOsc3WtPos;
            if (sampleLevel > 0.0f)
                monoSources += tapSource (Params::srcSample, sampleLevel * sample.render (dt, blockSample));
            if (stringLevel > 0.0f && stringActive)
                monoSources += tapSource (Params::srcString, stringLevel * renderString (dt));
            if (blockWavetable != nullptr)
                monoSources += tapSource (Params::srcWavetable, wtLevel * nyquistGain (dt)
                                                                * renderWavetable (*blockWavetable, dt, juce::jlimit (0.0f, 1.0f, wtPositionBase + wtPosMod)));
            left  += monoSources + uniL;
            right += monoSources + uniR;
            if (toBus) // mezcla de esta nota al bus: velocidad (nivel / 0,2), compuerta de tecla y paneo; el VCA lo pone la voz del bus
            {
                const auto pk = (size_t) juce::jlimit (0, paraLast, start);
                const auto g = level * 5.0f * paraGate;
                params.paraBusL[pk] += left * g * voicePanL;
                params.paraBusR[pk] += right * g * voicePanR;
                left = right = 0.0f;
            }
            else if (fromBus)
            {
                const auto pk = (size_t) juce::jlimit (0, paraLast, start);
                left = params.paraBusL[pk];
                right = params.paraBusR[pk];
            }
            // Feedback: la salida de la muestra anterior (tras el VCA, sin paneo) vuelve al mezclador por el preamplificador
            // (fbDrive y su recorte, abajo en la toma) y los dos paso altos de 15,39 Hz del Minimoog antes del VCA (fbHpCoef; acoplo de la
            // entrada externa; sin él la continua de la saturación se acumularía). La toma va sin el nivel de la voz (0,2 ·
            // velocidad), solo con la envolvente y la modulación de volumen: el Minimoog no tiene velocidad. Hasta el formato 26
            // la ley era Feedback · tanh(toma), tope 1 (un oscilador): no llegaba al truco real (el EXT del Minimoog, unas 5
            // veces); los presets y estados anteriores se migran con la misma ganancia en pequeña señal (PresetManager.h)
            if (fbGain > 0.0f)
            {
                left  += fbL;
                right += fbR;
            }

            if (satOn && satPre && ! toBus) // saturación de esta voz antes del filtro (Pre-filter): el filtro suaviza lo que añade
            {
                satGain += satGStep; satOut += satOutStep; satWet += satWetStep;
                stepSatShape();
                left  = satL.process (satMode, left, satGain, satOut, satWet, vcaHpfCoef, satStages, satShape);
                right = satR.process (satMode, right, satGain, satOut, satWet, vcaHpfCoef, satStages, satShape);
            }

            if (filterOn && ! toBus)
            {
                const auto baseNow = cutoffKnob == cutoffKnobTarget ? baseCutoff : cutoffKnob * cutoffSpread * cutoffKeyMul;
                const auto fc = juce::jlimit (20.0f, maxCutoff,
                                              baseNow * std::exp2 (envOctaves * filterEnvValue + lfoOctaves + glideFilterOct));
                auto kNow = k, compNow = inputComp, driveNow = driveGain, normNow = driveNorm, wetNow = cleanWet; // resonancia y drive (matriz)
                if (matrix.targets[ModMatrix::dstResonance])
                {
                    kNow = juce::jlimit (0.0f, 4.4f, k + mtx[ModMatrix::dstResonance]);
                    compNow = 1.0f + bassComp * kNow;
                }
                if (matrix.targets[ModMatrix::dstDrive])
                {
                    driveNow = juce::Decibels::decibelsToGain (26.0f * juce::jlimit (0.0f, 1.0f, driveBase + mtx[ModMatrix::dstDrive]));
                    normNow = 1.0f / std::sqrt (driveNow);
                    wetNow = juce::jmin (1.0f, 4.0f * juce::jlimit (0.0f, 1.0f, driveBase + mtx[ModMatrix::dstDrive]));
                }
                const auto g = std::tan (juce::MathConstants<float>::pi * fc / (float) sampleRate);

                // Escala 0,5 al entrar y x2 al salir: con drive 0 la saturación apenas actúa (tanh(0,5) = 0,46).
                // En estéreo cada canal tiene su ladder (mismo coeficiente g: el coste extra es un process())
                // compNow compensa la pérdida de la banda pasante del ladder con resonancia; los demás modelos no la tienen
                const auto comp = filterMode < VoiceFilters::svfLp ? compNow : 1.0f;
                auto runFilter = [&] (VoiceFilters::VoiceFilter& f, float x)
                {
                    auto in = std::tanh (driveNow * 0.5f * x) * normNow;
                    if (cleanDrive)
                        in = 0.5f * x + wetNow * (in - 0.5f * x);
                    return 2.0f * f.process (comp * in + thermalNoise(), g, kNow, filterMode, fc, (float) sampleRate, filterSpread);
                };
                if (ladderQuality == 0) // Classic: la ruta original, sin cambios
                {
                    left  = runFilter (filter, left);
                    right = stereo ? runFilter (filterR, right) : left;
                }
                else
                {
                    // Balanced (2x + ADAA en la tanh de entrada) y High Quality (4x): drive + ladder a N·fs entre el interpolador
                    // y el diezmador IIR de media banda de VoiceSat (4x = dos etapas 2x). g se calcula a la tasa interna, así que la
                    // respuesta sigue la bilineal a N·fs: por encima del corte deja pasar más agudos que Classic (p. ej. LP 24 a
                    // 8 kHz: +3,4 dB a 12 kHz y +11,6 dB a 16 kHz, medido). Retardo de grupo del par IIR a 48 kHz: 3,6 → 11,6
                    // muestras (2x) y 5,4 → 13,8 (4x) de 0,1 a 20 kHz; no se comunica como latencia
                    const auto factor = ladderQuality == 1 ? 2 : 4;
                    const auto adaa = ladderQuality == 1;
                    const auto rateOs = (float) sampleRate * (float) factor;
                    const auto gOs = std::tan (juce::MathConstants<float>::pi * fc / rateOs);
                    auto stage = [&] (VoiceFilters::VoiceFilter& f, LadderOs& o, double xs)
                    {
                        const auto x = (float) xs;
                        const auto a = (double) (driveNow * 0.5f * x);
                        float sat, linear;
                        if (adaa) // ADAA1 (VoiceSaturator.h): (F(a) - F(a')) / (a - a'), F = log cosh
                        {
                            const auto F = VoiceSat::logCosh (a), d = a - o.ax;
                            sat = (float) (std::abs (d) > 1.0e-5 ? (F - o.af) / d : std::tanh (0.5 * (a + o.ax)));
                            o.ax = a; o.af = F;
                            // Rama lineal de Clean Drive alineada con la ADAA: en su límite lineal la ADAA da la media de dos
                            // muestras (retardo de media muestra y cos(πf/N·fs)); la rama lineal hace lo mismo, a la tasa interna
                            linear = 0.25f * (x + o.xPrev);
                            o.xPrev = x;
                        }
                        else
                        {
                            sat = std::tanh ((float) a);
                            linear = 0.5f * x;
                        }
                        auto in = sat * normNow;
                        if (cleanDrive)
                            in = linear + wetNow * (in - linear);
                        return (double) (2.0f * f.process (comp * in + thermalNoise(), gOs, kNow, filterMode, fc, rateOs, filterSpread));
                    };
                    auto runOs = [&] (VoiceFilters::VoiceFilter& f, LadderOs& o, float x)
                    {
                        const auto [e, od] = o.u1.process ((double) x);
                        if (factor == 2)
                        {
                            const auto s0 = stage (f, o, e);
                            const auto s1 = stage (f, o, od);
                            return (float) o.d1.process (s0, s1);
                        }
                        const auto [e0, o0] = o.u2.process (e);
                        const auto [e1, o1] = o.u2.process (od);
                        const auto s0 = stage (f, o, e0);
                        const auto s1 = stage (f, o, o0);
                        const auto s2 = stage (f, o, e1);
                        const auto s3 = stage (f, o, o1);
                        const auto a = o.d2.process (s0, s1);
                        const auto b = o.d2.process (s2, s3);
                        return (float) o.d1.process (a, b);
                    };
                    left  = runOs (filter, osL, left);
                    right = stereo ? runOs (filterR, osR, right) : left;
                }
            }

            if (noisePostSample != 0.0f && ! toBus) // Noise en Post Filter: tras el filtro (sí pasa por la saturación Post-filter y el VCA)
            {
                left  += noisePostSample;
                right += noisePostSample;
            }

            if (satOn && ! satPre && ! toBus) // saturación de esta voz, tras el filtro y antes del VCA (Post-filter)
            {
                satGain += satGStep; satOut += satOutStep; satWet += satWetStep;
                stepSatShape();
                left = satL.process (satMode, left, satGain, satOut, satWet, vcaHpfCoef, satStages, satShape);
                if (filterOn && ! stereo) { right = left; satR.mirror (satL, satStages); } // filtro mono: R = L (mitad de coste; R sigue al día)
                else right = satR.process (satMode, right, satGain, satOut, satWet, vcaHpfCoef, satStages, satShape);
            }

            if (fbGain > 0.0f) // toma del feedback: la voz tras el VCA (antes del paneo), con su paso alto y su recorte
            {
                const auto tapGain = level > 1.0e-6f ? amp / level : 0.0f; // envolvente y trémolo, sin la velocidad
                const auto hp2 = [fbHpCoef] (std::array<float, 4>& s, float x) // s: entrada y salida de cada etapa
                {
                    s[1] = fbHpCoef * (s[1] + x - s[0]);    s[0] = x;
                    s[3] = fbHpCoef * (s[3] + s[1] - s[2]); s[2] = s[1];
                    return s[3];
                };
                fbL = 4.64f * std::tanh (fbDrive * hp2 (fbHpL, left) * tapGain / 4.64f);
                fbR = 4.64f * std::tanh (fbDrive * hp2 (fbHpR, right) * tapGain / 4.64f);
            }

            auto panL = voicePanL, panR = voicePanR;
            if (matrix.targets[ModMatrix::dstPan])
            {
                const auto angle = (juce::jlimit (-1.0f, 1.0f, panBase + mtx[ModMatrix::dstPan]) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
                panL = juce::MathConstants<float>::sqrt2 * std::cos (angle);
                panR = juce::MathConstants<float>::sqrt2 * std::sin (angle);
            }
            if (vcaAnalog) // VCA Click / Leak (rama aparte: apagados, la salida no cambia ni un bit)
            {
                const auto feedIn = vcaFeed * level * ampEnvValue;
                vcaHpfY = feedIn - vcaHpfX + vcaHpfCoef * vcaHpfY;
                vcaHpfX = feedIn;
                if (std::abs (vcaHpfY) < 1.0e-9f && vcaFeed == 0.0f) vcaHpfY = vcaHpfX = 0.0f; // fin de la cola: vuelve a la rama normal
                const auto ampLeak = amp + vcaLeakGain * (1.0f - ampEnvValue);
                if (out.getNumChannels() >= 2)
                {
                    out.addSample (0, start, left * ampLeak * panL + vcaHpfY);
                    out.addSample (1, start, right * ampLeak * panR + vcaHpfY);
                }
                else
                    out.addSample (0, start, 0.5f * (left + right) * ampLeak + vcaHpfY);
            }
            else if (out.getNumChannels() >= 2)
            {
                out.addSample (0, start, left * amp * panL);
                out.addSample (1, start, right * amp * panR);
            }
            else
            {
                out.addSample (0, start, 0.5f * (left + right) * amp);
            }

            ++start;
            if (! complex.on && ! simd) // modo complejo: avanzan en complexSample (FM y sync); AVX2: dentro de la ruta SIMD
            {
                for (size_t u = 0; u < (size_t) numUnison; ++u)
                {
                    MinBlep::segment (osc1Blep, wave, lanes.phase[u], dt * (numUnison == 1 ? 1.0 : lanes.ratio[u]), 0.0, 1.0, pw,
                                      numUnison == 1 ? 1.0f : lanes.gainL[u], numUnison == 1 ? 1.0f : lanes.gainR[u]);
                    lanes.phase[u] += dt * (numUnison == 1 ? 1.0 : lanes.ratio[u]);
                    lanes.phase[u] -= std::floor (lanes.phase[u]); // [0, 1) aunque el paso supere un ciclo
                }
            }

            // Con VCA Leak la voz sigue sonando a ese nivel hasta que se reutiliza; con VCA Click, hasta que el paso alto del
            // feedthrough se apaga (cortarlo antes sería un clic digital)
            // Paraphonic: acaba al cerrarse su tecla o, si fue la última, cuando la envolvente compartida llega a 0 sin teclas
            // La voz del bus no acaba: la para el procesador al salir de Paraphonic
            const auto envDone = fromBus ? false : para ? paraGate <= 0.0f || (params.paraHeld == 0 && paraRaw <= 0.0f) : ! adsr.isActive();
            if (envDone && vcaLeakGain <= 0.0f && std::abs (vcaHpfY) < 1.0e-6f)
            {
                vcaHpfX = vcaHpfY = 0.0f;
                clearCurrentNote();
                break;
            }
        }
        lastRenderEnd = params.randomClock.timeline + start; // Free Running: instante en que la voz dejó de avanzar
        if (matrix.active()) // anillos de modulación de la UI: valores de esta voz al final del bloque
        {
            for (size_t d = 0; d < lastMtx.size(); ++d)
                params.liveMod[d].store (lastMtx[d], std::memory_order_relaxed);
            params.liveModTick.fetch_add (1, std::memory_order_relaxed);
            const auto card = (size_t) juce::jlimit (0, Params::liveVoices - 1, cardIndex); // un punto por voz en los mandos
            for (size_t d = 0; d < lastMtx.size(); ++d)
                params.liveModVoice[card][d].store (lastMtx[d], std::memory_order_relaxed);
            params.liveVoiceTick[card].fetch_add (1, std::memory_order_relaxed);
            for (size_t s = 0; s < lastSrc.size(); ++s) // lámparas piloto: valor de cada fuente
                params.liveSrc[s].store (lastSrc[s], std::memory_order_relaxed);
        }
    }

private:
    struct ComplexParams
    {
        bool on = false, sync = false;
        int wave = 0, modWave = 0, modSource = 0; // modSource: 0 modulador interno, 1 Osc 2, 2 Osc 3
        float sign = 1.0f;     // portadora Saw Down: -1
        double modSign = 1.0;  // modulador interno Saw Down: -1
        double ratio = 1.0;
        double fmIndex = 0.0;
        float am = 0.0f, timbre = 0.0f, symmetry = 0.0f, timbreMod = 0.0f;
        float pw = 0.5f; // ancho de pulso actual (PWM), también para el principal en modo complejo
        double modLpCoef = 0.0; // pasa-bajos del modulador (Mod LP) a 2·fs; 0 = apagado
        double fixedDtM = 0.0;  // modulador interno a frecuencia fija (Fixed Hz): ciclos por submuestra a 2·fs; 0 = Ratio
        bool fold259 = false;   // plegador del Buchla 259 en lugar del senoidal
        float foldCoef = 0.0f;  // su paso bajo de salida a 2·fs
    };
    double modLpLane[konisimd::kLanes] {}; // estado del Mod LP del modulador interno, por carril del unísono
    double modLpExt = 0.0;                  // y del externo (Osc 2 u Osc 3)

    // Oscilador complejo (estilo Buchla 259) para el oscilador u del unísono. dtP = incremento de fase del principal.
    //  FM lineal que atraviesa cero: f = f_p + I·f_m·m(t) -> dt = dtP + I·dtM·m; con dt < 0 la fase retrocede.
    //  AM / ring: s·((1 - a) + a·m); a = 1 es modulación en anillo.
    //  Sync duro: al reiniciarse el modulador, la fase del principal vuelve a 0 más el tiempo transcurrido desde el
    //  reinicio (modPhase / dtM muestras), para no cuantizar el instante de sync a la muestra.
    //  Modulador externo (args.external, Osc 2 u Osc 3): su valor, incremento y vuelta llegan dados (externalModulator) y
    //  la fase interna del modulador no avanza.
    float complexSample (size_t u, double dtP, float& modOut, const konisimd::ComplexArgs& args)
    {
        const auto dtM = args.external ? args.extDtM : complex.fixedDtM > 0.0 ? complex.fixedDtM : dtP * complex.ratio;
        auto m = args.external ? (float) args.extMod : (float) complex.modSign * oscillator (complex.modWave, lanes.modPhase[u], dtM);
        if (! args.external && complex.modLpCoef > 0.0) // Mod LP del modulador interno, por carril
        {
            modLpLane[u] += complex.modLpCoef * ((double) m - modLpLane[u]);
            m = (float) modLpLane[u];
        }
        modOut = m;

        const auto dtInst = dtP + complex.fmIndex * dtM * (double) m;
        auto s = oscillator (complex.wave, lanes.phase[u], std::abs (dtInst), complex.pw, false);
        s *= (1.0f - complex.am) + complex.am * m;
        lanes.inc[u] = dtInst;
        lanes.mod[u] = m;

        auto wrapped = args.extWrapped;
        auto modEnd = args.extPhaseEnd;
        if (! args.external)
        {
            lanes.modPhase[u] += dtM;
            wrapped = lanes.modPhase[u] >= 1.0;
            lanes.modPhase[u] -= std::floor (lanes.modPhase[u]); // Ratio 16 en notas altas: más de un ciclo por muestra
            modEnd = lanes.modPhase[u];
        }

        lanes.phase[u] += dtInst;
        lanes.phase[u] -= std::floor (lanes.phase[u]); // envuelve en ambos sentidos
        if (complex.sync && wrapped)
        {
            lanes.phase[u] = modEnd / dtM * std::abs (dtInst); // > 1 si la portadora da más de un ciclo por muestra
            lanes.phase[u] -= std::floor (lanes.phase[u]);
        }

        return s;
    }

    // Modulador externo del Complex (Osc 2 u Osc 3) en la submuestra sub (0, 1) de esta muestra. Se lee de la trayectoria de
    // fase del oscilador en el instante τ = sub/2 (y τ + 1/2 para su vuelta), sin tocar su estado: renderMonoSources la avanza
    // después, en la misma muestra. Osc 2 con su sync: se reinicia en f = (1 - syncPhase)/dt y desde ahí su fase es
    // (τ - f)·dt2 (en τ = 1, el syncPhase/dt·dt2 de renderMonoSources). El valor es la forma de onda evaluada a 2·fs con
    // PolyBLEP (como el modulador interno), no la salida minBLEP del oscilador audible.
    //  Osc 2 y Osc 3 siguen el mismo código, cada uno con su fase, su incremento, su sync, su forma y su tabla o su sample (la
    //  cuadrada de Osc 3 va al 50 %). Ruido (modSource 3): el valor de noiseMod, retenido en las dos submuestras; incremento
    //  nominal el de la nota (escala del índice FM, como un modulador interno a Ratio 1) y sin vuelta (Mod Sync no actúa).
    void externalModulator (int sub, double dt, double osc2Mul, float pw, konisimd::ComplexArgs& a) const
    {
        a.external = true;
        if (complex.modSource == 3)
        {
            a.extMod = (double) noiseMod;
            a.extDtM = 0.5 * dt;
            a.extWrapped = false;
            a.extPhaseEnd = 0.0;
            return;
        }
        // Familia y miembro: 1 / 2 el oscilador de Osc 2 / Osc 3; 4 / 6 su Wavetable; 5 / 7 su Sample (mismas fase e incremento)
        const auto src = complex.modSource;
        const auto osc2 = src == 1 || src == 4 || src == 5;
        const auto member = src == 1 || src == 2 ? 0 : src == 4 || src == 6 ? 1 : 2; // 0 oscilador, 1 Wavetable, 2 Sample
        const auto t0 = 0.5 * sub, t1 = t0 + 0.5;
        const auto inc = osc2 ? dt * mix.osc2Ratio * osc2Mul // = dt2 de renderMonoSources
                              : dt * mix.subRatio;           // = dt3
        const auto phase = osc2 ? osc2Phase : subPhase;
        const auto syncs = (osc2 ? mix.osc2Sync : mix.osc3Sync) && syncPhase + dt >= 1.0;
        const auto f = (1.0 - syncPhase) / dt;
        const auto unwrapped = [&] (double t) { return syncs && t >= f ? (t - f) * inc : phase + t * inc; };
        const auto u0 = unwrapped (t0), u1 = unwrapped (t1);
        const auto reset = syncs && t0 < f && f <= t1;
        const auto p0 = u0 - std::floor (u0);
        a.extDtM = 0.5 * inc;
        a.extWrapped = reset || std::floor (u1) > std::floor (u0);
        a.extPhaseEnd = u1 - std::floor (u1);
        const auto wave = osc2 ? mix.osc2Wave : mix.subWave;
        if (member == 2)
        {
            // Sample: el cursor en el instante τ (tras el reinicio del sync, desde Start), con su final, su bucle y el fundido de
            // Length; la fase nominal del oscilador sigue dando el incremento (escala del índice FM) y la vuelta (Mod Sync)
            a.extMod = 0.0;
            const auto& r = osc2 ? osc2Sample : osc3Sample;
            const auto* blockData = osc2 ? mix.osc2Sample : mix.osc3Sample;
            if (blockData != nullptr && r.owner == blockData)
            {
                const auto afterReset = syncs && t0 >= f;
                // (con Keep Length, la posición del ancla: el modulador sigue la lectura sin cambio de tono)
                const auto p = ! (afterReset ? ! r.cut : r.playing) ? -1.0
                             : afterReset ? r.placeFrom (r.loopStart, 1, (t0 - f) * inc * r.data->sampleRate / r.rootHz * r.rateScale)
                                          : r.placeFrom (r.pos, r.dir, t0 * inc * r.data->sampleRate / r.rootHz * r.rateScale);
                if (p >= 0.0)
                    a.extMod = r.valueAt (p) * r.fade();
            }
        }
        else if (member == 0)
            a.extMod = (osc2 ? mix.osc2Sign : mix.subSign) * oscillator (wave, p0, a.extDtM, osc2 ? pw : mix.osc3Pw, true);
        else
        {
            const auto* table = osc2 ? mix.osc2Table : mix.osc3Table;
            a.extMod = table != nullptr ? readWavetable (*table, p0, a.extDtM, osc2 ? mix.osc2WtPos : mix.osc3WtPos) : 0.0;
        }
    }

    // Wavefolder senoidal: f(v) = sin(a·v), v = x + Symmetry/2, a = π/2·(1 + 9·Timbre). Se evalúa a 2·fs.
    // Mezcla con la entrada en el primer 10 % de Timbre (sin salto al activarlo).
    // ADAA1 descartado tras medir: con entradas con saltos (sierra) empeoraba el aliasing (-27 dB) al promediar
    // a través de la discontinuidad.
    float fold (float x, float timbreAmount) const
    {
        const auto a = juce::MathConstants<float>::halfPi * (1.0f + 9.0f * timbreAmount);
        const auto folded = std::sin (a * (x + 0.5f * complex.symmetry));
        const auto w = juce::jmin (1.0f, timbreAmount * 10.0f);
        return x + w * (folded - x);
    }

    // Plegador del Buchla 259 (Dsp/Buchla259.h) con los mismos mandos: 0,6 V (aún recto) a Timbre 0 % y 6 V (las cinco celdas
    // plegando) al 100 %, más Symmetry/2 de continua, y la misma entrada gradual. Devuelve la parte sin plegar y deja en wet la
    // plegada, que pasa por el paso bajo del circuito. Ganancia 1/2 por voltio: el valor eficaz del plegador senoidal (media de
    // seno y sierra en Do4, Timbre 0-100 %, calculado: -2,6 dB; el senoidal, -2,8; con 1/3, la ganancia unidad a 0,6 V, -6,1)
    float foldBuchla (float x, float timbreAmount, double& last, float& wet) const
    {
        const auto w = juce::jmin (1.0f, timbreAmount * 10.0f);
        const auto v = 0.6 * (1.0 + 9.0 * (double) timbreAmount) * ((double) x + 0.5 * (double) complex.symmetry);
        wet = w * 0.5f * (float) Buchla259::process (v, last);
        return x * (1.0f - w);
    }

    // Fold Per Voice: cada carril del unísono se pliega por separado, con su modulador en T.Mod, y después se mezcla con sus
    // ganancias (la mezcla del unísono de siempre). Sin él, se pliega la suma y las voces intermodulan
    void foldLanes (float& left, float& right)
    {
        left = right = 0.0f;
        float wetL = 0.0f, wetR = 0.0f;
        for (size_t u = 0; u < (size_t) numUnison; ++u)
        {
            auto x = complex.sign * lanes.out[u];
            const auto t = juce::jlimit (0.0f, 1.0f, complex.timbre + complex.timbreMod * 0.5f * (float) lanes.mod[u]);
            if (complex.fold259)
            {
                float wet = 0.0f;
                x = foldBuchla (x, t, laneFoldLast[u], wet);
                wetL += wet * lanes.gainL[u];
                wetR += wet * lanes.gainR[u];
            }
            else if (t > 0.0f)
                x = fold (x, t);
            left += x * lanes.gainL[u];
            right += x * lanes.gainR[u];
        }
        if (complex.fold259)
        {
            fold259Lp[0] += complex.foldCoef * (wetL - fold259Lp[0]);
            fold259Lp[1] += complex.foldCoef * (wetR - fold259Lp[1]);
            left += fold259Lp[0];
            right += fold259Lp[1];
        }
    }

    void resetLaneFold()
    {
        for (auto& ring : laneBlep) ring.reset();
        laneFoldLast = {};
    }

    // Bloqueo de DC a 10 Hz tras el folder (Symmetry pliega de forma asimétrica y genera DC)
    struct DcState { float x = 0.0f, y = 0.0f; };

    float blockDc (float x, DcState& st) const
    {
        const auto coef = 1.0f - juce::MathConstants<float>::twoPi * 10.0f / (float) getSampleRate();
        st.y = x - st.x + coef * st.y;
        st.x = x;
        return st.y;
    }

    // Diezmador 2:1 estéreo: FIR de media banda de 31 coeficientes (ventana de Kaiser, β = 7), fase lineal.
    // Ganancia DC 1; los coeficientes pares respecto al centro (salvo él) son 0 -> 16 productos por canal.
    struct Decimator
    {
        static constexpr int taps = 31;

        static const std::array<float, taps>& coefficients() { return halfbandCoefficients(); }

        void reset() { history = {}; pos = 0; }

        void push (float l, float r)
        {
            history[0][(size_t) pos] = l;
            history[1][(size_t) pos] = r;
            pos = (pos + 1) % taps;
        }

        void output (float& l, float& r) const
        {
            const auto& h = coefficients();
            float accL = 0.0f, accR = 0.0f;
            for (int k = 0; k < taps; ++k)
            {
                const auto c = h[(size_t) k];
                if (c == 0.0f) continue;
                const auto idx = (size_t) ((pos - 1 - k + taps) % taps);
                accL += c * history[0][idx];
                accR += c * history[1][idx];
            }
            l = accL;
            r = accR;
        }

        std::array<std::array<float, taps>, 2> history {};
        int pos = 0;
    };

    struct MixParams
    {
        float osc1Level = 1.0f, pulseWidth = 0.5f, osc2Pw = 0.5f, osc3Pw = 0.5f, pwmDepth = 0.0f, osc2Level = 0.0f, subLevel = 0.0f, noiseLevel = 0.0f;
        int osc2Wave = saw, subWave = square; // subWave: forma de Osc 3 (códigos de osc2WaveFromChoice, como osc2Wave)
        float osc2Sign = 1.0f, subSign = 1.0f; // Saw Down: -1 (en el nivel: la forma y sus saltos minBLEP)
        double osc2Ratio = 1.0, subRatio = 0.5;
        bool osc2Sync = false, osc3Sync = false;
        int noiseColor = 0; // 0 blanco, 1 rosa, 2 LFSR largo, 3 LFSR corto, 4 Crackle, 5 marrón (Brown), 6 azul (Blue),
                            // 7 violeta (Violet), 8 gris (Grey), 9 Velvet
        bool noisePost = false; // Path: Post Filter
        float osc2WtLevel = 0.0f, osc2SmpLevel = 0.0f, osc3WtLevel = 0.0f, osc3SmpLevel = 0.0f; // familias (con Mute / Solo)
        bool osc2SampleOn = false, osc3SampleOn = false; // su Sample avanza (nivel puesto o modulador del Complex)
        const WavetableData* osc2Table = nullptr; // modo Wavetable: tabla del bloque y posición de esta muestra
        float osc2WtPos = 0.0f;
        const SampleData* osc2Sample = nullptr; // modo Sample: fichero del bloque
        const WavetableData* osc3Table = nullptr; // Osc 3, igual (posición por bloque)
        float osc3WtPos = 0.0f;
        const SampleData* osc3Sample = nullptr;
        TriShape osc1Tri, osc2Tri, osc3Tri;     // forma del triángulo (TriSym, TriRound); inactiva a 0 %
    };

    // Fuentes mono del mezclador. dt = incremento de fase de Osc 1 (con vibrato y drift), así Osc 2 y el sub los siguen.
    //  Osc 2: dt·2^(oct + (semi + fine/100)/12); sync duro a la fundamental de Osc 1 (fase de referencia sin unísono ni FM),
    //    reiniciando con la fracción de muestra transcurrida desde el reinicio.
    //  Osc 3: dt·2^(oct + (semi + fine/100)/12) (osc3Ratio); seno, triángulo, sierra o cuadrada al 50 % (por defecto, la cuadrada
    //    una octava por debajo: el sub de siempre), las mezclas, o su propia tabla o su propio sample; mismo sync que Osc 2 (osc3Sync). minBLEP en sierra y
    //    cuadrada, como Osc 1 y Osc 2.
    //  Ruido: blanco uniforme (RMS 0,577) o rosa (filtro "refined" de Paul Kellet, musicdsp.org); medido en réplica:
    //    plano ±0,2 dB por banda de octava de 125 Hz a 4 kHz (-0,7 dB a 8 kHz); ×0,3277 iguala su RMS al del blanco.
    // keepPhases: Osc 2 u Osc 3 modulan el Complex; sus fases avanzan aunque su nivel sea 0 (o estén en Mute o fuera del Solo).
    //  Con el ruido de modulador, la salida de Noise usa el valor ya calculado (noiseModReady)
    // Medidores del Mixer: pico de cada fuente en este bloque (tras su nivel, antes del filtro y sin las colas minBLEP) y
    // publicación al empezar el bloque siguiente, como máximo entre voces (Params::sourcePeak)
    float tapSource (int k, float v)
    {
        srcPeak[(size_t) k] = std::max (srcPeak[(size_t) k], std::abs (v));
        return v;
    }
    void publishSourcePeaks()
    {
        if (busInput) // la voz del bus parafónico no publica sus osciladores (no suenan: su mezcla es el bus)
        {
            srcPeak.fill (0.0f);
            return;
        }
        for (size_t k = 0; k < srcPeak.size(); ++k)
        {
            if (srcPeak[k] <= 0.0f) continue;
            auto& shared = params.sourcePeak[k];
            auto seen = shared.load (std::memory_order_relaxed);
            while (srcPeak[k] > seen && ! shared.compare_exchange_weak (seen, srcPeak[k], std::memory_order_relaxed)) {}
            srcPeak[k] = 0.0f;
        }
    }
    std::array<float, Params::numSourceIndices> srcPeak {};

    // uniL / uniR: la forma de Osc 2 / Osc 3 con unísono (2+ copias), en estéreo; con 1 copia va en la suma mono de siempre
    float renderMonoSources (double dt, float pw, double osc2Mul, bool keepPhases, float& uniL, float& uniR)
    {
        float out = 0.0f, unused = 0.0f;
        monoBlep.pop (out, unused); // cola minBLEP de Osc 2 y sub (saltos de muestras anteriores)
        if (numUnison2 > 1 || numUnison3 > 1)
            uniBlep.pop (uniL, uniR); // y la de sus carriles de unísono
        if (mix.osc2Level <= 0.0f && mix.subLevel <= 0.0f && mix.noiseLevel <= 0.0f && ! keepPhases
            && mix.osc2WtLevel <= 0.0f && mix.osc3WtLevel <= 0.0f && ! mix.osc2SampleOn && ! mix.osc3SampleOn)
        {
            syncPhase += dt; // mantiene la referencia de sync en fase aunque Osc 2 esté a 0
            syncPhase -= std::floor (syncPhase);
            return out;
        }

        const auto dt2 = dt * mix.osc2Ratio * osc2Mul;
        lastDt2 = dt2;
        lastSubRatio = mix.subRatio;
        // Niveles de Osc 2 y Osc 3 (y sus wavetables) con nyquistGain: la forma y sus saltos minBLEP, con el mismo factor
        const auto g2 = nyquistGain (dt2), g3 = nyquistGain (dt * mix.subRatio);
        const auto lvl2 = mix.osc2Level * g2 * mix.osc2Sign, lvl3 = mix.subLevel * g3 * mix.subSign; // con el signo de Saw Down
        const auto wtLvl2 = mix.osc2WtLevel * g2, wtLvl3 = mix.osc3WtLevel * g3;

        if (mix.osc2Level > 0.0f && numUnison2 > 1)
            unisonLanesStep (osc2Lanes, numUnison2, mix.osc2Wave, mix.osc2Tri, dt, dt2, pw, lvl2, mix.osc2Sync, Params::srcOsc2, uniL, uniR,
                             ss2 ? &ssHpf2 : nullptr);
        else if (mix.osc2Level > 0.0f)
        {
            const auto s = oscillator (mix.osc2Wave, osc2Phase, dt2, pw, false);
            out += tapSource (Params::srcOsc2, lvl2 * (mix.osc2Tri.active && mix.osc2Wave == triangle ? mix.osc2Tri (s) : s));
        }
        // Familia de Osc 2: su Wavetable, con la fase y el incremento del oscilador (mix.osc2Table puede faltar: calla)
        if (mix.osc2WtLevel > 0.0f && mix.osc2Table != nullptr)
            out += tapSource (Params::srcOsc2Wt, wtLvl2 * (readWavetable (*mix.osc2Table, osc2Phase, dt2, mix.osc2WtPos)
                                                           + glottalBreath (*mix.osc2Table, osc2Phase, mix.osc2WtPos, breath2)));
        // Su Sample (y el de Osc 3, abajo): avanza siempre que está activo (también en Mute o como modulador del Complex), como
        // una fase. Con sync, el salto entre el valor en el instante del reinicio (syncAt = (1 - syncPhase)/dt, la misma
        // referencia para Osc 2 y Osc 3) y el de Start se mide antes de avanzar y se corrige con minBLEP más abajo
        const auto syncNow = syncPhase + dt >= 1.0;
        const auto syncAt = syncNow ? (1.0 - syncPhase) / dt : 1.0;
        const auto osc2SampleJump = mix.osc2SampleOn ? sampleSyncJump (osc2Sample, mix.osc2Sample, mix.osc2SmpLevel, mix.osc2Sync, syncNow, dt2, syncAt) : 0.0f;
        if (mix.osc2SampleOn)
            out += tapSource (Params::srcOsc2Sample, mix.osc2SmpLevel * osc2Sample.render (dt2, mix.osc2Sample));

        // Osc 3: mismas formas que Osc 2, con su ancho de pulso propio (osc3PulseWidth, sin modulación), y su familia
        const auto dt3 = dt * mix.subRatio;
        if (mix.subLevel > 0.0f && numUnison3 > 1)
            unisonLanesStep (osc3Lanes, numUnison3, mix.subWave, mix.osc3Tri, dt, dt3, mix.osc3Pw, lvl3, mix.osc3Sync, Params::srcOsc3, uniL, uniR,
                             ss3 ? &ssHpf3 : nullptr);
        else if (mix.subLevel > 0.0f)
        {
            const auto s = oscillator (mix.subWave, subPhase, dt3, mix.osc3Pw, false);
            out += tapSource (Params::srcOsc3, lvl3 * (mix.osc3Tri.active && mix.subWave == triangle ? mix.osc3Tri (s) : s));
        }
        if (mix.osc3WtLevel > 0.0f && mix.osc3Table != nullptr)
            out += tapSource (Params::srcOsc3Wt, wtLvl3 * (readWavetable (*mix.osc3Table, subPhase, dt3, mix.osc3WtPos)
                                                           + glottalBreath (*mix.osc3Table, subPhase, mix.osc3WtPos, breath3)));
        const auto osc3SampleJump = mix.osc3SampleOn ? sampleSyncJump (osc3Sample, mix.osc3Sample, mix.osc3SmpLevel, mix.osc3Sync, syncNow, dt3, syncAt) : 0.0f;
        if (mix.osc3SampleOn)
            out += tapSource (Params::srcOsc3Sample, mix.osc3SmpLevel * osc3Sample.render (dt3, mix.osc3Sample));

        if (mix.noiseLevel > 0.0f)
        {
            const auto n = noiseModReady ? noiseMod : nextNoise (dt); // con el ruido de modulador, el mismo valor (renderNextBlock)
            noiseModReady = false;
            const auto s = tapSource (Params::srcNoise, mix.noiseLevel * shapeNoise (n, dt));
            if (mix.noisePost)
                noisePostSample = s;
            else
                out += s;
        }

        // Saltos de este paso para el minBLEP: Osc 2 y Osc 3 (con su reinicio si la referencia da la vuelta)
        {
            const auto syncWraps = syncPhase + dt >= 1.0;
            if (mix.osc2Level > 0.0f && numUnison2 == 1) // con unísono, sus saltos ya van en unisonLanesStep
                MinBlep::syncedStep (monoBlep, mix.osc2Wave, osc2Phase, dt2, mix.osc2Sync && syncWraps,
                                     syncWraps ? (1.0 - syncPhase) / dt : 1.0, pw, lvl2, lvl2);
            // Wavetable: la tabla ya está limitada en banda (mipmaps); solo el reinicio del sync es un salto: tabla(0) - tabla(fase
            // en el instante del reinicio), con la misma posición y el mismo nivel de mipmap
            if (mix.osc2WtLevel > 0.0f && mix.osc2Table != nullptr && mix.osc2Sync && syncWraps)
                tableSyncJump (*mix.osc2Table, osc2Phase, dt, dt2, mix.osc2WtPos, wtLvl2);
            // Sample: el mismo tratamiento (el fichero ya está limitado en banda por su nivel diezmado)
            if (osc2SampleJump != 0.0f)
                monoBlep.add (syncAt, osc2SampleJump * mix.osc2SmpLevel, osc2SampleJump * mix.osc2SmpLevel);
            // Osc 3: igual. Sin sync, syncedStep es el segment (0, 1) de siempre (bit a bit)
            if (mix.subLevel > 0.0f && numUnison3 == 1)
                MinBlep::syncedStep (monoBlep, mix.subWave, subPhase, dt3, mix.osc3Sync && syncWraps,
                                     syncWraps ? (1.0 - syncPhase) / dt : 1.0, mix.osc3Pw, lvl3, lvl3);
            if (mix.osc3WtLevel > 0.0f && mix.osc3Table != nullptr && mix.osc3Sync && syncWraps)
                tableSyncJump (*mix.osc3Table, subPhase, dt, dt3, mix.osc3WtPos, wtLvl3);
            if (osc3SampleJump != 0.0f)
                monoBlep.add (syncAt, osc3SampleJump * mix.osc3SmpLevel, osc3SampleJump * mix.osc3SmpLevel);
        }

        // Avance de fases (después de leer: mismo convenio que Osc 1)
        syncPhase += dt;
        const auto syncWrapped = syncPhase >= 1.0;
        syncPhase -= std::floor (syncPhase);
        osc2Phase += dt2;
        osc2Phase -= std::floor (osc2Phase);
        if (mix.osc2Sync && syncWrapped)
        {
            osc2Phase = syncPhase / dt * dt2; // > 1 si Osc 2 da más de un ciclo por muestra (por encima de fs)
            osc2Phase -= std::floor (osc2Phase);
            if (mix.osc2SampleOn) // de nuevo desde Start, en el instante exacto: lo recorrido tras el reinicio
                osc2Sample.restart (syncPhase / dt * dt2, mix.osc2Sample);
        }
        subPhase += dt3;
        subPhase -= std::floor (subPhase);
        if (mix.osc3Sync && syncWrapped)
        {
            subPhase = syncPhase / dt * dt3;
            subPhase -= std::floor (subPhase);
            if (mix.osc3SampleOn)
                osc3Sample.restart (syncPhase / dt * dt3, mix.osc3Sample);
        }

        return out;
    }

    // Una muestra del unísono de Osc 2 / Osc 3 (2-7 copias, l): la forma ingenua de cada carril, con su relación y su panorama,
    // sumada en estéreo (outL / outR); sus saltos al minBLEP estéreo uniBlep (ya leído para esta muestra) y el avance de sus
    // fases, con el reinicio del sync (la misma referencia syncPhase que el oscilador sin unísono, aún sin avanzar).
    // gain = nivel con el signo de Saw Down y nyquistGain del oscilador sin desafinar. Ruta AVX2 con 3+ copias sin sync
    // (unisonStepAvx2 suma y avanza las fases; inactivos: ganancia 0). La fase del oscilador (osc2Phase / subPhase) sigue
    // siendo la de referencia sin desafinar: sync, matriz, modulador del Complex y sus Wavetable / Sample
    // hpf: el pasa-altos de la Super Saw (nullptr sin ella). Filtra la suma ingenua de los carriles; sus correcciones minBLEP
    // van por uniBlep, compartido con el otro oscilador, sin filtrar: son cortas y casi solo de agudos (un polo en f0 deja
    // pasar 4·f0 a -0,26 dB, calculado), así que el error queda por debajo de eso mientras f0 < fs/8
    void unisonLanesStep (konisimd::UnisonLanes& l, int count, int wave, const TriShape& tri, double dt, double dtOsc,
                          float pwOsc, float gain, bool sync, int source, float& outL, float& outR, SuperSaw::Hpf* hpf = nullptr)
    {
        const auto shaped = tri.active && wave == triangle;
        const auto syncWraps = syncPhase + dt >= 1.0;
        const auto reset = sync && syncWraps;
        const auto at = syncWraps ? (1.0 - syncPhase) / dt : 1.0;
        float sL = 0.0f, sR = 0.0f;
        if (! reset && count >= 3 && simdActive())
        {
            double ph0[konisimd::kLanes];
            std::copy (std::begin (l.phase), std::end (l.phase), ph0);
            if (shaped)
                konisimd::unisonStepAvx2 (l, wave, dtOsc, (double) pwOsc, sL, sR, tri.a, tri.r, tri.m);
            else
                konisimd::unisonStepAvx2 (l, wave, dtOsc, (double) pwOsc, sL, sR);
            for (int u = 0; u < count; ++u)
                MinBlep::segment (uniBlep, wave, ph0[u], dtOsc * l.ratio[u], 0.0, 1.0, pwOsc, gain * l.gainL[u], gain * l.gainR[u]);
        }
        else
        {
            // Fase de reinicio del sync: lo recorrido tras la vuelta de la referencia (syncPhase / dt muestras), por carril
            const auto next = syncPhase + dt;
            const auto since = (next - std::floor (next)) / dt;
            for (int u = 0; u < count; ++u)
            {
                const auto inc = dtOsc * l.ratio[u];
                auto s = oscillator (wave, l.phase[u], inc, pwOsc, false);
                if (shaped)
                    s = tri (s);
                sL += s * l.gainL[u];
                sR += s * l.gainR[u];
                MinBlep::syncedStep (uniBlep, wave, l.phase[u], inc, reset, at, pwOsc, gain * l.gainL[u], gain * l.gainR[u]);
                l.phase[u] += inc;
                if (reset)
                    l.phase[u] = since * inc;
                l.phase[u] -= std::floor (l.phase[u]);
            }
        }
        if (hpf != nullptr)
            hpf->process (dtOsc, sL, sR);
        sL *= gain;
        sR *= gain;
        tapSource (source, std::max (std::abs (sL), std::abs (sR)));
        outL += sL;
        outR += sR;
    }

    // Sync de un oscilador en modo Wavetable: salto tabla(0) - tabla(fase en el instante del reinicio) al minBLEP
    void tableSyncJump (const WavetableData& table, double phase, double dt, double dtOsc, float position, float gain)
    {
        const auto f = (1.0 - syncPhase) / dt;
        auto ta = phase + dtOsc * f;
        ta -= std::floor (ta);
        const auto jump = readWavetable (table, 0.0, dtOsc, position) - readWavetable (table, ta, dtOsc, position);
        monoBlep.add (f, jump * gain, jump * gain);
    }

    // Una muestra del generador de ruido de la voz con su color (salida de Noise y modulador Noise del Complex)
    float nextNoise (double dt)
    {
        const auto w = 2.0f * rng.nextFloat() - 1.0f;
        float n = w;
        if (mix.noiseColor == 2 || mix.noiseColor == 3)
        {
            // LFSR de 15 bits (nesdev APU_Noise): realimentación bit0 XOR bit1 (largo) o bit0 XOR bit6 (corto), desplazamiento a la
            // derecha y realimentación en el bit 14. Salida ±1 según el bit 0 (×0,577: mismo RMS que el blanco uniforme)
            const auto shortMode = mix.noiseColor == 3;
            lfsrPhase += dt * (shortMode ? 93.0 : 8.0);
            if (lfsrPhase >= 64.0) // tope de trabajo por muestra: a esa velocidad la salida ya es ruido sin periodo audible
                lfsrPhase = 63.0 + (lfsrPhase - std::floor (lfsrPhase));
            while (lfsrPhase >= 1.0)
            {
                lfsrPhase -= 1.0;
                const auto fb = (lfsr ^ (lfsr >> (shortMode ? 6 : 1))) & 1u;
                lfsr = (lfsr >> 1) | (fb << 14);
            }
            n = (lfsr & 1u) ? 0.577f : -0.577f;
        }
        else if (mix.noiseColor == 1)
        {
            n = nextPink (w);
        }
        else if (mix.noiseColor == 5)
        {
            // Brown (marrón, -6 dB/oct): integrador con fuga, polo a 20 Hz (brownA = e^(-2π·20/fs)); brownK = √(1 - a²) deja la
            // varianza de la entrada: mismo RMS que el blanco. Medido en réplica (Python, 8 s): RMS 0,576 a 48 kHz, 0,558 a 96 kHz;
            // pendiente -5,5..-6,0 dB por octava de 63 Hz a 8 kHz (-4,7 en la de 16 kHz a 48 kHz)
            brownZ = brownA * brownZ + brownK * w;
            n = brownZ;
        }
        else if (mix.noiseColor == 6)
        {
            // Blue (azul, +3 dB/oct): diferencia del rosa (+6 dB/oct sobre -3). ×1,6825 iguala su RMS al del blanco (réplica:
            // 1,6825 a 48 kHz, 1,6817 a 96 kHz). Pendiente medida +2,6..+3,3 dB por octava de 63 Hz a 8 kHz; en la de 16 kHz a
            // 48 kHz, +1,5 (la diferencia es 2·sin(π·f/fs), no lineal, cerca de Nyquist)
            const auto p = nextPink (w);
            n = 1.6825f * (p - bluePrev);
            bluePrev = p;
        }
        else if (mix.noiseColor == 7)
        {
            // Violet (violeta, +6 dB/oct): diferencia del blanco; ×0,7071 iguala su RMS (la diferencia de dos muestras
            // independientes tiene el doble de varianza). Medido en réplica: +5,5..+6,3 dB por octava de 31,5 Hz a 8 kHz
            n = 0.70711f * (w - violetPrev);
            violetPrev = w;
        }
        else if (mix.noiseColor == 8)
        {
            // Grey (gris): blanco por la inversa de la ponderación A (IEC 61672: polos en 20,6 Hz (doble), 107,7 Hz, 737,9 Hz y
            // 12194 Hz), con los 4 ceros de DC de A llevados a 20 Hz (la inversa exacta es infinita en DC) y sin la parte de
            // 12194 Hz (arriba queda plano). 4 secciones de 1.er orden (s + z)/(s + 2π·20) por bilineal; 0 dB a 1 kHz y ×0,2280:
            // mismo RMS que el blanco. Medido en réplica, relativo a 1 kHz frente a la inversa de A: ±1,3 dB de 63 Hz a 4 kHz;
            // 31,5 Hz -5,3 dB (por los polos de 20 Hz); 8 kHz -2,7 dB y 16 kHz -8,4 dB (sin la parte de 12194 Hz)
            auto x = w;
            for (size_t k = 0; k < greyB0.size(); ++k)
            {
                const auto y = greyB0[k] * x + greyB1[k] * greyX1[k] - greyA1[k] * greyY1[k];
                greyX1[k] = x;
                greyY1[k] = y;
                x = y;
            }
            n = greyGain * x;
        }
        else if (mix.noiseColor == 9)
        {
            // Velvet (Karjalainen y Järveläinen 2007; Välimäki et al. 2013): un impulso ±1 en una posición al azar de cada celda
            // de velvetTd muestras (densidad = fs / velvetTd, con Tone); el resto, ceros. Sin normalizar al RMS del blanco: los
            // impulsos son ±1 por definición (a 2000 por segundo y 48 kHz, -9,0 dB frente al blanco, medido en réplica)
            n = velvetHit == 0 ? (rng.nextFloat() < 0.5f ? -1.0f : 1.0f) : 0.0f;
            --velvetHit;
            velvetRemain -= 1.0f;
            if (velvetRemain <= 0.0f)
            {
                velvetRemain += velvetTd;
                velvetHit = (int) (rng.nextFloat() * velvetTd);
            }
        }
        else if (mix.noiseColor == 4)
        {
            // Crackle (diseño propio): chasquidos de Poisson (probabilidad crackleProb por muestra; densidad con Tone) y cada uno,
            // una ráfaga de ruido blanco con caída exponencial de 0,25 ms y amplitud 0,25..1,5 (u²: más flojos que fuertes)
            if (rng.nextFloat() < crackleProb)
            {
                const auto u = rng.nextFloat();
                crackleEnv = 0.25f + 1.25f * u * u;
            }
            n = crackleEnv * w;
            crackleEnv *= crackleCoef;
        }
        return n;
    }

    // |H|² analógico de Grey en f (Hz), relativo a 1 kHz sin normalizar (para Tone y Band; nextNoise usa la versión digital)
    static double greyMag2 (double f)
    {
        const auto w = juce::MathConstants<double>::twoPi * f, p = juce::MathConstants<double>::twoPi * 20.0;
        double m = 1.0;
        for (const auto z0 : greyZeros)
        {
            const auto z = juce::MathConstants<double>::twoPi * z0;
            m *= (w * w + z * z) / (w * w + p * p);
        }
        return m;
    }

    // Rosa: filtro "refined" de Paul Kellet (musicdsp.org) sobre el blanco w, ×0,3277 (RMS del blanco)
    float nextPink (float w)
    {
        pink[0] = 0.99886f * pink[0] + w * 0.0555179f;
        pink[1] = 0.99332f * pink[1] + w * 0.0750759f;
        pink[2] = 0.96900f * pink[2] + w * 0.1538520f;
        pink[3] = 0.86650f * pink[3] + w * 0.3104856f;
        pink[4] = 0.55000f * pink[4] + w * 0.5329522f;
        pink[5] = -0.7616f * pink[5] - w * 0.0168980f;
        const auto n = 0.3277f * (pink[0] + pink[1] + pink[2] + pink[3] + pink[4] + pink[5] + pink[6] + w * 0.5362f);
        pink[6] = w * 0.115926f;
        return n;
    }

    // Ajustes por bloque del bloque Noise (Tone, Band, envolvente, Crackle). Normalización de Tone y Band: la potencia en
    // 20 Hz–20 kHz queda como la de la entrada, con la fórmula analítica para blanco (densidad plana) o rosa (1/f) según el
    // color (LFSR y Crackle, como blanco). Comprobado contra la respuesta exacta de los filtros discretos (réplica en Python,
    // 48 y 96 kHz): Tone ±0,5 dB en todo el recorrido; Band de 0 a -2,5 dB (rosa con Q 0,5, el peor caso)
    void prepareNoise (double fs)
    {
        noiseFs = fs;
        const auto colour = mix.noiseColor;
        const auto pinkIn = colour == 1, crackle = colour == 4, brownIn = colour == 5, blueIn = colour == 6, violetIn = colour == 7,
                   greyIn = colour == 8, velvetIn = colour == 9;
        brownA = (float) std::exp (-juce::MathConstants<double>::twoPi * 20.0 / fs);
        brownK = std::sqrt (1.0f - brownA * brownA);
        if (greyIn && fs != greyFs) // coeficientes de Grey por fs (bilineal de (s + z)/(s + p)) y 0 dB a 1 kHz
        {
            greyFs = fs;
            const auto K = 2.0 * fs, p = juce::MathConstants<double>::twoPi * 20.0;
            double mag2At1k = 1.0;
            for (size_t k = 0; k < greyZeros.size(); ++k)
            {
                const auto z = juce::MathConstants<double>::twoPi * greyZeros[k];
                greyB0[k] = (float) ((K + z) / (K + p));
                greyB1[k] = (float) ((z - K) / (K + p));
                greyA1[k] = (float) ((p - K) / (K + p));
                const auto w1k = juce::MathConstants<double>::twoPi * 1000.0;
                mag2At1k *= (w1k * w1k + z * z) / (w1k * w1k + p * p);
            }
            greyGain = (float) (0.2280 / std::sqrt (mag2At1k));
        }
        const auto b = std::min (20000.0, 0.5 * fs), lo = 20.0;
        mix.noisePost = (int) params.noisePath->load() == 1;
        // Blanco y Crackle: potencia fija por muestra, así que su densidad en Hz cae con fs (-3 dB a 96 kHz, -6 dB a 192 kHz en
        // la banda audible); ×√(fs / 48 kHz) por encima de 48 kHz la devuelve. A 44,1 y 48 kHz, ×1 (sin cambios). El rosa (filtro de
        // Kellet: ±0,3 dB por octava de 44,1 a 192 kHz, calculado) y el LFSR (reloj ligado a la nota) no dependen de fs
        noiseFsGain = (colour == 0 || crackle || greyIn) ? (float) std::sqrt (std::max (1.0, fs / 48000.0)) : 1.0f;
        // Por encima de 48 kHz, el mismo nivel audible (20 Hz - 20 kHz) que a 48 kHz, para los colores que dependen de fs. Velvet:
        // impulsos por segundo fijos, su potencia audible cae con 1/fs² (×fs/48 kHz). Blue y Violet: la diferencia de dos muestras
        // (|H|² = 4·sin²(π·f/fs)) baja con fs; la ganancia es la raíz del cociente de ∫ S(f)·sin²(π·f/fs) df en la banda (a 48 kHz y
        // a fs), con S = 1/f (rosa) o 1 (blanco; además su densidad cae con 1/fs). Réplica: Blue -5,1 dB y Violet -7,9 dB a 96 kHz
        // sin esta corrección
        if (velvetIn)
            noiseFsGain = (float) std::max (1.0, fs / 48000.0);
        else if ((blueIn || violetIn) && fs > 48000.0)
        {
            const auto band = [violetIn] (double rate)
            {
                double sum = 0.0;
                constexpr int steps = 400;
                for (int i = 0; i < steps; ++i) // integración en escala logarítmica de 20 Hz a 20 kHz (df = f·d ln f)
                {
                    const auto f = 20.0 * std::pow (1000.0, (i + 0.5) / steps);
                    const auto s = std::sin (juce::MathConstants<double>::pi * f / rate);
                    sum += (violetIn ? f / rate : 1.0) * s * s;
                }
                return sum;
            };
            noiseFsGain = (float) std::sqrt (band (48000.0) / band (fs));
        }
        // Velvet: densidad con Tone (como Crackle): 2000·20^t impulsos por segundo (-100 %: 100/s; 0: 2000/s, ya suena liso;
        // +100 %: 40000/s), como mucho fs / 2
        if (velvetIn)
            velvetTd = (float) (fs / std::min (0.5 * fs, 2000.0 * std::pow (20.0, (double) params.noiseTone->load())));

        const auto t = params.noiseTone->load();
        if (crackle)
        {
            // Tone = densidad de chasquidos: 2·1000^((t + 1)/2) por segundo (-100 %: 2/s, 0: 63/s, +100 %: 2000/s)
            crackleProb = (float) (2.0 * std::pow (1000.0, 0.5 * (t + 1.0f)) / fs);
            crackleCoef = (float) std::exp (-1.0 / (0.00025 * fs));
        }
        noiseToneMode = crackle || velvetIn || std::abs (t) < 1.0e-4f ? 0 : t < 0.0f ? 1 : 2;
        if (noiseToneMode != 0)
        {
            // Oscuro: pasa-bajos de 1 polo de 200 kHz (sin efecto) a 50 Hz (-6 dB/oct encima: ruido "marrón"), exponencial en |t|.
            // Brillante: pasa-altos de 1 polo de 20 Hz a 5 kHz (+6 dB/oct debajo), exponencial en t
            const auto fc = t < 0.0f ? 50.0 * std::pow (4000.0, 1.0 - (double) -t) : 20.0 * std::pow (250.0, (double) t);
            double frac; // fracción de la potencia audible que deja pasar (|H|² analógico de 1 polo)
            if (pinkIn)
            {
                const auto F = [fc, t] (double f) { const auto l = std::log1p ((f / fc) * (f / fc));
                                                     return t < 0.0f ? std::log (f) - 0.5 * l : 0.5 * l; };
                frac = (F (b) - F (lo)) / std::log (b / lo);
            }
            else if (brownIn)
            {
                // Densidad 1/f²: ∫ 1/(f²(1 + f²/fc²)) df = -1/f - atan (f/fc)/fc; total ∫ 1/f² = 1/lo - 1/b
                const auto total = 1.0 / lo - 1.0 / b;
                const auto lpPart = (total - (std::atan (b / fc) - std::atan (lo / fc)) / fc) / total;
                frac = t < 0.0f ? lpPart : 1.0 - lpPart;
            }
            else if (blueIn)
            {
                // Densidad f: ∫ f/(1 + f²/fc²) df = (fc²/2)·ln (1 + f²/fc²); total (b² - lo²)/2
                const auto lpPart = fc * fc * (std::log1p ((b / fc) * (b / fc)) - std::log1p ((lo / fc) * (lo / fc))) / (b * b - lo * lo);
                frac = t < 0.0f ? lpPart : 1.0 - lpPart;
            }
            else if (violetIn)
            {
                // Densidad f²: ∫ f²/(1 + f²/fc²) df = fc²·(f - fc·atan (f/fc)); total (b³ - lo³)/3
                const auto F = [fc] (double f) { return fc * fc * (f - fc * std::atan (f / fc)); };
                const auto lpPart = 3.0 * (F (b) - F (lo)) / (b * b * b - lo * lo * lo);
                frac = t < 0.0f ? lpPart : 1.0 - lpPart;
            }
            else if (greyIn)
            {
                // Densidad |H_grey|² (sin forma cerrada): integración numérica en escala logarítmica, 200 puntos
                double num = 0.0, den = 0.0;
                for (int i = 0; i < 200; ++i)
                {
                    const auto f = lo * std::pow (b / lo, (i + 0.5) / 200.0);
                    const auto s = greyMag2 (f) * f; // df = f·d ln f
                    const auto lp = 1.0 / (1.0 + (f / fc) * (f / fc));
                    num += s * lp;
                    den += s;
                }
                frac = t < 0.0f ? num / den : 1.0 - num / den;
            }
            else
            {
                const auto lpPart = (fc * std::atan (b / fc) - fc * std::atan (lo / fc)) / (b - lo);
                frac = t < 0.0f ? lpPart : 1.0 - lpPart;
            }
            noiseToneGain = (float) (1.0 / std::sqrt (std::max (1.0e-6, frac)));
            if (noiseToneMode == 1) // pasa-bajos por invariancia al impulso: admite fc por encima de Nyquist (c -> 1)
                noiseToneC = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * fc / fs));
            else // pasa-altos TPT (bilineal): ganancia 1 en Nyquist, como el analógico
            {
                const auto g = std::tan (juce::MathConstants<double>::pi * std::min (fc, 0.49 * fs) / fs);
                noiseToneC = (float) (g / (1.0 + g));
            }
        }

        // Band: paso banda SVF de pico unidad en la nota × 2^(st/12) (sigue bend, glide y vibrato: dt de Osc 1); Off = -25 st.
        // Ancho de banda equivalente de ruido de un paso banda de 2.º orden: (π/2)·f0/Q. Blanco: ganancia √((b - lo)·2Q / (π·f0))
        // (depende de f0: por muestra); rosa: √(Q·ln(b/lo)·2/π), fija. Tope ×100 (+40 dB)
        const auto st = params.noiseBand->load();
        noiseBandOn = st > -24.5f;
        if (noiseBandOn)
        {
            const auto q = (double) juce::jmax (0.5f, params.noiseWidth->load());
            noiseBandRatio = std::exp2 ((double) st / 12.0);
            noiseBandK = (float) (1.0 / q);
            // Ganancia² = potencia total / (densidad en f0 · (π/2)·f0/Q). Blanco: (b - lo)·2Q/(π·f0); marrón (1/f²):
            // (1/lo - 1/b)·2Q·f0/π; azul (f): (b² - lo²)·Q/(π·f0²). Por muestra: noiseBandWhiteNum · f0^noiseBandPow
            // Violeta (f²): (b³ - lo³)·2Q/(3π·f0³). Gris: potencia total (numérica) · 2Q/(π·f0·|H_grey (f0)|²), con |H|² por muestra
            double greyTotal = 0.0;
            if (greyIn)
                for (int i = 0; i < 200; ++i)
                {
                    const auto f = lo * std::pow (b / lo, (i + 0.5) / 200.0);
                    greyTotal += greyMag2 (f) * f * std::log (b / lo) / 200.0;
                }
            noiseBandWhiteNum = (float) (brownIn ? (1.0 / lo - 1.0 / b) * 2.0 * q / juce::MathConstants<double>::pi
                                         : blueIn ? (b * b - lo * lo) * q / juce::MathConstants<double>::pi
                                         : violetIn ? (b * b * b - lo * lo * lo) * 2.0 * q / (3.0 * juce::MathConstants<double>::pi)
                                         : greyIn ? greyTotal * 2.0 * q / juce::MathConstants<double>::pi
                                                  : (b - lo) * 2.0 * q / juce::MathConstants<double>::pi);
            noiseBandPow = brownIn ? 1 : blueIn ? -2 : violetIn ? -3 : greyIn ? 0 : -1; // 0: gris (|H_grey| por muestra)
            noiseBandPinkGain = pinkIn ? (float) std::min (100.0, std::sqrt (q * std::log (b / lo) * 2.0 / juce::MathConstants<double>::pi)) : 0.0f;
        }

        // Envolvente propia: ataque lineal (Attack) y caída exponencial con Decay = tiempo hasta -60 dB; Decay en su tope (Off)
        // = sin caída propia: el ruido sigue solo a la envolvente de amplitud (el VCA de la voz lo multiplica igual)
        const auto attack = params.noiseAttack->load();
        const auto decay = params.noiseDecay->load();
        noiseAttInc = attack > 0.0f ? (float) (1.0 / (attack * fs)) : 1.0f;
        noiseDecayOn = decay < 9.99f;
        noiseDecCoef = noiseDecayOn ? (float) std::exp (-6.9078 / (std::max (0.001, (double) decay) * fs)) : 1.0f;
        noiseEnvActive = attack > 0.0f || noiseDecayOn || noiseEnvStage == 0 || noiseEnv < 1.0f;
        if (! noiseEnvActive) noiseEnv = 1.0f;
    }

    // Note-on (fresh) o redisparo: el ataque del ruido empieza en 0 (nota nueva) o desde donde estaba; sin Attack, en 1
    void startNoiseEnv (bool fresh)
    {
        const auto attack = params.noiseAttack->load();
        if (attack <= 0.0f) noiseEnv = 1.0f;
        else if (fresh) noiseEnv = 0.0f;
        noiseEnvStage = 0;
        noiseEnvActive = true;
    }

    void advanceNoiseEnv()
    {
        if (noiseEnvStage == 0)
        {
            noiseEnv = std::min (1.0f, noiseEnv + noiseAttInc);
            if (noiseEnv >= 1.0f) noiseEnvStage = 1;
        }
        else if (noiseDecayOn)
            noiseEnv *= noiseDecCoef;
        else
        {
            noiseEnv = 1.0f; // Decay en Off a mitad de nota: vuelve a seguir solo a la envolvente de amplitud
            noiseEnvActive = false;
        }
    }

    // Generador -> nivel con fs -> Tone -> Band -> envolvente propia. Con todo en su valor por defecto (Tone 0, Band Off,
    // Attack 0, Decay Off) y fs <= 48 kHz devuelve n tal cual (×1,0f: bit a bit igual que antes)
    float shapeNoise (float n, double dt)
    {
        auto x = n * noiseFsGain;
        if (noiseToneMode == 1)
        {
            noiseToneZ += noiseToneC * (x - noiseToneZ);
            x = noiseToneZ * noiseToneGain;
        }
        else if (noiseToneMode == 2)
        {
            const auto v = (x - noiseToneZ) * noiseToneC;
            const auto lp = v + noiseToneZ;
            noiseToneZ = lp + v;
            x = (x - lp) * noiseToneGain;
        }
        if (noiseBandOn)
        {
            // SVF TPT (Zavalishin, "The Art of VA Filter Design", cap. 4): paso banda de pico unidad = k·v1
            const auto f0 = juce::jlimit (20.0 / noiseFs, 0.45, dt * noiseBandRatio); // en ciclos por muestra
            const auto g = (float) std::tan (juce::MathConstants<double>::pi * f0);
            const auto k = noiseBandK;
            const auto a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1;
            const auto v3 = x - noiseBandIc2;
            const auto v1 = a1 * noiseBandIc1 + a2 * v3;
            const auto v2 = noiseBandIc2 + g * v1;
            noiseBandIc1 = 2.0f * v1 - noiseBandIc1;
            noiseBandIc2 = 2.0f * v2 - noiseBandIc2;
            const auto hz = (float) (f0 * noiseFs);
            const auto perF0 = noiseBandPow == -1 ? 1.0f / hz : noiseBandPow == 1 ? hz : noiseBandPow == -2 ? 1.0f / (hz * hz)
                             : noiseBandPow == -3 ? 1.0f / (hz * hz * hz) : 1.0f / (hz * (float) greyMag2 (hz));
            const auto gain = noiseBandPinkGain > 0.0f ? noiseBandPinkGain : std::min (100.0f, std::sqrt (noiseBandWhiteNum * perF0));
            x = k * v1 * gain;
        }
        return x * noiseEnv;
    }

    void updateEnvelopes()
    {
        const auto analogCurve = (int) params.envCurve->load() == 1;
        adsr.setParameters ({ params.attack->load(), params.decay->load(), params.sustain->load(), params.release->load() }, analogCurve);

        // Envolvente de filtro: ADSR completa, con la misma curva que la de amplitud
        const auto fDecay = params.filterDecay->load();
        filterEnv.setParameters ({ params.filterAttack->load(), fDecay, params.filterSustain->load(), params.filterRelease->load() }, analogCurve);
    }

    static constexpr int maxUnison = 7;

    // Reproductor de un sample: la fuente Sample, Osc 2 y Osc 3 en modo Sample, cada uno con su fichero. Lee a
    // f / f_raíz · fs_archivo / fs_host · rateScale muestras por muestra, desde el nivel diezmado elegido al pulsar la nota
    // (relación ≤ 1,06 en ese nivel: margen de +1 semitono para vibrato y drift). Si el sample cambia durante la nota, esa
    // nota deja de leerlo (nunca usa un puntero retirado).
    // Posiciones en muestras del nivel 0, contadas en el sentido en que suena (con Reverse, desde el final del fichero).
    // Con la edición neutra (Layout.h: Fine 0, Keytrack, sin Reverse, rampas, Normalize, bucle propio, Ping-Pong ni Keep
    // Length) hace las mismas operaciones que antes de existir la edición: suena igual bit a bit
    struct SampleReader
    {
        // Edición (Edit Sample...): se toma al pulsar (startSample) y en cada bloque. Fine, Keytrack, Reverse, Normalize,
        // las rampas y Keep Length valen desde la pulsación; el bucle propio, su fundido y Ping-Pong, en vivo
        struct Edit
        {
            float fineCents = 0.0f, fadeInMs = 0.0f, fadeOutMs = 0.0f, loopStart = 0.0f, loopEnd = 1.0f, xfadeMs = 0.0f;
            bool keytrack = true, reverse = false, normalize = false, pingPong = false, keepLength = false;
        } edit;

        void setEdit (const Params::SampleEdit& e)
        {
            edit.fineCents = e.fine->load();
            edit.keytrack = e.keytrack->load() > 0.5f;
            edit.reverse = e.reverse->load() > 0.5f;
            edit.fadeInMs = e.fadeIn->load();
            edit.fadeOutMs = e.fadeOut->load();
            edit.normalize = e.normalize->load() > 0.5f;
            edit.loopStart = e.loopStart->load();
            edit.loopEnd = e.loopEnd->load();
            edit.xfadeMs = e.loopXfade->load();
            edit.pingPong = e.pingPong->load() > 0.5f;
            edit.keepLength = e.keepLength->load() > 0.5f;
        }

        // owner: lo publicado en el slot (DataSlot); data: lo que suena (owner, o la zona de un multimuestra). Las comprobaciones
        // de cambio de sample se hacen con owner
        const SampleData* owner = nullptr;
        const SampleData* data = nullptr;
        bool playing = false, loop = false;
        bool cut = false;      // terminó el fundido de Length: el sync de Osc 2 ya no lo reanuda
        bool keep = false;     // Keep Length (WSOLA) en esta nota; con sync se apaga (startSample): manda el periodo del maestro
        bool reversed = false;
        int dir = 1;           // sentido del cursor: -1 en la vuelta de Ping-Pong
        int levelIndex = 0, cutoffSamples = -1, fadeSamples = 480, elapsed = 0;
        double pos = 0.0, loopStart = 0.0, rootHz = 261.63; // loopStart: la posición de Start
        double rateScale = 1.0; // 2^(Fine/1200) · (Keytrack apagado: f_raíz / f de la nota)
        double hostRate = 48000.0;
        float gain = 1.0f;      // Normalize
        double fadeInLen = 0.0, fadeOutLen = 0.0; // rampas en muestras del fichero
        float cutFadeOut = 0.0f; // Fade Out con Length: muestras de salida antes del corte

        // hz: frecuencia de la nota al pulsarla (la de Osc 2, con su afinación, para su sample). note y velocity (0-127) eligen la
        // zona de un multimuestra; su raíz sustituye a Root y su afinación y su ganancia se suman
        void start (const SampleData* d, double hz, int root, float startFraction, float lengthMs, double hostSampleRate,
                    int note = -1, int velocity = 100)
        {
            owner = d;
            data = d;
            playing = data != nullptr;
            cut = false;
            if (! playing)
                return;

            float zoneGain = 1.0f;
            double zoneCents = 0.0;
            if (! d->zones.empty() && note >= 0)
                if (const auto* z = d->zoneFor (note, velocity); z != nullptr && z->data != nullptr)
                {
                    data = z->data.get();
                    root = z->root;
                    zoneCents = z->cents;
                    zoneGain = z->gain;
                }
            hostRate = hostSampleRate;
            rootHz = juce::MidiMessage::getMidiNoteInHertz (juce::jlimit (0, 127, root));
            rateScale = 1.0;
            if (edit.fineCents != 0.0f || zoneCents != 0.0)
                rateScale *= std::exp2 (((double) edit.fineCents + zoneCents) / 1200.0);
            if (! edit.keytrack && hz > 0.0)
                rateScale *= rootHz / hz;
            reversed = edit.reverse;
            dir = 1;
            const auto ratio = hz / rootHz * data->sampleRate / hostRate * rateScale;
            // Nivel más fino con relación de lectura ratio / 2^L <= 1,06 (SampleData). Antes se multiplicaba por 1,06: a la altura
            // de la raíz (ratio 1) se leía el nivel 1 y se perdía todo lo que hay por encima de fs/4 (medido: -9,8 dB a 18 kHz)
            levelIndex = juce::jlimit (0, SampleData::maxLevels - 1, (int) std::ceil (std::log2 (juce::jmax (1.0e-9, ratio / 1.06))));
            loopStart = juce::jlimit (0.0, (double) data->length() - 2.0, startFraction * (double) data->length());
            pos = loopStart;
            cutoffSamples = lengthMs >= 0.5f ? (int) (0.001 * lengthMs * hostRate) : -1;
            fadeSamples = (int) (0.010 * hostRate);
            elapsed = 0;
            fadeInLen = 0.001 * edit.fadeInMs * data->sampleRate;
            fadeOutLen = 0.001 * edit.fadeOutMs * data->sampleRate;
            cutFadeOut = (float) (0.001 * edit.fadeOutMs * hostRate);
            gain = zoneGain; // Normalize la sustituye
            if (edit.normalize)
            {
                // La región que suena: de Start hasta Length (en tiempo del fichero), el final del bucle o el final del fichero.
                // Tope +36 dB: un tramo casi en silencio no se dispara
                auto regionEnd = (double) data->length();
                if (lengthMs >= 0.5f)
                    regionEnd = juce::jmin (regionEnd, loopStart + 0.001 * lengthMs * data->sampleRate);
                double end, from;
                bounds (end, from);
                if (loop)
                    regionEnd = juce::jmin (regionEnd, end);
                const auto n = data->length(), a = (int) loopStart, b = (int) std::ceil (regionEnd);
                const auto peak = reversed ? data->regionPeak (n - b, n - a) : data->regionPeak (a, b);
                gain = peak > 1.0e-6f ? juce::jmin (64.0f, 1.0f / peak) : 1.0f;
            }
            keep = edit.keepLength;
            if (keep)
                startGrains();
        }

        // Valor del fichero en la posición p (sin rampas ni ganancia), en el nivel diezmado de la nota
        float rawAt (double p) const
        {
            if (reversed)
                p = (double) data->length() - 1.0 - p;
            const auto scale = 1.0 / (double) (1 << levelIndex);
            return data->read (levelIndex, p * scale);
        }

        // Valor en la posición p con la edición: fundido del bucle, rampas y Normalize
        float valueAt (double p) const
        {
            auto s = rawAt (p);
            if (loop && ! edit.pingPong && edit.xfadeMs > 0.0f)
            {
                // Fundido de la vuelta: los últimos x antes del final se mezclan con el tramo que precede al comienzo del bucle
                // (lineal, para material parecido); hace falta sitio antes del comienzo (x ≤ comienzo) y x ≤ medio bucle
                double end, from;
                bounds (end, from);
                const auto x = juce::jmin (0.001 * edit.xfadeMs * data->sampleRate, from, 0.5 * (end - from));
                if (x >= 1.0 && p > end - x && p < end)
                {
                    const auto f = (float) ((p - (end - x)) / x);
                    s = (1.0f - f) * s + f * rawAt (p - (end - from));
                }
            }
            if (fadeInLen > 0.0 && p < loopStart + fadeInLen)
                s *= (float) juce::jmax (0.0, (p - loopStart) / fadeInLen);
            if (fadeOutLen > 0.0 && ! loop && cutoffSamples < 0) // con Length, la rampa va en tiempo antes del corte (render)
            {
                const auto end = (double) data->length();
                if (p > end - fadeOutLen)
                    s *= (float) juce::jmax (0.0, (end - p) / fadeOutLen);
            }
            return s * gain;
        }

        // Fin y comienzo del bucle: el propio (Loop Start / Loop End, si no están en 0 y 100 %); si no, el del formato
        // (SoundFont, BRR) si lo trae y empieza tras Start; si no, de Start al final
        void bounds (double& end, double& loopFrom) const
        {
            const auto n = (double) data->length();
            if (loop && (edit.loopStart > 0.0f || edit.loopEnd < 1.0f))
            {
                loopFrom = juce::jmax (loopStart, (double) edit.loopStart * n);
                end = juce::jlimit (juce::jmin (n, loopFrom + 2.0), n, (double) edit.loopEnd * n);
                return;
            }
            auto nativeFrom = (double) data->loopStart, nativeEnd = (double) data->loopEnd;
            if (reversed && data->loopStart >= 0)
            {
                nativeFrom = n - (double) data->loopEnd;
                nativeEnd = n - (double) data->loopStart;
            }
            const auto native = loop && data->loopStart >= 0 && nativeFrom >= (double) (int) loopStart;
            end = native ? nativeEnd : n;
            loopFrom = native ? nativeFrom : loopStart;
        }

        // Avanza el cursor p (sentido d) delta muestras con el final, el bucle y Ping-Pong; false si ahí ya no suena.
        // Ping-Pong: ida y vuelta entre el comienzo del bucle y la última muestra (periodo 2 · tramo, sin repetir el giro)
        bool advance (double& p, int& d, double delta) const
        {
            double end, loopFrom;
            bounds (end, loopFrom);
            if (loop && edit.pingPong && end - loopFrom > 2.0)
            {
                const auto top = end - 1.0, span = top - loopFrom;
                if (d > 0 && p + delta <= top) // también el primer paso desde Start, antes del bucle
                {
                    p += delta;
                    return true;
                }
                auto u = (d > 0 ? p - loopFrom : 2.0 * span - (p - loopFrom)) + delta;
                u = std::fmod (u, 2.0 * span);
                if (u < 0.0)
                    u += 2.0 * span;
                d = u < span ? 1 : -1;
                p = u <= span ? loopFrom + u : top - (u - span);
                return true;
            }
            d = 1;
            p += delta;
            if (p >= end)
            {
                if (loop && end - loopFrom > 1.0)
                    p = loopFrom + std::fmod (p - loopFrom, end - loopFrom);
                else
                    return false;
            }
            return true;
        }

        // Sin tocar el estado (modulador del Complex, salto del sync): la posición tras avanzar delta desde p en el sentido d,
        // o -1 si ahí ya no suena
        double placeFrom (double p, int d, double delta) const { return advance (p, d, delta) ? p : -1.0; }

        // Muestra actual y avance; dt = f / fs_host de lo que suena (la nota, u Osc 2 con su afinación y deriva)
        float render (double dt, const SampleData* blockData)
        {
            if (! playing || blockData != owner)
            {
                playing = false;
                return 0.0f;
            }

            auto s = keep ? grainStep (dt) : valueAt (pos);
            if (cutoffSamples >= 0) // modo LA: fundido lineal de 10 ms tras Length
            {
                const auto over = ++elapsed - cutoffSamples;
                if (over >= fadeSamples)
                {
                    playing = false;
                    cut = true;
                    return 0.0f;
                }
                if (over > 0)
                    s *= 1.0f - (float) over / (float) fadeSamples;
                else if (cutFadeOut > 0.0f) // Fade Out: rampa hasta 0 en el corte
                    s *= juce::jmin (1.0f, (float) -over / cutFadeOut);
            }
            if (keep) // grainStep ya avanzó el ancla (y apaga playing al terminar)
                return s;
            if (! advance (pos, dir, dt * data->sampleRate / rootHz * rateScale))
                playing = false;
            return s;
        }

        // Ganancia del fundido de Length en la muestra actual (la que aplicará render)
        float fade() const
        {
            const auto over = elapsed + 1 - cutoffSamples;
            return cutoffSamples < 0 || over <= 0 ? 1.0f : juce::jmax (0.0f, 1.0f - (float) over / (float) fadeSamples);
        }

        bool canRestart (const SampleData* blockData) const { return data != nullptr && blockData == owner && ! cut; }

        // Sync de Osc 2: vuelve a Start más lo recorrido desde el reinicio (phaseSinceReset = tiempo · f / fs_host)
        void restart (double phaseSinceReset, const SampleData* blockData)
        {
            if (! canRestart (blockData))
                return;
            auto p = loopStart;
            auto d = 1;
            playing = advance (p, d, phaseSinceReset * data->sampleRate / rootHz * rateScale);
            if (playing)
            {
                pos = p;
                dir = d;
            }
        }

        // Keep Length: WSOLA en tiempo real (medido en User/Synth/sample-pitch-time: tono exacto ≤ 0,1 %, duración conservada).
        // El ancla (pos) avanza a la velocidad natural del fichero (fs_archivo / fs_host: la duración original) y dos granos Hann
        // de L = 43 ms de salida con salto L/2 (sus ventanas suman 1) leen a la velocidad de la nota (el tono). Cada grano nuevo
        // empieza cerca del ancla (±10,7 ms), donde mejor continúa al que sigue sonando: correlación de su primera mitad con lo
        // que leerá el otro, cada 4 muestras, en el nivel diezmado L + 2 (ya filtrado). Sin latencia ni memoria extra: lee del
        // sample en memoria. Coste: una búsqueda de ~66 000 productos por grano (cada 21,5 ms) además de la lectura de 2 granos
        struct Grain
        {
            double origin = 0.0, off = 0.0; // comienzo (posición que suena) y lo leído desde él
            int dir = 1, age = 0;
            bool on = false;
        };
        std::array<Grain, 2> grains {};
        int grainLen = 2064, grainHop = 1032, older = 0;
        bool anchorDone = false;

        void startGrains()
        {
            grainHop = juce::jmax (32, juce::roundToInt (0.0215 * hostRate));
            grainLen = 2 * grainHop;
            anchorDone = false;
            // Al pulsar, un grano a pleno peso desde Start (el ataque intacto) y otro igual que entra: suman la señal tal cual
            grains[0] = { loopStart, 0.0, 1, grainHop, true };
            grains[1] = { loopStart, 0.0, 1, 0, true };
            older = 0;
        }

        float grainStep (double dt)
        {
            const auto rate = dt * data->sampleRate / rootHz * rateScale; // muestras del fichero por muestra: el tono
            if (grains[(size_t) older].age >= grainLen) // el más viejo terminó su ventana: nace uno nuevo en su lugar
            {
                spawnGrain (older, rate);
                older ^= 1;
            }
            float s = 0.0f;
            for (auto& g : grains)
            {
                if (g.on)
                {
                    const auto w = 0.5f - 0.5f * (float) std::cos (juce::MathConstants<double>::twoPi * (double) g.age / (double) grainLen);
                    const auto p = placeFrom (g.origin, g.dir, g.off);
                    if (p >= 0.0)
                        s += w * valueAt (p);
                    g.off += rate;
                }
                ++g.age;
            }
            // Ancla: al llegar al final sin bucle no nacen más granos y los que suenan se apagan con su ventana
            if (! anchorDone && ! advance (pos, dir, data->sampleRate / hostRate))
                anchorDone = true;
            if (anchorDone && ! grains[0].on && ! grains[1].on)
                playing = false;
            return s;
        }

        void spawnGrain (int k, double rate)
        {
            auto& g = grains[(size_t) k];
            const auto& other = grains[(size_t) (k ^ 1)];
            double end, from;
            bounds (end, from);
            const auto pp = loop && edit.pingPong && end - from > 2.0;
            const auto d = pp ? dir : 1;
            g = { pos, 0.0, d, 0, ! anchorDone };
            if (anchorDone || ! other.on)
                return;

            const auto lc = juce::jmin (SampleData::maxLevels - 1, levelIndex + 2);
            const auto& lv = data->levels[(size_t) lc];
            const auto n = (int) lv.size();
            if (n < 4)
                return;
            const auto inv = 1.0 / (double) (1 << lc);
            const auto len1 = (double) data->length() - 1.0;
            auto at = [&] (double p) // posición que suena (nivel 0) -> muestra del nivel lc, sin interpolar; fuera: 0
            {
                if (reversed)
                    p = len1 - p;
                const auto i = (int) std::floor (p * inv + 0.5);
                return i >= 0 && i < n ? lv[(size_t) i] : 0.0f;
            };

            constexpr int maxTaps = 512;
            std::array<float, maxTaps> ref;
            const auto jStep = juce::jmax (4, (grainHop + maxTaps - 1) / maxTaps);
            const auto taps = juce::jmin (maxTaps, grainHop / jStep);
            const auto step = rate * (double) jStep;
            for (int j = 0; j < taps; ++j)
            {
                const auto p = placeFrom (other.origin, other.dir, other.off + step * j);
                ref[(size_t) j] = p >= 0.0 ? at (p) : 0.0f;
            }

            // Candidatos: ±tol alrededor del ancla (desde Start), cada 2^lc muestras (una del nivel lc). Si el tramo del candidato no cruza el
            // final ni un giro, lectura directa; si no, con el bucle (placeFrom)
            const auto tol = 0.0107 * data->sampleRate;
            const auto stride = (double) (1 << lc);
            const auto hiLim = pp ? end - 1.0 : end, loLim = pp && d < 0 ? from : -1.0e300;
            const auto reach = (double) d * step * (double) (taps - 1);
            auto best = pos;
            auto bestC = -1.0e30f;
            for (auto c = juce::jmax (loopStart, pos - tol); c <= pos + tol; c += stride) // nunca antes de Start
            {
                float acc = 0.0f;
                const auto c1 = c + reach;
                if (juce::jmin (c, c1) > loLim && juce::jmax (c, c1) < hiLim)
                {
                    for (int j = 0; j < taps; ++j)
                        acc += at (c + (double) d * step * j) * ref[(size_t) j];
                }
                else
                {
                    for (int j = 0; j < taps; ++j)
                    {
                        const auto p = placeFrom (c, d, step * j);
                        if (p >= 0.0)
                            acc += at (p) * ref[(size_t) j];
                    }
                }
                if (acc > bestC)
                {
                    bestC = acc;
                    best = c;
                }
            }
            g.origin = best;
        }
    };

    // Sync de un oscilador en modo Sample (Osc 2 u Osc 3): salto entre el valor en el instante del reinicio (syncAt, con la
    // referencia dando la vuelta en esta muestra: wraps) y el de Start, medido antes de avanzar el sample y corregido con minBLEP;
    // 0 sin reinicio. Sin sync el sample suena tal cual
    static float sampleSyncJump (const SampleReader& r, const SampleData* blockData, float level, bool sync, bool wraps,
                                 double dtOsc, double syncAt)
    {
        if (! (level > 0.0f && sync && wraps))
            return 0.0f;
        const auto before = r.playing && r.owner == blockData ? r.placeFrom (r.pos, r.dir, syncAt * dtOsc * r.data->sampleRate / r.rootHz * r.rateScale) : -1.0;
        const auto after = r.canRestart (blockData) ? r.valueAt (r.loopStart) : 0.0f;
        return r.fade() * (after - (before >= 0.0 ? r.valueAt (before) : 0.0f));
    }

    void startSample (int note)
    {
        const auto hz = juce::MidiMessage::getMidiNoteInHertz (note) * KoniTuning::ratio (note);
        // Edición y bucle de este momento (la voz puede no haber renderizado aún ningún bloque con los valores actuales)
        sample.setEdit (params.sampleEdit[0]);
        osc2Sample.setEdit (params.sampleEdit[1]);
        osc3Sample.setEdit (params.sampleEdit[2]);
        sample.loop = params.sampleLoop->load() > 0.5f;
        osc2Sample.loop = params.osc2SampleLoop->load() > 0.5f;
        osc3Sample.loop = params.osc3SampleLoop->load() > 0.5f;
        const auto vel127 = juce::jlimit (0, 127, juce::roundToInt (127.0f * noteVelocity)); // zona de un multimuestra
        sample.start (sampleSlot.current.load (std::memory_order_acquire), hz, (int) params.sampleRoot->load(),
                      params.sampleStart->load(), params.sampleLength->load(), getSampleRate(), note, vel127);
        // Osc 2: el nivel diezmado se elige con su afinación al pulsar (Oct, Semi y Fine). La deriva, el LFO 2 y la matriz lo
        // mueven después, como el vibrato a la fuente Sample: por encima del margen de +1 semitono el nivel no se cambia (aliasing)
        const auto osc2Ratio = std::exp2 ((double) params.osc2Octave->load()
                                          + ((double) params.osc2Semi->load() + (double) params.osc2Fine->load() / 100.0) / 12.0);
        osc2Sample.start (osc2SampleSlot.current.load (std::memory_order_acquire), hz * osc2Ratio, (int) params.osc2SampleRoot->load(),
                          params.osc2SampleStart->load(), params.osc2SampleLength->load(), getSampleRate(), note, vel127);
        // Osc 3, igual, con su relación (la de mix.subRatio)
        osc3Sample.start (osc3SampleSlot.current.load (std::memory_order_acquire), (params.osc3Keyboard->load() > 0.5f ? 261.6256 : hz) * osc3Ratio(), (int) params.osc3SampleRoot->load(),
                          params.osc3SampleStart->load(), params.osc3SampleLength->load(), getSampleRate(), note, vel127);
        // Con sync, el periodo del maestro reinicia el sample: Keep Length no aplica
        osc2Sample.keep = osc2Sample.keep && params.osc2Sync->load() <= 0.5f;
        osc3Sample.keep = osc3Sample.keep && params.osc3Sync->load() <= 0.5f;
    }

    // Relación de Osc 3 con Osc 1: 2^oct · 2^((semi + fine/100)/12). 2^oct es exacto y el producto por una potencia de 2 también:
    // con Semi y Fine a 0 da 0,5 (Oct -1, el sub de siempre) o 0,25 bit a bit. Range Low: 4 octavas abajo (exacto, 1/16)
    double osc3Ratio() const
    {
        return std::exp2 ((double) params.osc3Octave->load() - (params.osc3Range->load() > 0.5f ? 4.0 : 0.0))
             * std::exp2 (((double) params.osc3Semi->load() + (double) params.osc3Fine->load() / 100.0) / 12.0);
    }

    // Parámetros de la fuente Math Models que se recalculan por bloque con la frecuencia base de la nota (renderNextBlock y
    // renderMathPreview)
    void updateStringParams()
    {
        const auto sampleRate = getSampleRate();
        // Filtro de lazo (1 - S) + S·z^-1 y ρ, por bloque con la frecuencia base (vibrato y bend lo mueven < 1 %).
        // g = ganancia por periodo para caer 60 dB en Decay. S = ½ (promedio clásico) con ρ = g / cos(ω/2) si basta;
        // en agudos, donde cos(ω/2) < g, "decay stretching" (Jaffe y Smith): S tal que |H(ω0)| = g y ρ = 1, con
        // |H|² = 1 - 4·S·(1 - S)·sin²(ω/2). Réplica (ks_check3.py): T60 exacto hasta 659 Hz, -1 % a 1,3 kHz,
        // -13 % a 2,6 kHz (antes 1,40 s en vez de 3 s a 1,3 kHz); afinación ±0,2 ct de 41 Hz a 4,2 kHz.
        // Con Harmonic, la cuerda suena n veces más aguda (ver startString): pérdidas y afinación con esa frecuencia
        const auto fS = frequency * (double) stringHarm;
        const auto g = std::pow (10.0, -3.0 / (fS * juce::jmax (0.05f, params.stringDecay->load())));
        const auto w0 = juce::MathConstants<double>::twoPi * fS / sampleRate;
        const auto s2 = std::pow (std::sin (0.5 * w0), 2.0);
        const auto c = (1.0 - g * g) / juce::jmax (1.0e-12, s2);
        if (c >= 1.0)
        {
            stringS = 0.5f;
            stringRho = (float) juce::jmin (0.99999, g / std::cos (0.5 * w0));
        }
        else
        {
            stringS = (float) (0.5 * (1.0 - std::sqrt (1.0 - c)));
            stringRho = 0.99999f;
        }
        // Damping: H(z) = (1 - a) / (1 - a·z^-1) en el lazo; ρ /= |H(ω0)| y su retardo de fase a la fundamental,
        // τ = atan (a·sin ω0 / (1 - a·cos ω0)) / ω0, se descuenta del retardo (Decay y afinación de la fundamental intactos)
        // Esquina relativa a la nota: fc = f0·2^(6·(1 - Damping)) (64·f0 .. f0): la pérdida relativa por periodo de
        // cada armónico es la misma en todo el teclado
        const auto damping = params.stringDamping->load();
        stringLpA = damping > 0.0f ? (float) std::exp (-juce::MathConstants<double>::twoPi * fS * std::exp2 (6.0 * (1.0 - damping)) / sampleRate) : 0.0f;
        stringLpTau = 0.0;
        if (stringLpA > 0.0f)
        {
            // Límite: ρ ≤ 0,99999 (ganancia en continua 1: con ρ > 1 la continua crecería en el lazo). Si |H(ω0)| no deja
            // compensar, a se reduce a la raíz de (1-m²)·a² - 2·(1 - m²·cos ω0)·a + (1-m²) = 0 con m = ρ/0,99999
            auto a = (double) stringLpA;
            auto mag = (1.0 - a) / std::sqrt (1.0 - 2.0 * a * std::cos (w0) + a * a);
            const auto mMin = (double) stringRho / 0.99999;
            if (mag < mMin && mMin < 1.0)
            {
                const auto m2 = mMin * mMin, A = 1.0 - m2, Bh = 1.0 - m2 * std::cos (w0);
                a = (Bh - std::sqrt (juce::jmax (0.0, Bh * Bh - A * A))) / A;
                mag = mMin;
            }
            else if (mMin >= 1.0)
                a = 0.0, mag = 1.0;
            stringLpA = (float) a;
            stringRho = (float) juce::jmin (0.99999, (double) stringRho / mag);
            stringLpTau = a > 0.0 ? std::atan2 (a * std::sin (w0), 1.0 - a * std::cos (w0)) / w0 : 0.0;
        }
        stringPickupPos = params.stringPickup->load();

        // Buzz (puente de sitar, solo Noise Burst y Pick): profundidad del perfil del puente al final del tramo en diferencias
        // finitas, del 2,5 % (Buzz mínimo) al 0,5 % (Buzz 100 %) de la amplitud de la excitación (0,8). Medido en el prototipo
        // (tramo del 1 %): 3 % apenas cambia el timbre (centroide 457 -> 397 Hz) y 1 % da un zumbido estable (~950 Hz)
        buzzDepth = 0.8f * (0.025f - 0.02f * params.stringBuzz->load());

        // Stiff y Tension (modificadores de Noise Burst, Pick, Bow, Hammer y E-Bow; a 0, el lazo es el de siempre, bit a bit).
        // Stiff: inarmonicidad B = 10^(-5 + 2·Stiff), de 1e-5 a 1e-3 (pianos: de ~1e-5 en el centro a 1e-3 en los agudos y
        // los bordones; Rauhala y Välimäki, fig. 1); el coeficiente se resuelve al cambiar B o si la nota se mueve más de un 3 %
        const auto stringModel = stringMode <= excEbow;
        const auto stiff = params.stringStiff->load();
        stiffOn = stringModel && stiff > 0.0f;
        stiffTau = 0.0;
        if (stiffOn)
        {
            const auto B = std::pow (10.0, -5.0 + 2.0 * (double) stiff);
            if (std::abs (fS / juce::jmax (1.0, stiffSolvedF) - 1.0) > 0.03 || B != stiffSolvedB)
            {
                stiffA = (float) stiffSolve (fS, B, sampleRate);
                stiffSolvedF = fS;
                stiffSolvedB = B;
            }
            stiffTau = -(double) stiffStages * stiffPhase ((double) stiffA, w0) / w0;
        }
        // Tension: el lazo dura N/(1 + δ), δ = Tension·0,06·velocidad²·P/P_máx, con P la potencia integrada y P_máx su
        // máximo desde el inicio de la nota: a 100 % y velocidad 127 el ataque sube un 6 % (+101 ct) con cualquier
        // excitación, y el tono baja a medida que la cuerda se apaga. Adaptado: el artículo usa la potencia absoluta
        // (g_p = 10 con su lazo de 90 muestras y una amplitud de 1); aquí, con la absoluta, el triángulo de Pick (Position
        // 13 %) daba +301 ct al 30 % (medido) y el ruido de Noise Burst aún más. Integración: un polo en la frecuencia de
        // la nota (estimado: el artículo no da a_p; deja pasar la oscilación de 2f a -7 dB, la que crea los armónicos que faltan)
        const auto tension = params.stringTension->load();
        tensionOn = stringModel && tension > 0.0f;
        if (tensionOn)
        {
            tensionGain = (double) tension * 0.06 * (double) noteVelocity * (double) noteVelocity;
            tensionPole = std::exp (-w0);
        }

        // Guía de dos tramos (Bow, Hammer, E-Bow): pérdidas concentradas en el puente con un paso bajo de un polo
        // (1 - p)·k / (1 - p·z^-1); p desde Brightness (0,95 a 0 %, 0 a 100 %; el polo fijo de STK, 0,658 a 48 kHz, equivale a
        // 31 %) y k tal que |H(ω0)| = g, la misma caída por periodo que Decay da a la cuerda pulsada (k <= 0,99999 en
        // continua). Su retardo de fase a la fundamental se descuenta de la guía: afinación exacta en todo el teclado
        if (stringMode == excModal)
        {
            // Modal: Decay escala todas las τ (x1 con el valor por defecto, 3 s); las τ no dependen de la nota. Un modo por
            // encima de 0,45·fs calla (su senoide se reflejaría por debajo de Nyquist)
            const auto scale = (double) params.stringDecay->load() / 3.0;
            for (int m = 0; m < modalCount; ++m)
            {
                modalMul[(size_t) m] = (float) std::exp (-1.0 / ((double) modalTau[(size_t) m] * scale * sampleRate));
                modalAudible[(size_t) m] = modalRatio[(size_t) m] * frequency < 0.45 * sampleRate;
            }
        }
        else if (stringMode == excMallet)
        {
            // Mallet: cada modo es un oscilador de masa 1 con fuerza, discretizado como SDT (SDTResonators.c, updateMode):
            // r = e^(-dt/τ), b1 = r·sinc(ωdt)·dt², a1 = -2r·cos(ωdt), a2 = r², v = b0v·p + b1v·p0. τ de la receta, por Decay/3 s
            // como Modal. Si ω cambia (bend, vibrato), la posición se escala por ω_antes/ω (SDT: energía constante) y la
            // anterior se recalcula desde la velocidad. Un modo por encima de 0,45·fs calla
            const auto dt = 1.0 / sampleRate;
            const auto scale = (double) params.stringDecay->load() / 3.0;
            for (int k = 0; k < malletCount; ++k)
            {
                auto& m = malletModes[(size_t) k];
                const auto w = juce::MathConstants<double>::twoPi * m.ratio * frequency;
                if (w * dt >= std::acos (-0.9995) || w > juce::MathConstants<double>::twoPi * 0.45 * sampleRate)
                {
                    m.b1 = m.a1 = m.a2 = m.b0v = m.b1v = 0.0;
                    m.p0 = m.p1 = m.v = 0.0;
                    m.omega = 0.0;
                    continue;
                }
                const auto damp = 1.0 / juce::jmax (1.0e-4, m.tau * scale), r = std::exp (-damp * dt);
                const auto wt = w * dt, sinc = std::sin (wt) / wt, tsinc = sinc * dt;
                m.b1 = r * sinc * dt * dt;
                m.a1 = -2.0 * r * std::cos (wt);
                m.a2 = r * r;
                m.b0v = std::cos (wt) / tsinc - damp;
                m.b1v = -r / tsinc;
                if (m.omega > 0.0 && m.omega != w)
                    m.p0 *= m.omega / w;
                m.p1 = (m.v - m.b0v * m.p0) / m.b1v;
                m.omega = w;
            }
            // Baqueta (Hunt-Crossley; Avanzini y Rocchesso, DAFx 2001): f = k·x^α·(1 + μ·ẋ), α = 2,8. Hardness fija el tiempo de
            // contacto tc contra una superficie rígida a velocidad 1, de 10 ms a 0,3 ms (logarítmico; al menos 8 muestras: el
            // esquema explícito necesita varias muestras de contacto), y de ahí k: compresión máxima x_m = tc/(2·I), con
            // I = ∫0^1 (1 - ξ^(α+1))^(-1/2) dξ = √π·Γ(1 + 1/(α+1))/Γ(1/2 + 1/(α+1)) (choque de Hertz), y
            // k = (α+1)·m/(2·x_m^(α+1)): Hardness no depende de Mass. Mass, de 0,01 a 10 veces la masa modal (con 0,3 o más,
            // rebota varias veces y apaga los modos); Damp, μ de 0 a 1,5 (restitución ≈ 1 - 2/3·μ·v)
            constexpr double alpha = 2.8;
            static const double integral = std::sqrt (juce::MathConstants<double>::pi) * std::tgamma (1.0 + 1.0 / (alpha + 1.0))
                                           / std::tgamma (0.5 + 1.0 / (alpha + 1.0));
            const auto tc = juce::jmax (8.0 * dt, 0.01 * std::pow (0.03, (double) params.malletHardness->load()));
            const auto xm = tc / (2.0 * integral);
            malletMass = 0.01 * std::pow (1000.0, (double) params.malletMass->load());
            malletK = (alpha + 1.0) * malletMass / (2.0 * std::pow (xm, alpha + 1.0));
            malletMu = 1.5 * (double) params.malletDamp->load();
            // Salida: Σ A_k·ω_k·p_k / (2·m) (con un golpe ideal, impulso 2·m·v, cada modo suena con la amplitud A_k de la
            // receta a velocidad 1), por la normalización de la receta y el nivel calibrado
            malletScale = (double) malletNorm * malletOutputGain / (2.0 * malletMass);
        }
        else if (stringMode == excBanded)
        {
            // Banded (STK BandedWG, Essl y Cook 1999): paso banda de radio 1 - π·32/fs (32 Hz de ancho) en cada modo. Adaptado:
            //  - Retardo fraccionario d = fs/(r·f) - 1 - τ, con τ el retardo de fase del paso banda en su centro (STK: entero,
            //    (int)(fs/(r·f)), y 1 muestra más por leer lastOut: el modo cae fuera del centro y pierde ganancia; prototipo a
            //    48 kHz, cuenco en C6: +12,5 ct en STK, -0,1 ct así).
            //  - Ganancia por vuelta g^(3 s/Decay), con g <= 0,9995 (el cuenco tiene modos de g = 1: con el modo centrado no
            //    caerían nunca), dividida por |BP(centro)| (STK: ~1, menos en graves por los ceros en 0 y fs/2).
            //  - Sin el límite de STK de 1568 Hz: un modo calla si pasa de 0,45·fs o si su retardo baja de 1 muestra
            windRateScale = (float) (44100.0 / sampleRate);
            const auto radius = 1.0 - juce::MathConstants<double>::pi * 32.0 / sampleRate;
            const auto decayScale = 3.0 / juce::jmax (0.05, (double) params.stringDecay->load());
            bandActive = 0;
            for (int k = 0; k < bandCount; ++k)
            {
                auto& m = bandModes[(size_t) k];
                const auto fm = frequency * (double) m.ratio;
                m.on = bandModeOn (fm, sampleRate);
                if (! m.on)
                    continue;
                ++bandActive;
                const auto th = juce::MathConstants<double>::twoPi * fm / sampleRate;
                const auto a1 = -2.0 * radius * std::cos (th), a2 = radius * radius, b0 = 0.5 - 0.5 * a2;
                const auto z = std::polar (1.0, -th);
                const auto h = b0 * (1.0 - z * z) / (1.0 + a1 * z + a2 * z * z);
                m.a1 = (float) a1;
                m.a2 = (float) a2;
                m.b0 = (float) b0;
                m.tau = -std::arg (h) / th;
                m.g = (float) juce::jmin (1.0, std::pow (juce::jmin (0.9995, (double) m.gain0), decayScale) / std::abs (h));
            }
            bandActive = juce::jmax (1, bandActive);
            bandSlope = 10.0f - 9.0f * params.stringBowPressure->load(); // STK: Bow Pressure, slope = 10 - 9·presión
        }
        else if (stringMode == excShaker)
        {
            // Shaker (STK Shakers, PhISEM de Cook 1997). Las constantes de STK son por muestra a 44,1 kHz; adaptado: caídas,
            // probabilidad de choque y radios se escalan para durar lo mismo a cualquier frecuencia de muestreo, y las
            // resonancias siguen la nota (C4 = el instrumento de STK) por Tone, x4^(Tone - 0,5) (STK: ModWheel)
            const auto& kind = shakerKinds()[(size_t) shakerKind];
            const auto rate = 44100.0 / sampleRate;
            const auto shake = (double) params.shakerShake->load(); // STK ModFrequency: decaimiento del sistema
            shakeSys = (float) std::pow ((double) kind.systemDecay + 2.0 * (shake - 0.5) * (double) kind.decayScale
                                                                     * (1.0 - (double) kind.systemDecay), rate);
            shakeSnd = (float) std::pow ((double) kind.soundDecay, rate);
            // Objects: el número de piezas x1/4 a x4 (STK FootControl: 2·n·base + 1,1); al menos 1,1 (ln N > 0)
            const auto objects = juce::jmax (1.1, (double) kind.objects * std::pow (4.0, 2.0 * (double) params.shakerObjects->load() - 1.0));
            shakeChance = (float) (objects * rate);
            shakeGain = (float) (std::log (objects) * (double) kind.gain / objects); // STK: currentGain = ln(N)·baseGain/N
            const auto tone = frequency / 261.63 * std::pow (4.0, (double) params.shakerTone->load() - 0.5);
            for (int i = 0; i < kind.count; ++i)
            {
                shakeHz[(size_t) i] = (float) juce::jmin (0.45 * sampleRate, (double) kind.freq[i] * tone);
                shakeR[(size_t) i] = (float) std::pow ((double) kind.radius[i], rate);
                if (! kind.varies[i] || shakeFresh) // las que varían toman su frecuencia en cada choque (renderShaker)
                    shakeA1[(size_t) i] = -2.0f * shakeR[(size_t) i]
                                          * std::cos (juce::MathConstants<float>::twoPi * shakeHz[(size_t) i] / (float) sampleRate);
            }
            shakeFresh = false;
        }
        else if (isWindMode (stringMode))
        {
            // Viento (STK Clarinet, Flute, Brass; Cook y Scavone): sus tasas de envolvente son por muestra a 44,1 kHz (la
            // frecuencia por defecto de STK); se escalan para durar lo mismo a cualquier frecuencia de muestreo
            windRateScale = (float) (44100.0 / sampleRate);
            // Reed: Guillemain, Kergomard y Voinier (JASA 118, 2005). Pérdidas del tubo cilíndrico (R = 7 mm) en un filtro
            // b0 / (1 - a1·z^-1) ajustado a las dos primeras resonancias, ecuaciones (15) y (16) con
            // |F(w)²|² = exp(-2·α·c·sqrt(w/2)·L), α = 2/(R·c^1,5)·(sqrt(lv) + (Cp/Cv - 1)·sqrt(lt)), L = c/(4·f)
            {
                constexpr double sound = 340.0, radius = 7.0e-3; // c (m/s) y radio del artículo
                const auto alpha = 2.0 / (radius * std::pow (sound, 1.5)) * (std::sqrt (4.0e-8) + 0.4 * std::sqrt (5.6e-8));
                const auto len = sound / (4.0 * frequency);
                const auto loss = [&] (double w) { return std::exp (-2.0 * alpha * sound * std::sqrt (0.5 * w) * len); };
                const auto w1 = sound * juce::MathConstants<double>::pi * 0.5 / len, w2 = 3.0 * w1;
                const auto F1 = loss (w1), F2 = loss (w2);
                const auto c1 = std::cos (w1 / sampleRate), c2 = std::cos (w2 / sampleRate);
                const auto A12 = F1 * c1 - F2 * c2, F12 = F1 - F2;
                const auto root = std::sqrt (juce::jmax (0.0, A12 * A12 - F12 * F12));
                const auto a1 = (A12 - root) / F12;
                reedA1 = (float) a1;
                reedB0 = (float) (std::sqrt (juce::jmax (0.0, 2.0 * F1 * F2 * (c1 - c2) * (A12 - root))) / F12); // (16)
                reedTauLoss = std::atan2 (a1 * std::sin (w0), 1.0 - a1 * std::cos (w0)) / w0;
            }
            // Embocadura ζ de 0,15 a 0,45 (el artículo: 0,2-0,6 en un clarinete; 0,25 por defecto, el mejor ajuste)
            reedZeta = 0.15f + 0.3f * params.reedEmbouchure->load();
            // Presión γ por velocidad: 0,34 (pp) a 0,45 (ff), ajustado a las grabaciones de Iowa MIS en C4 (pp, mf, ff). Por
            // encima de 300-380 Hz, al menos 0,40: con γ bajo el modelo salta al tercer modo (medido en G4 y C5)
            const auto floorGamma = 0.34 + 0.06 * juce::jlimit (0.0, 1.0, (frequency - 300.0) / 80.0);
            reedGamma = (float) juce::jmax (floorGamma, 0.34 + 0.11 * (double) noteVelocity);
            // Ruido de soplo del clarinete sobre γ: ±5 %·Noise (2,5 % por defecto; γ está cerca del umbral, 1/3: un 20 % como el
            // de STK lo apagaría a ratos)
            reedNoise = 0.05f * params.reedNoise->load();
            {
                // Caña de GKV (19): a0a = fe²/ωr² + fe·qr/(2ωr), b1a = 1/a0a, a1a = (2fe²/ωr² - 1)/a0a,
                // a2a = (fe·qr/(2ωr) - fe²/ωr²)/a0a, con fr = 2205 Hz y qr = 0,6 (ver renderWind)
                const auto wr = juce::MathConstants<double>::twoPi * 2205.0, qr = 0.6, fe = sampleRate;
                const auto k2 = fe * fe / (wr * wr), kq = fe * qr / (2.0 * wr), a0a = k2 + kq;
                reedB1 = (float) (1.0 / a0a);
                reedXa1 = (float) ((2.0 * k2 - 1.0) / a0a);
                reedXa2 = (float) ((kq - k2) / a0a);
            }
            reedLpA = (float) std::exp (-juce::MathConstants<double>::twoPi * 1500.0 / sampleRate);
            fluteTiltA = (float) std::exp (-juce::MathConstants<double>::twoPi * 1000.0 / sampleRate);
            brassRadA = reedLpA; // también 1,5 kHz
            // Afinación (medida en el prototipo): la caña alarga el tubo, -0,062 ct/Hz (-16 ct en C4, -34 en C5): una longitud
            // fija de 1,8·10^-5 s (0,86 muestras a 48 kHz). La flauta abierta, -25 ct en C4: se ajusta midiendo en el plugin
            reedTuneSamples = 1.8e-5 * sampleRate;
            fluteTuneSamples = 0.0;
            // Nivel a lo largo del teclado: la presión radiada (derivada en Reed, paso alto de la campana en Brass) crece con la
            // nota: medido, RMS +6,4 dB/octava (Reed) y +7 dB/octava (Brass) de C2 a C6, ∝ f^1,0 y f^1,15. Se compensa con
            // (261,63 Hz / f)^k para un nivel tocable en todo el teclado (un instrumento real es más flojo en graves), x1/16 a x16
            const auto k = stringMode == excReed ? 1.0 : stringMode == excBrass ? 1.15 : 0.0;
            windLevel = (float) juce::jlimit (1.0 / 16.0, 16.0, std::pow (261.63 / frequency, k));
            fluteNoise = 0.4f * params.fluteNoise->load();             // STK: noiseGain = 0,4·Noise (0,15 por defecto)
            fluteJetRatio = 0.08f + 0.48f * params.fluteJet->load();   // STK: jetRatio = 0,08 + 0,48·Jet Delay (0,32 por defecto)
            // Retardos de fase a la nota (w0) del paso bajo de un polo de la flauta (polo 0,7 - 0,1·22050/fs, STK) y del bloqueo
            // de DC (1 - z^-1)/(1 - 0,99·z^-1) de flauta y metal (negativo: adelanta la fase, más en graves)
            flutePole = (float) (0.7 - 0.1 * 22050.0 / sampleRate);
            const auto p = (double) flutePole;
            fluteTauLp = std::atan2 (p * std::sin (w0), 1.0 - p * std::cos (w0)) / w0;
            const auto dcPhase = std::arg (std::complex<double> (1.0 - std::cos (w0), std::sin (w0))
                                           / std::complex<double> (1.0 - 0.99 * std::cos (w0), 0.99 * std::sin (w0)));
            windTauDc = -dcPhase / w0;
            // Metal: resonador del labio en 0,965·f·4^(2·Lip - 1) (STK Brass, Lip Tension, con la sintonía de abajo). Adaptado
            // (derivación y medida en docs/engines/synth.md):
            //  - Q constante = 15 (STK: radio 0,997 fijo, un ancho de banda de 46 Hz: en graves el labio apenas es selectivo y
            //    arrastra el tono hasta +110 ct; con Q 15, de C2 a C6 queda en +22..+58 ct, casi constante).
            //  - Apertura estática constante: la ganancia del labio g hace g·M/(1 - 2r·cos ω + r²) = 0,7 con M = 0,24 (soplo
            //    de velocidad 0,8). STK fija g = 0,03, y como 1 - 2r·cos ω + r² ≈ r·ω², bajo ≈ 650 Hz de labio (a 48 kHz) el
            //    soplo deja el labio abierto del todo (área saturada en 1, da/dl = 0) y no oscila: medido, mudo de C2 a C4.
            //  - Labio a 0,965·f (-62 ct): el labio que se abre hacia fuera suena por encima de sus resonancias; medido en
            //    el prototipo, de C4 a C6 ±3 ct y de C2 a C3 ±21 ct (STK: +16 ct en C5, +27 ct en C6 y mudo debajo).
            const auto lipHz = juce::jlimit (1.0, 0.45 * sampleRate,
                                             0.965 * frequency * std::pow (4.0, 2.0 * params.brassLip->load() - 1.0));
            const auto wl = juce::MathConstants<double>::twoPi * lipHz / sampleRate;
            const auto r = std::exp (-juce::MathConstants<double>::pi * lipHz / (15.0 * sampleRate));
            brassA1 = (float) (-2.0 * r * std::cos (wl));
            brassA2 = (float) (r * r);
            brassLipGain = (float) (0.7 * (1.0 - 2.0 * r * std::cos (wl) + r * r) / 0.24);
            brassSlide = 0.5f + params.brassSlide->load(); // STK Slide Length: el tubo de 0,5 a 1,5 veces
        }
        else if (isGuideMode (stringMode))
        {
            const auto p = 0.95 * (1.0 - (double) params.stringBright->load());
            const auto mag = (1.0 - p) / std::sqrt (1.0 - 2.0 * p * std::cos (w0) + p * p);
            guideP = (float) p;
            guideB0 = (float) ((1.0 - p) * juce::jmin (0.99999, g / mag));
            guideTau = std::atan2 (p * std::sin (w0), 1.0 - p * std::cos (w0)) / w0;
            // Posición del arco, el martillo o la bobina; con Harmonic, relativa al tramo que vibra (1/n de la cuerda)
            guideBeta = juce::jlimit (0.02f, 0.5f, params.stringPick->load() * (float) stringHarm);
            bowSlope = 5.0f - 4.0f * params.stringBowPressure->load();                 // Bow: slope = 5 - 4·presión (STK Bowed)
            hammerK = std::pow (10.0f, 6.0f + 4.0f * params.stringHammerFelt->load()); // Hammer: rigidez del fieltro (renderGuide)
            ebowGain = 0.5f + 1.5f * params.stringEbowDrive->load();                    // E-Bow: fuerza del electroimán
            bowVelTarget = stringGate ? 0.03f + 0.2f * noteVelocity : 0.0f; // STK: maxVelocity = 0,03 + 0,2·amplitud
            bowAttackCoef = 1.0f - std::exp (-1.0f / (0.02f * (float) sampleRate)); // el arco acelera en 20 ms (estimado)
        }
    }

public:
    // Frecuencia de la nota (Hz, sin modulaciones): la lee el procesador para Tune F1 del filtro de formantes (hilo de audio)
    double noteFrequency() const noexcept { return frequency; }

    // Diálogo Formula...: la fuente Math Models sola (sin Level, envolvente, filtro ni efectos) con los parámetros actuales, nota
    // f0 a velocidad velocity; la tecla se suelta en la muestra gateSamples (Bow y E-Bow). Solo en una voz propia del diálogo
    // (con su frecuencia de muestreo), nunca en una del sintetizador. Noise Burst usa siempre la misma semilla
    void renderMathPreview (float* out, int numSamples, double f0, float velocity, int gateSamples)
    {
        frequency = f0;
        noteVelocity = velocity;
        rng.setSeed (0x5EED);
        stringActive = false;
        startString (f0, false, true);
        for (int i = 0; i < numSamples; i += 32) // bloques de 32 muestras, como un búfer corto del anfitrión
        {
            if (i >= gateSamples) stringGate = false;
            updateStringParams();
            for (int j = i; j < juce::jmin (numSamples, i + 32); ++j)
                out[j] = renderString (f0 / getSampleRate());
        }
    }

private:
    // Cuerda pulsada: Karplus-Strong extendido (Jaffe y Smith 1983; ccrma.stanford.edu/~jos/pasp, EKS).
    //  Excitación (al pulsar): un periodo de ruido blanco -> pasa-bajos de nivel dinámico R = e^(-π·L/fs),
    //  L = 200 Hz·2^(7·Brightness) -> peine de posición de púa 1 - z^(-round(β·N)) -> normalizado a pico 0,8.
    //  Lazo: retardo leído con Hermite (afinación fraccionaria continua: pitch bend y vibrato sin saltos) + filtro
    //  (1 - S) + S·z^-1 (amortiguación, S muestras de retardo) × ρ. Retardo total = fs/f -> d = fs/f - 1 - S.
    //  S y ρ: ver renderNextBlock (ganancia por periodo a la fundamental para caer 60 dB en Decay segundos).
    void startString (double f0, bool retrigger = false, bool preview = false)
    {
        const auto wasGuide = stringActive && isGuideMode (stringMode);
        const auto oldMode = stringMode;
        const auto wasActive = stringActive;
        const auto oldHarm = stringHarm;
        // la vista previa suena aunque Level esté a 0; None (stringExcite 0) no arranca la capa
        stringActive = (preview || params.stringLevel->load() > 0.0f) && params.stringExcite->load() >= 0.5f;
        if (! stringActive)
            return;
        stringMode = (int) params.stringExcite->load() - 1; // excNoise..excMallet: el índice del parámetro menos None
        stringHarm = 1 + (int) params.stringHarmonic->load();
        stringGate = true;

        // Modal: copia la receta publicada (la de la nota no cambia si se edita mientras suena) y arranca los modos en fase 0
        if (stringMode == excModal)
        {
            stringHarm = 1; // Harmonic, Buzz y Position no actúan
            modalCount = 0;
            if (const auto* recipe = modalSlot.current.load (std::memory_order_acquire))
            {
                modalCount = recipe->count;
                for (int k = 0; k < modalCount; ++k)
                {
                    modalRatio[(size_t) k] = recipe->ratio[(size_t) k];
                    modalTau[(size_t) k] = recipe->tau[(size_t) k];
                    modalEnv[(size_t) k] = recipe->amp[(size_t) k] * recipe->norm;
                    modalPhase[(size_t) k] = 0.0;
                    modalMul[(size_t) k] = 0.0f; // se calcula en el bloque, antes de la primera muestra
                    modalAudible[(size_t) k] = false;
                }
            }
            modalAge = 0;
            modalFade = juce::jmax (1, (int) std::round (0.0015 * getSampleRate()));
            juce::ignoreUnused (f0);
            return;
        }

        // Mallet: los modos de la receta en reposo y la baqueta tocando la superficie a la velocidad de la nota. En un
        // redisparo de Mono/Legato con la receta sonando, los modos siguen y la baqueta vuelve a golpear
        if (stringMode == excMallet)
        {
            stringHarm = 1;
            const auto* recipe = modalSlot.current.load (std::memory_order_acquire);
            const auto keep = retrigger && wasActive && oldMode == stringMode && recipe != nullptr && recipe->count == malletCount;
            malletCount = recipe != nullptr ? recipe->count : 0;
            malletNorm = recipe != nullptr ? recipe->norm : 1.0f;
            for (int k = 0; k < malletCount; ++k)
            {
                auto& m = malletModes[(size_t) k];
                if (! keep)
                    m = {};
                m.ratio = recipe->ratio[(size_t) k];
                m.amp = recipe->amp[(size_t) k];
                m.tau = recipe->tau[(size_t) k];
            }
            auto surface = 0.0;
            for (int k = 0; k < malletCount; ++k)
                surface += malletModes[(size_t) k].p0;
            malletY = surface;
            // Velocidad de golpe 0,2 + 0,8·velocidad (como el suelo de Hammer): con v = velocidad, de 30 a 127 el nivel
            // cambiaba 26,5 dB (medido en A3: el contacto lento de una baqueta blanda atenúa también el modo 1)
            malletV = 0.2 + 0.8 * (double) noteVelocity;
            juce::ignoreUnused (f0);
            return;
        }

        // Banded: STK vacía las guías y los filtros en cada noteOn (setFrequency) y golpea (pluck) o empieza a frotar
        if (stringMode == excBanded)
        {
            stringHarm = 1; // Harmonic, Buzz y Position no actúan
            const auto sr = getSampleRate();
            const auto shape = juce::jlimit (0, 3, (int) params.bandedShape->load());
            const auto& preset = bandPresets()[(size_t) shape];
            bandCount = preset.count;
            bandBowing = (int) params.bandedExcite->load() == 1;
            bandGain = bandBowing ? bandBowGains[shape] : bandStrikeGains[shape];
            // Tramos: 2 periodos de cada modo + 4 (un bend de una octava abajo cabe); si no caben, se reducen en proporción
            auto need = 0.0;
            for (int k = 0; k < bandCount; ++k)
                need += 2.0 * sr / (f0 * (double) preset.ratio[k]) + 4.0;
            const auto fit = juce::jmin (1.0, (double) bandSize / need);
            auto base = 0;
            for (int k = 0; k < bandCount; ++k)
            {
                auto& m = bandModes[(size_t) k];
                m = {};
                m.ratio = preset.ratio[k];
                m.gain0 = preset.gain[k];
                m.excite = preset.excite[k];
                m.base = base;
                m.size = juce::jlimit (4, juce::jmax (4, bandSize - base), (int) ((2.0 * sr / (f0 * (double) m.ratio) + 4.0) * fit));
                base = juce::jmin (bandSize - 4, base + m.size);
            }
            std::fill (bandBuffer.begin(), bandBuffer.begin() + juce::jmax (bandUsed, base), 0.0f);
            bandUsed = base;
            // Golpe (STK pluck): cada guía recibe excitación·a/n durante floor(L/Lmin) muestras, con L el retardo del modo y
            // Lmin el del más agudo que suena. Al frotar, un golpe de 0,1·velocidad (el contacto del arco; adaptado: desde
            // reposo el arco de STK tarda 1,65 s en llegar a -6 dB de su nivel estable, así 0,95 s; prototipo, Tuned Bar en C4)
            auto active = 0;
            auto lMin = 1.0e9;
            for (int k = 0; k < bandCount; ++k)
                if (const auto fm = f0 * (double) bandModes[(size_t) k].ratio; bandModeOn (fm, sr))
                {
                    ++active;
                    lMin = juce::jmin (lMin, sr / fm);
                }
            const auto amp = bandBowing ? 0.1f * noteVelocity : noteVelocity;
            // Baqueta (adaptado; solo al golpear las barras, Uniform y Tuned Bar): cada modo pesa
            // ((1 + (f_k/fc)²) / (1 + (f_1/fc)²))^-4, un paso bajo de orden 8 normalizado al modo 1, con
            // fc = 2012 Hz·1,2306^((v - 80)/40), v = velocidad MIDI. Ajustado por mínimos cuadrados a los modos 4 y 10 de los golpes
            // de un vibráfono (Iowa MIS, C4-B4: mediana -25,8 y -83,9 dB del modo 1 en mf, -19,4 y -72,5 en ff; STK, -11,8 y
            // -25,2 a cualquier velocidad), suponiendo mf = velocidad 80 y ff = 120: fc 2012 Hz (mf) y 2476 Hz (ff); error
            // mediano de -0,2/+4,7 dB (mf) y -4,0/-0,3 dB (ff), y ±7-13 dB de una nota a otra (la posición del golpe frente a
            // los nodos de cada modo, que no se modela). STK llena todas las guías por igual: suena 13 dB más brillante en el modo 4
            const auto mallet = ! bandBowing && shape <= 1;
            const auto fc = 2012.0 * std::pow (2476.0 / 2012.0, (127.0 * (double) noteVelocity - 80.0) / 40.0);
            const auto ref1 = 1.0 + std::pow (f0 * (double) bandModes[0].ratio / fc, 2.0);
            for (int k = 0; k < bandCount && active > 0; ++k)
            {
                auto& m = bandModes[(size_t) k];
                const auto fm = f0 * (double) m.ratio;
                if (! bandModeOn (fm, sr))
                    continue;
                const auto weight = mallet ? (float) std::pow ((1.0 + (fm / fc) * (fm / fc)) / ref1, -4.0) : 1.0f;
                const auto v = m.excite * amp * weight / (float) active;
                for (int j = juce::jmin (m.size, (int) (sr / fm / lMin)); --j >= 0;)
                {
                    bandBuffer[(size_t) (m.base + m.write)] = v;
                    m.write = m.write + 1 == m.size ? 0 : m.write + 1;
                }
            }
            // Arco (STK startBowing): velocidad máxima 0,03 + 0,1·a, ataque a·0,001 por muestra, cae a 0,9 (ADSR de 5 ms; el
            // mismo ritmo que el decaimiento de Flute en windBreath, 20/fs por muestra) y, al soltar, (1 - 0,5)·0,005 por
            // muestra (STK noteOff con amplitud 0,5: no hay velocidad de soltar)
            windEnv = 0.0f;
            windStage = bandBowing ? windAttack : windIdle;
            windMaxP = 0.03f + 0.1f * noteVelocity; windTarget = 1.0f; windAttackRate = 0.001f * noteVelocity;
            windSustain = 0.9f; windReleaseRate = 0.0025f;
            return;
        }

        // Shaker: STK noteOn suma a·0,1 a la energía (máximo 1); en un redisparo de Mono/Legato la sacudida continúa
        if (stringMode == excShaker)
        {
            stringHarm = 1;
            const auto kind = juce::jlimit (0, (int) shakerKinds().size() - 1, (int) params.shakerType->load());
            if (! (retrigger && wasActive && oldMode == stringMode && shakerKind == kind))
            {
                shakeEnergy = shakeLevel = shakeEq1 = shakeEq2 = 0.0f;
                shakeY1.fill (0.0f);
                shakeY2.fill (0.0f);
                stringHp = stringHpPrev = 0.0f;
                stringHpCoef = 1.0f - juce::MathConstants<float>::twoPi * 20.0f / (float) getSampleRate();
            }
            shakerKind = kind;
            shakeEnergy = juce::jmin (1.0f, shakeEnergy + 0.1f * noteVelocity);
            shakeFresh = true;
            juce::ignoreUnused (f0);
            return;
        }

        // Viento: el tubo arranca en reposo y el soplo sube con la envolvente de STK (noteOn de cada instrumento, con
        // amplitud = velocidad). En un redisparo de Mono/Legato del mismo instrumento sonando, el tubo sigue (cambio de
        // digitación sin dejar de soplar) y el soplo vuelve a subir hacia el valor de la nota nueva
        if (isWindMode (stringMode))
        {
            stringHarm = 1; // Harmonic, Buzz y Position no actúan
            if (! (retrigger && wasActive && oldMode == stringMode && windStage != windIdle))
            {
                stringBuffer.fill (0.0f);
                guideBuffer.fill (0.0f);
                stringWrite = guideWrite = 0;
                windLastOut = windZ1 = windY1 = windY2 = windDcX = windDcY = brassRad1 = brassRad2 = 0.0f;
                windEnv = 0.0f;
                stringHp = stringHpPrev = 0.0f;
                stringHpCoef = 1.0f - juce::MathConstants<float>::twoPi * 20.0f / (float) getSampleRate();
            }
            const auto a = noteVelocity;
            windOutGain = a + 0.001f; // STK Flute: outputGain = amplitud + 0,001 (Brass no lo usa)
            switch (stringMode)
            {
                case excReed:  // γ sube en 0,5 ms (el "aumento brusco" del artículo, sección IV.E) y baja en 20 ms al soltar;
                               // la velocidad decide γ (reedGamma), no la envolvente. Tasas a 44,1 kHz como las de STK
                    windMaxP = 1.0f; windTarget = 1.0f; windAttackRate = 1.0f / (0.0005f * 44100.0f); windSustain = 1.0f;
                    windReleaseRate = 1.0f / (0.02f * 44100.0f); break;
                case excFlute: // Flute::noteOn: ADSR (5 ms, 10 ms, 0,8, 10 ms), ataque 0,02·a. Presión (1 + 0,3·a) / 0,8 (STK:
                               // 1,1 + 0,2·a): con más presión o un chorro de 1,95 periodos el modelo tiene dos regímenes y
                               // el ruido elige uno (medido: centroide 1,66 o 2,73·f0 según la semilla); así, uno solo
                    windMaxP = (1.0f + 0.3f * a) / 0.8f; windTarget = 1.0f; windAttackRate = 0.02f * a; windSustain = 0.8f;
                    windReleaseRate = 0.02f * a;
                    // Inclinación de timbre por velocidad, calibrada (no física): y + s·paso alto 1 kHz, s = -6,3 + 17,1·a
                    // (-0,9 a 8). El chorro polinómico de STK no aclara el timbre al soplar más; con s, centroide 1,14·f0 en pp,
                    // 2,81 en mf y 3,39 en ff frente a 1,09, 2,78 y 3,52 de una flauta (Iowa MIS, C4; prototipo)
                    fluteTilt = juce::jlimit (-0.9f, 8.0f, -6.3f + 17.1f * a);
                    break;
                default:       // Brass::noteOn: ADSR (5 ms, 1 ms, 1, 10 ms), ataque 0,001·a, maxPressure = a
                    windMaxP = a; windTarget = 1.0f; windAttackRate = 0.001f * a; windSustain = 1.0f;
                    windReleaseRate = 0.005f * a; break;
            }
            windStage = windAttack;
            juce::ignoreUnused (f0);
            return;
        }

        // Bow, Hammer, E-Bow: la cuerda arranca en reposo y la excitación actúa en renderGuide. En un redisparo de Mono/Legato
        // con la cuerda sonando no se vacía (un cambio de dedo con el arco apoyado; un martillo vuelve a golpear la cuerda que
        // ya vibra)
        if (isGuideMode (stringMode))
        {
            if (! (retrigger && wasGuide && oldHarm == stringHarm))
            {
                stringBuffer.fill (0.0f);
                guideBuffer.fill (0.0f);
                stringWrite = guideWrite = 0;
                bowVel = guideLp = hammerStringY = 0.0f;
                stiffX.fill (0.0f);
                stiffY.fill (0.0f);
                tensionState = tensionDelta = tensionPeak = 0.0;
                stringHp = stringHpPrev = 0.0f;
                if (std::exchange (stringPickupUsed, false)) pickupBuffer.fill (0.0f);
                stringHpCoef = 1.0f - juce::MathConstants<float>::twoPi * 20.0f / (float) getSampleRate();
                ebowSeed = true; // E-Bow: un ruido mínimo de partida (la bobina amplifica la vibración que ya hay)
            }
            hammerY = hammerStringY;                                 // el martillo parte tocando la cuerda
            hammerV = 0.5f + 4.5f * noteVelocity;                    // velocidad de impacto (escala propia)
            hammerAway = 0;
            juce::ignoreUnused (f0);
            return;
        }

        const auto sr = getSampleRate();
        const auto period = juce::jlimit (4, stringSize - 8, (int) std::round (sr / f0));
        const auto L = juce::jmin (0.45 * sr, 200.0 * std::exp2 (7.0 * params.stringBright->load()));
        const auto R = (float) std::exp (-juce::MathConstants<double>::pi * L / sr);
        const auto pick = juce::jlimit (1, period - 1, (int) std::round (params.stringPick->load() * period));

        std::array<float, stringSize> burst {};
        float lp = 0.0f, peak = 1.0e-9f;
        if (stringMode == excPick)
        {
            // Pick: desplazamiento inicial triangular con el vértice en la púa (armónicos ∝ sin(π·k·β)/k²); el paso bajo de
            // Brightness redondea el vértice, en las dos direcciones (sin retardo neto). No gasta números aleatorios
            for (int n = 0; n < period; ++n)
                burst[(size_t) n] = n < pick ? (float) n / (float) pick : (float) (period - n) / (float) (period - pick);
            for (int pass = 0; pass < 2; ++pass)
            {
                lp = burst[(size_t) (pass == 0 ? 0 : period - 1)];
                for (int i = 0; i < period; ++i)
                {
                    auto& b = burst[(size_t) (pass == 0 ? i : period - 1 - i)];
                    lp += (1.0f - R) * (b - lp);
                    b = lp;
                }
            }
        }
        else
        {
            for (int n = 0; n < period; ++n)
            {
                lp += (1.0f - R) * (2.0f * rng.nextFloat() - 1.0f - lp);
                burst[(size_t) n] = lp;
            }
            for (int n = period - 1; n >= pick; --n) // peine de posición de púa (de atrás adelante: usa valores sin modificar)
                burst[(size_t) n] -= burst[(size_t) (n - pick)];
        }
        float mean = 0.0f; // sin DC: el peine de púa no la anula en una ráfaga finita
        for (int n = 0; n < period; ++n)
            mean += burst[(size_t) n] / (float) period;
        for (int n = 0; n < period; ++n)
        {
            burst[(size_t) n] -= mean;
            peak = juce::jmax (peak, std::abs (burst[(size_t) n]));
        }

        stringBuffer.fill (0.0f);
        stringWrite = 0;
        // Buzz: tramo del puente en diferencias finitas, J puntos (1 % de la media longitud de onda, 2..256), en reposo. Un
        // puente de sitar mide del orden de 1 cm sobre unos 90 cm de cuerda (estimado). Medido en el prototipo: con un tramo del
        // 12 % el brillo caía de 3495 a 232 Hz en 0,5 s (un barrido de "disparo"); con el 1 %, estable. La excitación entra
        // entera en el lazo (lo que caería en el tramo, un 1 %, se pierde)
        stringBuzzOn = params.stringBuzz->load() > 0.0f;
        if (stringBuzzOn)
        {
            const auto halfPeriod = 0.5 * sr / (f0 * stringHarm);
            buzzJ = juce::jlimit (2, buzzMax, (int) std::round (0.01 * halfPeriod));
            std::fill (buzzY.begin(), buzzY.end(), 0.0f);
            std::fill (buzzYPrev.begin(), buzzYPrev.end(), 0.0f);
            buzzA = buzzBPrev = 0.0f;
        }
        if (stringHarm == 1)
        {
            for (int n = 0; n < period; ++n)
                pushString (0.8f * burst[(size_t) n] / peak);
        }
        else
        {
            // Armónico: un dedo en el nodo 1/n deja solo los modos k·n. En una cuerda ideal eso equivale a una cuerda n veces
            // más corta cuyo estado inicial es la media de los n desplazamientos de la cuerda entera (la media de n copias
            // desplazadas un periodo/n anula todo armónico que no sea múltiplo de n). Derivación propia; sin renormalizar: el
            // armónico pierde la energía de los modos que el dedo apaga, como en la cuerda real
            const auto sub = juce::jmax (4, (int) std::round ((double) period / stringHarm));
            for (int n = 0; n < sub; ++n)
            {
                float sum = 0.0f;
                for (int j = 0; j < stringHarm; ++j)
                    sum += burst[(size_t) ((n + (int) std::round ((double) j * period / stringHarm)) % period)];
                pushString (0.8f * sum / ((float) stringHarm * peak));
            }
        }
        stringPrev = stringHp = stringHpPrev = stringLp = 0.0f;
        stiffX.fill (0.0f);
        stiffY.fill (0.0f);
        tensionState = tensionDelta = tensionPeak = 0.0;
        if (std::exchange (stringPickupUsed, false)) pickupBuffer.fill (0.0f); // 32 KB: solo si la pastilla se usó
        stringHpCoef = 1.0f - juce::MathConstants<float>::twoPi * 20.0f / (float) sr;
    }

    void pushString (float x)
    {
        stringBuffer[(size_t) stringWrite] = x;
        stringWrite = (stringWrite + 1) & (stringSize - 1);
    }

    // Stiff: fase continua de un pasa todo (a + z^-1)/(1 + a·z^-1), φ(ω) = -ω + 2·atan(a·sin ω / (1 + a·cos ω)) (1 + a·cos ω > 0
    // con |a| < 1), y su retardo de grupo (1 - a²)/(1 + 2a·cos ω + a²)
    static double stiffPhase (double a, double w) { return -w + 2.0 * std::atan (a * std::sin (w) / (1.0 + a * std::cos (w))); }

    // Coeficiente de la cascada para una cuerda de frecuencia f0 e inarmonicidad B: el parcial k (12, o el último bajo 0,45·fs)
    // del lazo cae en k·f0·sqrt(1 + B·k²) (Fletcher 1962), con el retardo del lazo compensado en f0. Adaptado: Rauhala y
    // Välimäki dan una fórmula cerrada (ajustada a un piano, M = 8); medida en el prototipo (stiff_proto.py), acierta los parciales
    // 1-12 a ±1,8 ct hasta C4 con B <= 1e-4, pero con B = 1e-3 estira el 12 solo 80 de 116 ct y sobre C5 da a > 0 (los parciales
    // bajan: -27 ct). Aquí a se resuelve por bisección (el parcial sube al bajar a), y para cada a el parcial por Newton
    // protegido (Φ(ω) = ω·L - M·φ(ω), creciente, con L = N + M·φ(ω0)/ω0: el intervalo se estrecha y, si Newton se sale, se
    // biseca). Límite: el retardo de la cascada en la nota, como mucho el 80 % del periodo (L > 0). Prototipo (stiff_solve.py,
    // M = 16): parciales 1-24 a ±0,2-0,7 ct con B = 1e-5, ±6-8 ct con 1e-4 y ±97-100 ct con 1e-3 (de 394 ct de estiramiento
    // en k = 24). Coste: ~30 x 5 evaluaciones de fase, al pulsar o al cambiar B
    static double stiffSolve (double f0, double B, double sr)
    {
        constexpr auto twoPi = juce::MathConstants<double>::twoPi, pi = juce::MathConstants<double>::pi;
        const auto M = (double) stiffStages, n = sr / f0, w0 = twoPi / n;
        const auto k = (double) juce::jlimit (2, 12, (int) (0.45 * sr / f0));
        const auto target = k * f0 * std::sqrt (1.0 + B * k * k);
        const auto partial = [&] (double a) // frecuencia (Hz) del parcial k del lazo con coeficiente a
        {
            const auto L = n + M * stiffPhase (a, w0) / w0;
            auto wl = 0.0, wh = pi, w = juce::jmin (0.999 * pi, twoPi * k / n);
            for (int i = 0; i < 30; ++i)
            {
                const auto f = w * L - M * stiffPhase (a, w) - twoPi * k;
                if (std::abs (f) < 1.0e-10) // convergido (sin esta salida, con f = 0 el paso se rechazaba y saltaba al centro)
                    break;
                (f > 0.0 ? wh : wl) = w;
                const auto c = std::cos (w);
                const auto next = w - f / (L + M * (1.0 - a * a) / (1.0 + 2.0 * a * c + a * a));
                w = next > wl && next < wh ? next : 0.5 * (wl + wh);
                if (wh - wl < 1.0e-12)
                    break;
            }
            return w * sr / twoPi;
        };
        const auto delayAt = [&] (double a) { return -M * stiffPhase (a, w0) / w0; }; // retardo de la cascada en la nota
        auto lo = -0.999, hi = 0.0;
        if (delayAt (lo) > 0.8 * n)
        {
            auto a1 = lo, a2 = 0.0;
            for (int i = 0; i < 30; ++i)
            {
                const auto mid = 0.5 * (a1 + a2);
                (delayAt (mid) > 0.8 * n ? a1 : a2) = mid;
            }
            lo = a2;
        }
        if (partial (lo) < target)
            return lo; // ni la dispersión máxima permitida llega
        for (int i = 0; i < 30; ++i)
        {
            const auto mid = 0.5 * (lo + hi);
            (partial (mid) > target ? lo : hi) = mid;
        }
        return 0.5 * (lo + hi);
    }

    float stiffProcess (float x)
    {
        for (int i = 0; i < stiffStages; ++i)
        {
            const auto y = stiffA * x + stiffX[(size_t) i] - stiffA * stiffY[(size_t) i];
            stiffX[(size_t) i] = x;
            stiffY[(size_t) i] = y;
            x = y;
        }
        return x;
    }

    // Tension (Välimäki, Tolonen y Karjalainen, ICASSP 1999, sección 3.2, lazo único): la elongación de la cuerda es una
    // potencia de las pendientes, P = Σ (s(k) + s(N-1-k))², sumando la muestra k del lazo con la simétrica, y se integra con un
    // polo antes de acortar el lazo. Aquí el lazo lleva desplazamiento: s(k) = b(k) - b(k+1). Suma dispersa (su sección 3.2):
    // una pareja de cada m (a lo sumo 32 parejas por muestra) y por m. En las guías (Bow, Hammer, E-Bow), ondas de velocidad
    // en dos tramos: adaptado, P = Σ v² de los dos (la energía que lleva la cuerda; sin el término cruzado de las parejas),
    // a lo sumo 64 muestras por muestra
    // length: muestras del lazo (cuerda pulsada) o del tramo de la cejuela (guías); bridge: las del tramo del puente (guías) o -1
    double tensionPower (int length, int bridge) const
    {
        const auto pairs = juce::jmax (1, length / 2);
        const auto m = juce::jmax (1, (pairs + 31) / 32);
        auto p = 0.0;
        if (bridge >= 0)
        {
            const auto mg = juce::jmax (1, (length + bridge + 63) / 64);
            for (int k = 0; k < length; k += mg)
            {
                const auto a = stringBuffer[(size_t) ((stringWrite - 1 - k) & (stringSize - 1))];
                p += (double) (a * a);
            }
            for (int k = 0; k < bridge; k += mg)
            {
                const auto b = guideBuffer[(size_t) ((guideWrite - 1 - k) & (stringSize - 1))];
                p += (double) (b * b);
            }
            return p * mg;
        }
        auto at = [this] (int k) { return stringBuffer[(size_t) ((stringWrite - 1 - k) & (stringSize - 1))]; };
        for (int k = 0; k < pairs; k += m)
        {
            const auto s = (at (k) - at (k + 1)) + (at (length - 2 - k) - at (length - 1 - k));
            p += (double) (s * s);
        }
        return p * m;
    }

    // Acortamiento relativo del lazo por la tensión de esta muestra (0 sin Tension)
    double tensionStep (int length, int bridge)
    {
        if (! tensionOn)
            return 0.0;
        const auto p = tensionPower (length, bridge);
        tensionState = p + tensionPole * (tensionState - p);
        tensionPeak = juce::jmax (tensionPeak, tensionState);
        return tensionDelta = tensionPeak > 1.0e-12 ? juce::jmin (0.5, tensionGain * tensionState / tensionPeak) : 0.0;
    }

    // Lectura con Hermite de una guía: valor escrito hace 'delay' muestras (>= 2) en un búfer circular de stringSize
    static float readGuide (const std::array<float, 8192>& buf, int write, double delay)
    {
        const auto k = delay - 1.0; // at(0) = la última escrita = hace 1 muestra (se lee antes de escribir)
        const auto i = (int) k;
        const auto fr = (float) (k - i);
        auto at = [&] (int n) { return buf[(size_t) ((write - 1 - n) & 8191)]; };
        const auto xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
        const auto c1 = 0.5f * (x1 - xm1);
        const auto c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const auto c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * fr + c2) * fr + c1) * fr + x0;
    }

    // Buzz: puente de sitar (jawari) según Siddiq (2012). La cuerda roza un puente curvo: los J puntos junto al puente se
    // calculan en diferencias finitas con Δx = c·Δt (su ec. 9: y(n+1) = y(x+1) + y(x-1) - y(n-1)) y un perfil que la cuerda no
    // puede atravesar, p(k) = -profundidad·(k/J)², 0 en el apoyo. Adaptaciones (docs/engines/synth.md):
    //  - Siddiq resuelve así toda la cuerda; aquí solo el tramo del puente: el resto es el lazo de siempre (Decay, Damping y la
    //    afinación fraccionaria; en diferencias finitas la longitud sería entera: -16 ct en A4). Unión con el lazo, derivada de la
    //    identidad de D'Alembert y = y+ + y- (Smith, PASP, apéndice E): la onda que sale hacia la cejuela es b(n) = y_J(n) - a(n),
    //    con a(n) la que vuelve del lazo; el vecino de fuera del tramo es y_J+1(n) = b(n-1) + a(n+1).
    //  - Al chocar se fija solo la posición nueva del punto (la de Siddiq pierde la energía cinética fijando también la
    //    anterior; medido en el prototipo, eso hace diverger el esquema en el modo de Nyquist).
    //  - Tramo sin pérdidas ni rigidez (Siddiq: sus ec. 11-13); las pérdidas están en el lazo.
    // Salida: fuerza sobre el puente, proporcional a y_1 - y_0 = y_1 (su sección 3.6)
    float renderPluckBuzz (double dt)
    {
        const auto j = buzzJ;
        const auto period = 1.0 / dt;
        const auto delta = tensionStep ((int) period - 2 * j, -1);
        const auto d = juce::jlimit (3.0, (double) stringSize - 8.0, period / (1.0 + delta) - 2.0 * j - stringS - stringLpTau - stiffTau);
        // a(n+1): la onda que salió hace D muestras, con las pérdidas del lazo y la inversión de la cejuela
        const auto r = readGuide (stringBuffer, stringWrite, d - 1.0);
        auto v = stringRho * ((1.0f - stringS) * r + stringS * stringPrev);
        stringPrev = r;
        if (stiffOn)
            v = stiffProcess (v);
        if (stringLpA > 0.0f)
        {
            stringLp += (1.0f - stringLpA) * (v - stringLp);
            v = stringLp;
        }
        const auto aNext = -v;
        const auto yOut = buzzBPrev + aNext; // y_J+1(n)
        std::array<float, buzzMax + 2> yNew;
        yNew[0] = 0.0f;
        for (int k = 1; k <= j; ++k)
        {
            const auto right = k == j ? yOut : buzzY[(size_t) (k + 1)];
            auto y = right + buzzY[(size_t) (k - 1)] - buzzYPrev[(size_t) k];
            const auto x = (float) k / (float) j;
            const auto floor = -buzzDepth * x * x; // perfil del puente
            yNew[(size_t) k] = y < floor ? floor : y;
        }
        const auto b = buzzY[(size_t) j] - buzzA; // b(n) = y_J(n) - a(n)
        pushString (b);
        buzzBPrev = b;
        buzzA = aNext;
        const auto out = buzzY[1];
        std::copy (buzzY.begin(), buzzY.begin() + j + 1, buzzYPrev.begin());
        std::copy (yNew.begin(), yNew.begin() + j + 1, buzzY.begin());
        return buzzOutputGain * out;
    }

    // Guía de dos tramos con la excitación entre ellos (ondas de velocidad; Smith 1986, estructura de Bowed de STK): tramo del
    // puente β·N (ida y vuelta, con las pérdidas en el puente) y tramo de la cejuela (1 - β)·N, N = fs/f - τ del paso bajo. Cada
    // extremo refleja con signo cambiado. En la unión entra v_nueva hacia los dos lados; la velocidad de la cuerda allí es
    // vs + v_nueva, con vs = suma de las dos ondas que llegan. Salida: la onda que llega al puente
    float renderGuide (double dt)
    {
        // Tension: la potencia se mide con los tramos sin acortar y acorta los dos en proporción; Stiff, en el puente
        const auto nominal = 1.0 / dt - guideTau - stiffTau;
        const auto delta = tensionOn ? tensionStep ((int) (nominal * (1.0 - (double) guideBeta)), (int) (nominal * (double) guideBeta)) : 0.0;
        const auto total = juce::jlimit (4.0, (double) stringSize - 8.0, nominal / (1.0 + delta));
        const auto bridgeLen = juce::jlimit (2.0, total - 2.0, total * (double) guideBeta);
        const auto bridgeOut = readGuide (guideBuffer, guideWrite, bridgeLen);
        const auto neckOut = readGuide (stringBuffer, stringWrite, total - bridgeLen);
        guideLp = guideB0 * bridgeOut + guideP * guideLp;
        const auto bridgeRefl = -(stiffOn ? stiffProcess (guideLp) : guideLp), nutRefl = -neckOut;
        const auto vs = bridgeRefl + nutRefl;
        auto newVel = 0.0f;
        auto gain = 1.0f;
        if (stringMode == excBow)
        {
            // McIntyre, Schumacher y Woodhouse (1983): fricción del arco. Δv = v_arco - vs; v_nueva = Δv·T(Δv),
            // T(x) = min(0,98, max(0,01, (|slope·x| + 0,75)^-4)) (BowTable de STK): con Δv pequeña el arco agarra la cuerda,
            // con Δv grande resbala; de ahí el ciclo de Helmholtz
            // Al soltar la tecla el arco se levanta en ese instante (sin contacto, la cuerda vibra libre con su Decay). Medido:
            // con una rampa de velocidad y el arco apoyado, la cuerda se frenaba (-38 dB en 0,6 s en vez de -12 dB con Decay 3 s)
            bowVel = stringGate ? bowVel + bowAttackCoef * (bowVelTarget - bowVel) : 0.0f;
            if (bowVel > 1.0e-5f)
            {
                const auto dv = bowVel - vs;
                const auto t = std::abs (dv * bowSlope) + 0.75f;
                newVel = dv * juce::jlimit (0.01f, 0.98f, 1.0f / (t * t * t * t));
            }
            gain = bowOutputGain;
        }
        else if (stringMode == excHammer)
        {
            // Hall (1992): fieltro como muelle no lineal, F = K·x^p (x = compresión), p = 2,5 (Russell: 2,2-3,5 en martillos
            // usados, 2-3 el rango preferido). Martillo de masa m = 0,001 contra una cuerda de impedancia Z = 1 a cada lado
            // (escala propia): v_nueva = F/(2Z). Euler explícito; con K <= 1e10 es estable a 44,1 kHz (1e12 diverge).
            // Contacto medido en el prototipo a velocidad 0,8: 5,2 ms (K = 1e6) a 1,5 ms (K = 1e10), más corto cuanto más
            // fuerte el golpe, como en el piano. Tras 20 ms sin contacto y alejándose, el martillo deja de calcularse
            if (hammerAway < hammerAwayMax)
            {
                const auto ts = (float) (1.0 / getSampleRate());
                const auto x = hammerY - hammerStringY;
                const auto force = x > 0.0f ? hammerK * std::pow (x, 2.5f) : 0.0f;
                newVel = 0.5f * force;
                hammerV -= force / hammerMass * ts;
                hammerY += hammerV * ts;
                hammerStringY += (vs + newVel) * ts;
                hammerAway = force > 0.0f || hammerV > 0.0f ? 0 : hammerAway + 1;
            }
            gain = hammerOutputGain;
        }
        else // E-Bow
        {
            // Patente de Heet (1978): una bobina capta la vibración y otra empuja la cuerda con ella, amplificada. Modelo
            // propio: v_nueva = 0,05·G·0,1·tanh(vs / 0,1) (amplificador que satura) mientras se mantiene la tecla. Arranca de
            // un ruido mínimo y crece: en el prototipo, 50 % del nivel final en 810 ms (G mínima) a 350 ms (G máxima)
            if (std::exchange (ebowSeed, false))
                newVel = 1.0e-4f * (2.0f * rng.nextFloat() - 1.0f);
            if (stringGate)
                newVel += 0.005f * ebowGain * std::tanh (vs * 10.0f);
            gain = ebowOutputGain;
        }
        stringBuffer[(size_t) stringWrite] = bridgeRefl + newVel; // hacia la cejuela
        stringWrite = (stringWrite + 1) & (stringSize - 1);
        guideBuffer[(size_t) guideWrite] = nutRefl + newVel;       // hacia el puente
        guideWrite = (guideWrite + 1) & (stringSize - 1);
        return gain * bridgeOut;
    }

    // Math Models > Modal (Adrien 1991): Σ A_k·e^(-t/τ_k)·sin(2π·r_k·f·t) por acumuladores de fase (siguen el bend, el vibrato y
    // la deriva muestra a muestra) y caídas multiplicativas; entrada lineal de 1,5 ms. Sin la salida de 12 ms de los WAV
    // renderizados (era el final del fichero) y sin bloqueo de continua: así en C4 coincide con el sample que sustituye
    float renderModal (double dt)
    {
        auto s = 0.0f;
        for (int k = 0; k < modalCount; ++k)
        {
            auto& ph = modalPhase[(size_t) k];
            ph += (double) modalRatio[(size_t) k] * dt;
            ph -= std::floor (ph);
            if (modalAudible[(size_t) k])
                s += modalEnv[(size_t) k] * (float) std::sin (juce::MathConstants<double>::twoPi * ph);
            modalEnv[(size_t) k] *= modalMul[(size_t) k];
        }
        const auto w = modalAge < modalFade ? (float) modalAge / (float) modalFade : 1.0f;
        ++modalAge;
        return s * w;
    }

    static constexpr int bandMaxModes = 12;
    struct BandPreset { int count; float ratio[bandMaxModes], gain[bandMaxModes], excite[bandMaxModes]; };
    // Shaker (renderShaker): instrumento de STK Shakers con hasta 5 resonancias
    struct ShakerKind
    {
        float objects, gain, soundDecay, systemDecay, decayScale, vary;
        int count;
        float freq[5], radius[5], level[5];
        bool varies[5];
        float eq[3];
    };
    // Math Models > Mallet (Avanzini y Rocchesso 2001; esquema de SDT, SDTInteractor_dsp): la fuerza se calcula con las posiciones
    // y velocidades de la muestra anterior (explícita, sin iterar), empuja los modos (+f, todos con ganancia 1 en el punto de
    // golpe) y frena la baqueta (-f/m). La superficie es Σ p_k; la compresión x = y_baqueta - superficie
    float renderMallet()
    {
        const auto dt = 1.0 / getSampleRate();
        auto surface = 0.0, surfaceV = 0.0;
        for (int k = 0; k < malletCount; ++k)
        {
            surface += malletModes[(size_t) k].p0;
            surfaceV += malletModes[(size_t) k].v;
        }
        auto force = 0.0;
        if (const auto x = malletY - surface; x > 0.0)
        {
            force = malletK * std::pow (x, 2.8) * (1.0 + malletMu * (malletV - surfaceV));
            force = std::isfinite (force) ? juce::jmax (0.0, force) : 0.0; // nunca atrae (Hunt-Crossley: f >= 0 al rebotar)
        }
        malletV -= force / malletMass * dt;
        malletY += malletV * dt;
        auto out = 0.0;
        for (int k = 0; k < malletCount; ++k)
        {
            auto& m = malletModes[(size_t) k];
            if (m.omega <= 0.0)
                continue;
            const auto p = m.b1 * force - m.a1 * m.p0 - m.a2 * m.p1;
            m.v = m.b0v * p + m.b1v * m.p0;
            m.p1 = m.p0;
            m.p0 = p;
            out += m.amp * m.omega * p;
        }
        return (float) (out * malletScale);
    }

    // Presets de STK BandedWG::setPreset (Essl; MIT-STK): relación de cada modo, ganancia por vuelta y excitación.
    // Uniform Bar 0,9^(k+1); Tuned Bar y Glass Harmonica 0,999^(k+1); Tibetan Bowl, los 12 modos medidos (ICMC 2002)
    static const std::array<BandPreset, 4>& bandPresets()
    {
        static const std::array<BandPreset, 4> presets {{
            { 4, { 1.0f, 2.756f, 5.404f, 8.933f }, { 0.9f, 0.81f, 0.729f, 0.6561f }, { 1.0f, 1.0f, 1.0f, 1.0f } },
            { 4, { 1.0f, 4.0198391420f, 10.7184986595f, 18.0697050938f }, { 0.999f, 0.998001f, 0.997003f, 0.996006f },
              { 1.0f, 1.0f, 1.0f, 1.0f } },
            { 5, { 1.0f, 2.32f, 4.25f, 6.63f, 9.38f }, { 0.999f, 0.998001f, 0.997003f, 0.996006f, 0.995010f },
              { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
            { 12, { 0.996108344f, 1.0038916562f, 2.979178f, 2.99329767f, 5.704452f, 5.704452f, 8.9982f, 9.01549726f, 12.83303f,
                    12.807382f, 17.2808219f, 21.97602739726f },
              { 0.999925960128219f, 0.999925960128219f, 0.999982774366897f, 0.999982774366897f, 1.0f, 1.0f, 1.0f, 1.0f,
                0.999965497558225f, 0.999965497558225f, 1.0f, 1.0f },
              { 1.1900357f, 1.1900357f, 1.0914886f, 1.0914886f, 4.2995041f, 4.2995041f, 4.0063034f, 4.0063034f, 0.7063034f,
                0.7063034f, 5.7063034f, 5.7063034f } } }};
        return presets;
    }

    // Un modo suena si cabe bajo 0,45·fs y su guía tiene al menos 1 muestra (STK: longitud > 2)
    static bool bandModeOn (double fm, double sr) { return fm < 0.45 * sr && sr / fm - 1.0 >= 1.0; }

    // Math Models > Banded (Essl y Cook 1999; STK BandedWG::tick): cada modo k es una guía de retardo d_k con un paso banda en
    // su frecuencia; con el arco, la diferencia entre su velocidad y la suma de las guías pasa por la tabla de fricción (BowTable,
    // offset 0: (|s·x| + 0,75)^-4 entre 0,01 y 0,98) y entra en todas. Salida: 4·Σ paso bandas (STK)
    float renderBanded (double dt)
    {
        auto input = 0.0f;
        if (bandBowing)
        {
            auto velIn = 0.0f;
            for (int k = 0; k < bandCount; ++k)
                if (bandModes[(size_t) k].on)
                    velIn += 0.999f * bandModes[(size_t) k].last; // STK: baseGain 0,999, integrationConstant 0
            const auto x = windBreath() - velIn;
            const auto q = std::abs (x * bandSlope) + 0.75f, q2 = q * q;
            input = x * juce::jlimit (0.01f, 0.98f, 1.0f / (q2 * q2)) / (float) bandActive;
        }
        auto s = 0.0f;
        for (int k = 0; k < bandCount; ++k)
        {
            auto& m = bandModes[(size_t) k];
            if (! m.on)
                continue;
            const auto u = input + m.g * m.last;
            const auto y = m.b0 * (u - m.x2) - m.a1 * m.y1 - m.a2 * m.y2;
            m.x2 = m.x1; m.x1 = u;
            m.y2 = m.y1; m.y1 = y;
            bandBuffer[(size_t) (m.base + m.write)] = y;
            m.write = m.write + 1 == m.size ? 0 : m.write + 1;
            // Lectura lineal a d muestras de la última escrita (0 = la última): vuelta de 1 + d + τ muestras = fs/(r·f)
            const auto d = juce::jlimit (0.0, (double) m.size - 3.0, 1.0 / (dt * (double) m.ratio) - 1.0 - m.tau);
            const auto i = (int) d;
            const auto fr = (float) (d - i);
            auto i0 = m.write - 1 - i;
            if (i0 < 0) i0 += m.size;
            const auto i1 = i0 == 0 ? m.size - 1 : i0 - 1;
            const auto a = bandBuffer[(size_t) (m.base + i0)], b = bandBuffer[(size_t) (m.base + i1)];
            m.last = a + fr * (b - a);
            s += y;
        }
        return 4.0f * s * bandGain;
    }

    // Instrumentos de STK Shakers (Cook; MIT-STK): piezas, ganancia, caída del sonido y del sistema, escala de Shake, variación
    // de frecuencia por choque, resonancias (Hz, radio a 44,1 kHz, nivel, si varían) y FIR final (b0, b1, b2)
    static const std::array<ShakerKind, 6>& shakerKinds()
    {
        static const std::array<ShakerKind, 6> kinds {{
            { 25.0f, 4.0f, 0.95f, 0.999f, 0.97f, 0.0f, 1, { 3200.0f }, { 0.96f }, { 1.0f }, { false }, { 1.0f, -1.0f, 0.0f } },   // Maraca
            { 512.0f, 8.0f, 0.96f, 0.997f, 0.97f, 0.0f, 1, { 3000.0f }, { 0.7f }, { 1.0f }, { false }, { 1.0f, -1.0f, 0.0f } },   // Cabasa
            { 64.0f, 4.0f, 0.96f, 0.999f, 0.94f, 0.0f, 1, { 5500.0f }, { 0.6f }, { 1.0f }, { false }, { 1.0f, 0.0f, -1.0f } },    // Sekere
            { 32.0f, 1.0f, 0.95f, 0.9985f, 0.95f, 0.05f, 3, { 2300.0f, 5600.0f, 8100.0f }, { 0.96f, 0.99f, 0.99f },             // Tambourine
              { 0.1f, 0.8f, 1.0f }, { false, true, true }, { 1.0f, 0.0f, -1.0f } },
            { 32.0f, 1.0f, 0.97f, 0.9994f, 0.9f, 0.03f, 5, { 2500.0f, 5300.0f, 6500.0f, 8300.0f, 9800.0f },                     // Sleigh Bells
              { 0.99f, 0.99f, 0.99f, 0.99f, 0.99f }, { 1.0f, 1.0f, 1.0f, 0.5f, 0.3f }, { true, true, true, true, true },
              { 1.0f, 0.0f, -1.0f } },
            { 1.2f, 0.4f, 0.9f, 0.9999f, 0.7f, 0.2f, 3, { 2800.0f, 2240.0f, 3360.0f }, { 0.995f, 0.995f, 0.995f },              // Bamboo Chimes
              { 1.0f, 1.0f, 1.0f }, { true, true, true }, { 1.0f, 0.0f, 0.0f } } }};
        return kinds;
    }

    // Math Models > Shaker (PhISEM, Cook 1997; STK Shakers::tick): la energía de la sacudida cae en cada muestra; un choque ocurre
    // con probabilidad N/1024 y suma la energía al nivel del sonido, que entra como impulso en las resonancias y cae deprisa.
    // Adaptado: STK devuelve 0 en cuanto la energía baja de 0,001 (corta la cola de las resonancias: un clic); aquí suenan hasta
    // apagarse. Al soltar la tecla la energía pasa a 0 (STK noteOff). Choques con el generador de la voz (sembrado)
    float renderShaker()
    {
        const auto& kind = shakerKinds()[(size_t) shakerKind];
        if (! stringGate)
            shakeEnergy = 0.0f;
        shakeEnergy *= shakeSys;
        auto input = 0.0f;
        if (shakeEnergy >= 0.001f && rng.nextFloat() * 1024.0f < shakeChance)
        {
            shakeLevel += shakeEnergy;
            input = shakeLevel;
            if (kind.vary > 0.0f)
                for (int i = 0; i < kind.count; ++i)
                    if (kind.varies[i])
                        shakeA1[(size_t) i] = -2.0f * shakeR[(size_t) i]
                                              * std::cos (juce::MathConstants<float>::twoPi * shakeHz[(size_t) i]
                                                          * (1.0f + kind.vary * (2.0f * rng.nextFloat() - 1.0f)) / (float) getSampleRate());
        }
        shakeLevel *= shakeSnd;
        auto s = 0.0f;
        for (int i = 0; i < kind.count; ++i)
        {
            const auto r = shakeR[(size_t) i];
            const auto y = input * kind.level[i] * shakeGain - shakeA1[(size_t) i] * shakeY1[(size_t) i] - r * r * shakeY2[(size_t) i];
            shakeY2[(size_t) i] = shakeY1[(size_t) i];
            shakeY1[(size_t) i] = y;
            s += y;
        }
        const auto out = kind.eq[0] * s + kind.eq[1] * shakeEq1 + kind.eq[2] * shakeEq2;
        shakeEq2 = shakeEq1;
        shakeEq1 = s;
        return out * shakerGains[shakerKind];
    }

    float renderString (double dt)
    {
        if (stringMode == excModal)
            return renderModal (dt);
        if (stringMode == excBanded)
            return renderBanded (dt); // sin continua: los pasos banda tienen un cero en 0 Hz
        if (stringMode == excMallet)
            return renderMallet();    // sin continua: la salida es Σ A_k·ω_k·p_k de osciladores sin componente en 0 Hz
        if (isWindMode (stringMode) || stringMode == excShaker)
        {
            // Bloqueo de DC a 20 Hz: el soplo entra en el tubo como presión continua (STK Clarinet no la quita); los impulsos
            // del Shaker son positivos, y el FIR de Bamboo Chimes (1, 0, 0) no quita su continua
            const auto w = stringMode == excShaker ? renderShaker() : renderWind (dt);
            stringHp = w - stringHpPrev + stringHpCoef * stringHp;
            stringHpPrev = w;
            return stringHp;
        }
        const auto dts = dt * (double) stringHarm; // Harmonic: la cuerda suena n veces más aguda
        const auto y = isGuideMode (stringMode) ? renderGuide (dts) : stringBuzzOn ? renderPluckBuzz (dts) : renderPluck (dts);
        auto out = y;
        if (stringPickupPos > 0.004f) // pastilla: peine 0,5·(y[n] - y[n - γ·N]) (N = periodo), lectura lineal
        {
            stringPickupUsed = true;
            pickupBuffer[(size_t) pickupWrite] = y;
            const auto back = juce::jlimit (1.0, (double) stringSize - 2.0, (double) stringPickupPos / dts);
            const auto j = (int) back;
            const auto fj = (float) (back - j);
            const auto p0 = pickupBuffer[(size_t) ((pickupWrite - j) & (stringSize - 1))];
            const auto p1 = pickupBuffer[(size_t) ((pickupWrite - j - 1) & (stringSize - 1))];
            pickupWrite = (pickupWrite + 1) & (stringSize - 1);
            out = 0.5f * (y - (p0 + fj * (p1 - p0)));
        }
        // Bloqueo de DC a 20 Hz: la continua circula en el lazo casi sin pérdidas (ganancia ρ por periodo)
        stringHp = out - stringHpPrev + stringHpCoef * stringHp;
        stringHpPrev = out;
        return stringHp;
    }

    // Lectura con interpolación lineal (STK DelayL) a 'delay' muestras de la última escrita (0 = la última)
    template <size_t Size>
    static float readLinear (const std::array<float, Size>& buffer, int write, double delay)
    {
        const auto d = juce::jlimit (0.0, (double) Size - 3.0, delay);
        const auto i = (int) d;
        const auto fr = (float) (d - i);
        const auto a = buffer[(size_t) ((write - 1 - i) & (int) (Size - 1))];
        const auto b = buffer[(size_t) ((write - 2 - i) & (int) (Size - 1))];
        return a + fr * (b - a);
    }

    // Envolvente de soplo de STK (Envelope / ADSR lineales): sube a windTarget, cae a windSustain y, al soltar la tecla, baja a 0
    float windBreath()
    {
        if (! stringGate && windStage != windIdle && windStage != windRelease)
            windStage = windRelease;
        const auto k = windRateScale;
        switch (windStage)
        {
            case windAttack:
                windEnv += windAttackRate * k;
                if (windEnv >= windTarget) { windEnv = windTarget; windStage = windEnv > windSustain ? windDecay : windSustained; }
                break;
            case windDecay: // Flute: de 1 a 0,8 en 10 ms (STK: ADSR::setDecayTime, ya en segundos)
                windEnv -= 0.2f / (0.01f * (float) getSampleRate());
                if (windEnv <= windSustain) { windEnv = windSustain; windStage = windSustained; }
                break;
            case windRelease:
                windEnv -= windReleaseRate * k;
                if (windEnv <= 0.0f) { windEnv = 0.0f; windStage = windIdle; }
                break;
            default: break;
        }
        return windMaxP * windEnv;
    }

    // Viento (Reed, Flute, Brass): los tick() de STK Clarinet, Flute y Brass (Cook y Scavone, MIT-STK) con su retardo
    // recalculado en cada muestra desde dt (bend y vibrato). Adaptado: sin el vibrato propio de STK (lo hacen el LFO y la
    // matriz del Synth); ruido del generador de la voz (sembrado); tasas escaladas a 44,1 kHz (windBreath)
    float renderWind (double dt)
    {
        auto breath = windBreath();
        switch (stringMode)
        {
            case excReed:
            {
                juce::ignoreUnused (windOutGain);
                // Guillemain, Kergomard y Voinier 2005, esquema explícito (26)-(30) con bc0 = 1. pe (presión en la boquilla)
                // en stringBuffer y ue (flujo) en guideBuffer, al mismo índice. Retardo D = fs/(2f) fraccional (el artículo
                // usa un entero), menos el retardo de fase del filtro de pérdidas y la corrección de longitud de la caña
                const auto gamma = reedGamma * breath * (1.0f + reedNoise * (2.0f * rng.nextFloat() - 1.0f));
                const auto pe1 = stringBuffer[(size_t) ((stringWrite - 1) & (stringSize - 1))];
                const auto ue1 = guideBuffer[(size_t) ((guideWrite - 1) & (stringSize - 1))];
                // Caña (19): oscilador de una masa, fr = 2205 Hz y qr = 0,6 (artículo, fig. 14: 2205 Hz y 0,3; con 0,3 el
                // modelo chilla en el tercer modo en C4 con ataques lentos; 0,6 es el mejor ajuste a las grabaciones)
                const auto x = reedB1 * pe1 + reedXa1 * windZ1 + reedXa2 * windY2;
                windY2 = windZ1;
                windZ1 = x;
                const auto D = juce::jmax (2.0, 0.5 / dt - reedTauLoss - reedTuneSamples) - 1.0; // muestras desde la última
                const auto peD = readLinear (stringBuffer, stringWrite, D);
                const auto ueD = readLinear (guideBuffer, guideWrite, D);
                const auto V = -reedA1 * ue1 - reedB0 * ueD + reedA1 * pe1 - reedB0 * peD; // (17) sin el término ue(n)
                const auto opening = 1.0f - gamma + x;
                const auto W = opening > 0.0f ? reedZeta * opening : 0.0f; // (28)
                const auto gv = gamma - V;
                const auto ue = 0.5f * (gv >= 0.0f ? 1.0f : -1.0f) * (-W * W + W * std::sqrt (W * W + 4.0f * std::abs (gv))); // (29)
                const auto pe = ue + V;                                                                              // (30)
                pushString (pe);
                guideBuffer[(size_t) guideWrite] = ue;
                guideWrite = (guideWrite + 1) & (stringSize - 1);
                // Presión exterior (13): diferencia de pe + ue; el artículo avisa de que exagera los agudos: paso bajo de un
                // polo a 1,5 kHz (corte de la fila de agujeros de un clarinete, orden de magnitud; mejor ajuste a las grabaciones)
                const auto sum = pe + ue;
                const auto ext = sum - windLastOut;
                windLastOut = sum;
                windY1 = (1.0f - reedLpA) * ext + reedLpA * windY1;
                return windY1 * windLevel * reedOutputGain;
            }
            case excFlute:
            {
                // Flute::tick. STK sintoniza el tubo a 2/3 de la nota y el chorro a 0,32 de él: el lazo del tubo mide 1,5
                // periodos y el del chorro, 1,5·1,32 = 1,98: el segundo modo sale +17 ct alto, más el adelanto del bloqueo de DC
                // (medido: +18..+33 ct de C3 a C6). Chorro hasta 2 periodos exactos con el bloqueo de DC, escalado por Jet / 0,32
                // (en su valor por defecto, exacto); medido en el plugin de C2 a C6, -21..+2 ct; bajo C4 no suena bien (como una
                // flauta)
                breath += breath * fluteNoise * (2.0f * rng.nextFloat() - 1.0f);
                const auto period = 1.0 / dt;
                // Adaptado (ajuste a las grabaciones de Iowa MIS): tubo abierto por los dos extremos, un periodo con dos
                // inversiones (STK: 1,5 periodos con una, un tubo cerrado sin armónicos pares: H2 a -26 dB frente a 0 dB en
                // una flauta real en C4 mf). El chorro sigue sumando 2 periodos con el tubo (primer modo, medido)
                const auto D = period - 1.0 - fluteTauLp - fluteTuneSamples;
                const auto jetDelay = juce::jmax (0.0, (2.0 * period - 1.0 - D - fluteTauLp - windTauDc) * (double) fluteJetRatio / 0.32);
                windY1 = (1.0f - flutePole) * windLastOut + flutePole * windY1; // OnePole
                const auto temp = -windY1;
                guideBuffer[(size_t) guideWrite] = breath - 0.5f * temp; // jetReflection 0,5
                guideWrite = (guideWrite + 1) & (stringSize - 1);
                const auto jet = readLinear (guideBuffer, guideWrite, jetDelay);
                const auto j = juce::jlimit (-1.0f, 1.0f, jet * (jet * jet - 1.0f)); // JetTable: x·(x² - 1)
                windDcY = j - windDcX + 0.99f * windDcY;                           // PoleZero::setBlockZero (0,99)
                windDcX = j;
                pushString (windDcY - 0.5f * temp);                                 // endReflection 0,5, invertida (extremo abierto)
                windLastOut = readLinear (stringBuffer, stringWrite, D);
                const auto y = 0.3f * windLastOut;
                windZ1 = (1.0f - fluteTiltA) * y + fluteTiltA * windZ1; // paso bajo de 1 kHz; y - windZ1 = paso alto
                // La inclinación sube el nivel (medido: pico x4,3 en mf y x5,4 en ff); 1/(1 + 0,6·s) lo devuelve al de sin ella
                return (y + fluteTilt * (y - windZ1)) / (1.0f + 0.6f * juce::jmax (0.0f, fluteTilt)) * windOutGain * fluteOutputGain;
            }
            default:
            {
                // Brass::tick. Retardo con interpolación pasa-todo (STK DelayA): D = N + α, α en [0,5, 1,5),
                // y[n] = c·x[n - N] + x[n - N - 1] - c·y[n - 1], c = (1 - α) / (1 + α)
                const auto mouth = 0.3f * breath;
                const auto bore = 0.85f * windLastOut;
                const auto lip = brassLipGain * (mouth - bore) - brassA1 * windY1 - brassA2 * windY2; // BiQuad (ganancia: arriba)
                windY2 = windY1;
                windY1 = lip;
                const auto area = juce::jmin (1.0f, lip * lip);
                const auto in = area * mouth + (1.0f - area) * bore;
                windDcY = in - windDcX + 0.99f * windDcY;
                windDcX = in;
                pushString (windDcY);
                // Tubo de dos periodos exactos con el bloqueo de DC (STK: 2·fs/f + 3, "fudge correction")
                const auto D = juce::jlimit (1.0, (double) stringSize - 4.0, (2.0 / dt - 1.0 - windTauDc) * (double) brassSlide);
                const auto n = (int) std::floor (D - 0.5);
                const auto alpha = (float) (D - n);
                const auto c = (1.0f - alpha) / (1.0f + alpha);
                const auto x0 = stringBuffer[(size_t) ((stringWrite - 1 - n) & (stringSize - 1))];
                const auto x1 = stringBuffer[(size_t) ((stringWrite - 2 - n) & (stringSize - 1))];
                windLastOut = c * x0 + x1 - c * windLastOut;
                // Radiación de la campana: deja salir los agudos y refleja los graves; paso alto de 2º orden (dos de un polo) a
                // 1,5 kHz. STK da la presión dentro del tubo: en C4 mf, H1 0 dB y centroide 2,05·f0 frente a H1 -22 dB y 5,12·f0
                // de una trompeta (Iowa MIS); con la radiación, 4,70·f0 (medido en el prototipo)
                const auto h1 = windLastOut - (brassRad1 = (1.0f - brassRadA) * windLastOut + brassRadA * brassRad1);
                const auto h2 = h1 - (brassRad2 = (1.0f - brassRadA) * h1 + brassRadA * brassRad2);
                return h2 * windLevel * brassOutputGain;
            }
        }
    }

    // Noise Burst y Pick: Karplus-Strong extendido en un solo lazo (startString)
    float renderPluck (double dt)
    {
        // Tension acorta el lazo (sube la nota) con la elongación; Stiff descuenta el retardo de su cascada en la nota
        const auto period = 1.0 / dt;
        const auto delta = tensionStep ((int) period, -1);
        const auto d = juce::jlimit (1.0, (double) stringSize - 8.0, period / (1.0 + delta) - 1.0 - stringS - stringLpTau - stiffTau);
        const auto i = (int) d;
        const auto fr = (float) (d - i);
        auto at = [this] (int k) { return stringBuffer[(size_t) ((stringWrite - 1 - k) & (stringSize - 1))]; };
        const auto xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
        const auto c1 = 0.5f * (x1 - xm1);
        const auto c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const auto c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        const auto y = ((c3 * fr + c2) * fr + c1) * fr + x0;

        auto v = stringRho * ((1.0f - stringS) * y + stringS * stringPrev);
        if (stiffOn)
            v = stiffProcess (v);
        if (stringLpA > 0.0f) // Damping (ver renderNextBlock)
        {
            stringLp += (1.0f - stringLpA) * (v - stringLp);
            v = stringLp;
        }
        pushString (v);
        stringPrev = y;
        return y;
    }

    // Wavetable: nivel de mipmap L = ceil(log2(1024 / armónicos permitidos)), con armónicos permitidos = 0,5/dt (el más alto bajo
    // Nyquist). Interpolación lineal entre los dos fotogramas vecinos de Position y dentro de cada tabla (tablas de 2048 + guarda).
    float renderWavetable (const WavetableData& wt, double dt, float position)
    {
        const auto v = readWavetable (wt, wtPhase, dt, position) + glottalBreath (wt, wtPhase, position, breath1);
        wtPhase += dt;
        wtPhase -= std::floor (wtPhase);
        return v;
    }

    // Aliento (Breath) de la tabla Glottal (LF): ruido blanco uniforme ±1 por el flujo glotal U/Up en la fase y posición de la
    // tabla, como la breathiness del KlattGrid de Praat (ruido modulado por el flujo, máximo en la fase abierta). Escala: a
    // 100 %, ruido de pico igual al de la excitación principal de la tabla [E]: soplo casi susurrado. Otras tablas: 0
    float glottalBreath (const WavetableData& wt, double phase, float position, float amount) noexcept
    {
        if (amount <= 0.0f || wt.flow.empty())
            return 0.0f;
        breathRng = breathRng * 1664525u + 1013904223u;
        const auto noise = (float) (breathRng >> 8) * (2.0f / 16777216.0f) - 1.0f;
        return amount * noise * wt.flowAt ((float) phase, position);
    }

    // Lectura sin estado (fase dada): la usan la fuente Wavetable (wtPhase) y Osc 2 en modo Wavetable (osc2Phase)
    static float readWavetable (const WavetableData& wt, double phase, double dt, float position)
    {
        const auto allowed = juce::jmax (1.0, 0.5 / juce::jmax (1.0e-9, dt));
        const auto mip = juce::jlimit (0, WavetableData::numLevels - 1, (int) std::ceil (std::log2 (1024.0 / allowed)));
        const auto framePos = position * (float) (wt.numFrames - 1);
        const auto f0 = juce::jmin (wt.numFrames - 1, (int) framePos);
        const auto f1 = juce::jmin (wt.numFrames - 1, f0 + 1);
        const auto ff = framePos - (float) f0;
        // Contrato: fase en [0, 1). Se normaliza aquí también (FM, sync y extremos de afinación no deben salir de la tabla)
        auto ph = phase - std::floor (phase);
        if (! (ph >= 0.0 && ph < 1.0))
            ph = 0.0; // NaN o redondeo a 1
        const auto x = ph * WavetableData::frameSize;
        const auto i = juce::jlimit (0, WavetableData::frameSize - 1, (int) x); // a[i + 1] cae como mucho en la guarda
        const auto fr = (float) (x - i);
        const auto* a = wt.table (f0, mip);
        const auto* b = wt.table (f1, mip);
        const auto va = a[i] + fr * (a[i + 1] - a[i]);
        const auto vb = b[i] + fr * (b[i + 1] - b[i]);
        return va + ff * (vb - va);
    }

    // Stiff (rigidez): cascada de pasa todo de primer orden iguales en el lazo (Van Duyne y Smith 1994; Rauhala y Välimäki,
    // DAFx 2006), coeficiente stiffA y su retardo de fase en la nota (descontado del lazo). Tension: potencia del lazo integrada
    // (Välimäki, Tolonen y Karjalainen, ICASSP 1999), tensionDelta = acortamiento relativo del lazo
    static constexpr int stiffStages = 16;
    std::array<float, stiffStages> stiffX {}, stiffY {};
    float stiffA = 0.0f;
    double stiffTau = 0.0, stiffSolvedF = 0.0, stiffSolvedB = 0.0;
    bool stiffOn = false, tensionOn = false;
    double tensionGain = 0.0, tensionPole = 0.0, tensionState = 0.0, tensionDelta = 0.0, tensionPeak = 0.0;
    static constexpr int stringSize = 8192; // potencia de 2: 8192 muestras = 5,9 Hz a 48 kHz (más grave que cualquier nota MIDI útil)
    std::array<float, stringSize> stringBuffer {};
    int stringWrite = 0;
    float stringPrev = 0.0f, stringRho = 0.99f, stringS = 0.5f, stringHp = 0.0f, stringHpPrev = 0.0f, stringHpCoef = 0.997f;
    float stringLpA = 0.0f, stringLp = 0.0f, stringPickupPos = 0.0f; // Damping y pastilla
    double stringLpTau = 0.0;
    std::array<float, stringSize> pickupBuffer {};
    int pickupWrite = 0;
    bool stringPickupUsed = false;
    bool stringActive = false;
    // Excitación de la nota (índice de stringExcite menos 1: el 0 es None), armónico (1 = cuerda al aire), tecla pulsada (Bow, E-Bow) y Buzz
    static constexpr int excNoise = 0, excPick = 1, excBow = 2, excHammer = 3, excEbow = 4, excModal = 5;
    static constexpr int excReed = 6, excFlute = 7, excBrass = 8, excBanded = 9, excShaker = 10, excMallet = 11;
    static bool isGuideMode (int m) { return m >= excBow && m <= excEbow; }
    static bool isWindMode (int m) { return m >= excReed && m <= excBrass; }
    // Viento (renderWind): envolvente de soplo, estados de los filtros y parámetros por bloque
    enum WindStage { windIdle, windAttack, windDecay, windSustained, windRelease };
    WindStage windStage = windIdle;
    float windEnv = 0.0f, windTarget = 1.0f, windSustain = 1.0f, windAttackRate = 0.0f, windReleaseRate = 0.0f, windMaxP = 0.0f;
    float windRateScale = 1.0f, windOutGain = 1.0f;
    float windLastOut = 0.0f, windZ1 = 0.0f, windY1 = 0.0f, windY2 = 0.0f, windDcX = 0.0f, windDcY = 0.0f;
    float reedNoise = 0.2f, fluteNoise = 0.15f, fluteJetRatio = 0.32f, flutePole = 0.65f;
    float reedA1 = 0.0f, reedB0 = 0.0f, reedZeta = 0.25f, reedGamma = 0.4f, reedLpA = 0.0f;
    float reedB1 = 0.0f, reedXa1 = 0.0f, reedXa2 = 0.0f;           // caña, ecuación (19)
    double reedTauLoss = 0.0, reedTuneSamples = 0.0, fluteTuneSamples = 0.0;
    float brassRadA = 0.0f, brassRad1 = 0.0f, brassRad2 = 0.0f, windLevel = 1.0f, fluteTilt = 0.0f, fluteTiltA = 0.0f;
    double fluteTauLp = 0.0, windTauDc = 0.0;
    float brassA1 = 0.0f, brassA2 = 0.0f, brassLipGain = 0.03f, brassSlide = 1.0f;
    // Nivel de salida de cada instrumento de viento, como bowOutputGain: pico en A3 a velocidad 100 igual al de Pick (0,125,
    // medido con KoniBench): Reed 0,0062 sin ajuste (con windLevel x1,19), x20; Flute 0,088 (con la inclinación), x1,42; Brass 0,016 (con windLevel x1,22), x7,7
    static constexpr float reedOutputGain = 20.0f, fluteOutputGain = 1.42f, brassOutputGain = 7.7f;
    // Modal (renderModal): modos copiados de la receta al pulsar
    std::array<float, ModalRecipe::maxModes> modalRatio {}, modalTau {}, modalEnv {}, modalMul {};
    std::array<double, ModalRecipe::maxModes> modalPhase {};
    std::array<bool, ModalRecipe::maxModes> modalAudible {};
    int modalCount = 0, modalAge = 0, modalFade = 72;
    // Mallet (renderMallet): modos de la receta Modal como osciladores con fuerza (SDT) y la baqueta; en double (desplazamientos
    // de ~1e-6 y ω de ~1e4 rad/s)
    struct MalletMode
    {
        double p0 = 0.0, p1 = 0.0, v = 0.0;                          // posición actual y anterior, velocidad
        double b1 = 0.0, a1 = 0.0, a2 = 0.0, b0v = 0.0, b1v = 0.0;    // por bloque
        double ratio = 1.0, amp = 0.0, tau = 0.1, omega = 0.0;
    };
    std::array<MalletMode, ModalRecipe::maxModes> malletModes {};
    int malletCount = 0;
    double malletY = 0.0, malletV = 0.0, malletK = 0.0, malletMass = 0.1, malletMu = 0.3, malletScale = 0.0;
    float malletNorm = 1.0f;
    // Pico en A3 a velocidad 100 cerca de 0,125 (medido con KoniBench, Soft Key y mandos por defecto: 0,0891 sin ajuste). Con la
    // baqueta por defecto (1,7 ms) los agudos bajan: C6 -8,3 dB y C7 -17,5 dB respecto a A3 (el contacto dura más que su periodo)
    static constexpr double malletOutputGain = 1.4;
    // Banded (renderBanded): un modo por guía, cada una en su tramo de bandBuffer (16384 muestras: con el cuenco, 3,5 periodos
    // por nota con margen x2 para el bend, cabe hasta 13,7 Hz a 48 kHz; por debajo, el margen se reduce)
    static constexpr int bandSize = 16384;
    struct BandMode
    {
        int base = 0, size = 4, write = 0;
        float ratio = 1.0f, gain0 = 0.0f, excite = 1.0f;          // del preset
        float g = 0.0f, a1 = 0.0f, a2 = 0.0f, b0 = 0.0f;          // por bloque
        float x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f, last = 0.0f;
        double tau = 0.0;
        bool on = false;
    };
    std::array<float, bandSize> bandBuffer {};
    std::array<BandMode, bandMaxModes> bandModes {};
    int bandCount = 0, bandActive = 1, bandUsed = 0;
    bool bandBowing = false;
    float bandSlope = 5.5f;
    // Shaker (renderShaker): instrumento elegido y estado
    int shakerKind = 0;
    float shakeEnergy = 0.0f, shakeLevel = 0.0f, shakeSys = 0.999f, shakeSnd = 0.95f, shakeChance = 25.0f, shakeGain = 0.5f;
    float shakeEq1 = 0.0f, shakeEq2 = 0.0f;
    bool shakeFresh = false; // nota nueva: el bloque fija también las resonancias que varían
    std::array<float, 5> shakeHz {}, shakeR {}, shakeA1 {}, shakeY1 {}, shakeY2 {};
    // Nivel de salida, para que el pico en A3 a velocidad 100 se parezca al de Pick (0,125, medido con KoniBench). Banded, por
    // forma (Uniform, Tuned, Glass, Bowl): golpe sin ajuste 0,0039, 0,0094 (con la baqueta), 0,0051 y 0,0160; arco 0,063 (Uniform no se
    // midió: como Tuned), 0,063, 0,085 y 0,057. Shaker, por instrumento, media de C3, A3, C4 y C5 (los choques son al azar):
    // 0,0145, 0,0173, 0,0127, 0,0136, 0,0328 y 0,0075
    static constexpr float bandStrikeGains[4] = { 32.2f, 13.25f, 24.5f, 7.8f }, bandBowGains[4] = { 2.0f, 2.0f, 1.48f, 2.19f };
    static constexpr float shakerGains[6] = { 8.6f, 7.2f, 9.8f, 9.2f, 3.8f, 16.7f };
    float bandGain = 1.0f;
    int stringMode = excNoise, stringHarm = 1;
    bool stringGate = false;
    // Buzz: tramo del puente en diferencias finitas (renderPluckBuzz)
    static constexpr int buzzMax = 256;
    std::array<float, buzzMax + 2> buzzY {}, buzzYPrev {};
    int buzzJ = 2;
    float buzzDepth = 0.048f, buzzA = 0.0f, buzzBPrev = 0.0f;
    bool stringBuzzOn = false;
    static constexpr float buzzOutputGain = 2.1f; // medido: pico de Pick en C#3 0,129 sin Buzz y 0,060 con él
    // Guía de dos tramos (renderGuide): el tramo de la cejuela usa stringBuffer y el del puente, guideBuffer
    std::array<float, stringSize> guideBuffer {};
    int guideWrite = 0;
    float guideLp = 0.0f, guideB0 = 0.0f, guideP = 0.0f, guideBeta = 0.13f;
    double guideTau = 0.0;
    float bowVel = 0.0f, bowVelTarget = 0.0f, bowSlope = 3.0f, bowAttackCoef = 0.001f;
    float hammerK = 1.0e8f, hammerV = 0.0f, hammerY = 0.0f, hammerStringY = 0.0f;
    static constexpr float hammerMass = 0.001f;
    int hammerAway = 0;
    static constexpr int hammerAwayMax = 960; // 20 ms a 48 kHz (a otras frecuencias, el mismo número de muestras)
    float ebowGain = 1.25f;
    bool ebowSeed = false;
    // Nivel de salida de cada modo, para que a velocidad 100, Excite 50 % y A3 su pico se parezca al de Pick (0,125, medido con
    // KoniBench): Bow 0,091 sin ajuste, x1,4; Hammer 0,448, x0,28; E-Bow 0,144 (de 0,044 a 0,144 según la nota), x1
    static constexpr float bowOutputGain = 1.4f, hammerOutputGain = 0.28f, ebowOutputGain = 1.0f;

    const Params& params;
    const SampleSlot& sampleSlot;
    const SampleSlot& osc2SampleSlot;
    const SampleSlot& osc3SampleSlot;
    const ModalSlot& modalSlot;
    const WavetableSlot& wavetableSlot;
    const WavetableSlot& osc2WavetableSlot;
    const WavetableSlot& osc3WavetableSlot;
    double wtPhase = 0.0;
    float padTarget = 0.0f, padSmoothed = 0.0f; // pad de KEYS (semitonos)
    // Panel táctil: lo que suma el dedo que toca el canal de esta nota (Params::touchBend y touchGain)
    size_t touchIndex() const { return (size_t) juce::jlimit (0, 15, getPlayingChannel() - 1); }
    float touchBend() const { return params.touchBend[touchIndex()]; }
    float touchGain() const { return params.touchGain[touchIndex()]; }
    float touchGainSmoothed = 1.0f;
    float bendTarget = 0.0f, modTarget = 0.0f, bendSmoothed = 0.0f, modSmoothed = 0.0f, controlCoef = 1.0f;
    float cutoffKnob = 1000.0f, cutoffKnobTarget = 1000.0f; // Cutoff (Hz) suavizado por muestra y su valor del bloque
    float glideSemis = 0.0f, pitchEnvValue = 0.0f;
    bool pendingLegato = false;
    bool pendingRetrigger = false; // Mono/Legato: voz robada mientras sonaba; la nota nueva la redispara sin cortarla
    float levelTarget = 0.0f;      // nivel por velocity; tras un redisparo, 'level' lo alcanza en 5 ms (sin escalón)
    float polyPressure = 0.0f, channelPressure = 0.0f, pressureSmoothed = 0.0f;
    unsigned lfsr = 1u; // 15 bits, nunca 0 (estado bloqueado del LFSR)
    double lfsrPhase = 0.0;
    SampleReader sample, osc2Sample, osc3Sample; // fuente Sample, Osc 2 y Osc 3 en modo Sample
    // Complex con el ruido de modulador (complexModSource = Noise): valor de ruido de esta muestra, calculado antes del Complex;
    // noiseModReady: renderMonoSources lo usa también como salida de Noise (un solo valor por muestra, como sin modulador)
    float noiseMod = 0.0f;
    bool noiseModReady = false;
    VoiceLfo lfo1, lfo2;
    double frequency = 440.0;
    konisimd::UnisonLanes lanes {}; // fases, relaciones y ganancias del unísono (8 carriles; usa maxUnison = 7)
    ComplexParams complex;
    MixParams mix;
    double osc2Phase = 0.0, subPhase = 0.0, syncPhase = 0.0;
    std::array<float, 7> pink {};
    // Bloque Noise (prepareNoise / shapeNoise): Tone (1 polo), Band (SVF), envolvente propia, Crackle y ruta Post Filter
    double noiseFs = 48000.0;
    float noiseFsGain = 1.0f, noiseToneC = 0.0f, noiseToneGain = 1.0f, noiseToneZ = 0.0f;
    int noiseToneMode = 0; // 0 sin Tone, 1 pasa-bajos, 2 pasa-altos
    bool noiseBandOn = false;
    double noiseBandRatio = 1.0;
    float noiseBandK = 0.5f, noiseBandWhiteNum = 0.0f, noiseBandPinkGain = 0.0f, noiseBandIc1 = 0.0f, noiseBandIc2 = 0.0f;
    int noiseBandPow = -1; // exponente de f0 en la ganancia de Band: -1 blanco, +1 marrón, -2 azul
    float brownA = 0.997385f, brownK = 0.072266f, brownZ = 0.0f, bluePrev = 0.0f, violetPrev = 0.0f; // Brown, Blue y Violet (nextNoise)
    // Grey: ceros de la inversa de A (Hz) y sus 4 secciones (coeficientes por fs en prepareNoise)
    static constexpr std::array<double, 4> greyZeros { 20.6, 20.6, 107.7, 737.9 };
    std::array<float, 4> greyB0 {}, greyB1 {}, greyA1 {}, greyX1 {}, greyY1 {};
    float greyGain = 0.0f;
    double greyFs = 0.0;
    // Velvet: longitud de celda (muestras), lo que queda de la celda y muestras hasta su impulso
    float velvetTd = 24.0f, velvetRemain = 0.0f;
    int velvetHit = -1;
    float noiseEnv = 1.0f, noiseAttInc = 1.0f, noiseDecCoef = 1.0f;
    int noiseEnvStage = 1; // 0 ataque, 1 caída (o sostenido con Decay Off)
    bool noiseDecayOn = false, noiseEnvActive = false;
    float crackleEnv = 0.0f, crackleProb = 0.0f, crackleCoef = 0.0f;
    float noisePostSample = 0.0f; // Noise en Post Filter: su muestra, sumada tras el filtro
    float noteVelocity = 1.0f;
    Decimator decimator;
    std::array<DcState, 2> foldDc {};
    // Colas de corrección minBLEP (Dsp/MinBlep.h): Osc 1 a fs, Osc 1 en modo complejo a 2·fs (antes del diezmado), Osc 2 + sub
    MinBlep::Ring osc1Blep { MinBlep::table1x() }, complexBlep { MinBlep::table2x() }, monoBlep { MinBlep::table1x() };
    // Fold Per Voice: cola de cada carril de Osc 1 a 2·fs (dos por cola: canal izquierdo y derecho) y entrada anterior del 259
    std::array<MinBlep::Ring, konisimd::kLanes / 2> laneBlep { MinBlep::Ring { MinBlep::table2x() }, MinBlep::Ring { MinBlep::table2x() },
                                                               MinBlep::Ring { MinBlep::table2x() }, MinBlep::Ring { MinBlep::table2x() } };
    std::array<double, konisimd::kLanes> laneFoldLast {};
    std::array<double, 2> fold259Last {}; // entrada anterior del 259 sobre la suma (izquierda, derecha)
    std::array<float, 2> fold259Lp {};    // y su paso bajo de salida
    bool foldEach = false;
    MinBlep::Ring uniBlep { MinBlep::table1x() }; // saltos del unísono de Osc 2 / Osc 3 (estéreo)
    konisimd::UnisonLanes osc2Lanes {}, osc3Lanes {}; // carriles de su unísono (solo con 2+ copias)
    int numUnison2 = 1, numUnison3 = 1;
    bool ss1 = false, ss2 = false, ss3 = false; // Super Saw en Osc 1 / 2 / 3 (de este bloque, con sus siete carriles)
    SuperSaw::Hpf ssHpf1, ssHpf2, ssHpf3;
    int numUnison = 1;
    float level = 0.0f, keyOctaves = 0.0f;
    float vcaFeedFactor = 0.0f, vcaHpfX = 0.0f, vcaHpfY = 0.0f; // VCA Click: factor de la voz y paso alto del feedthrough
    // Unison Humanize (stepHumanize): estado de cada carril de Osc 1, 2 y 3 y sus relaciones base del bloque
    struct LaneHuman { double vibPhase = 0.0, vibRate = 6.0; float drift = 0.0f; juce::uint32 rng = 1u; };
    std::array<std::array<LaneHuman, konisimd::kLanes>, 3> laneHuman {};
    std::array<std::array<double, konisimd::kLanes>, 3> laneBaseRatio {};
    int humanCountdown = 0;
    float breath1 = 0.0f, breath2 = 0.0f, breath3 = 0.0f; // Breath de las tres capas de tabla (glottalBreath), por bloque
    juce::uint32 breathRng = 1u;
    VoiceSat::Channel satL, satR; // saturación por voz (estado ADAA y bloqueador de continua del modo Diode)
    double satGain = 0.0, satOut = 1.0;
    VoiceSat::Shape satShape;   // Bias, Tone, Mix y Output interpolados (los k de Tone se derivan de satTone)
    double satTone = 0.0;
    float satWet = 0.0f;
    float fbL = 0.0f, fbR = 0.0f;            // Feedback: toma
    std::array<float, 4> fbHpL {}, fbHpR {}; // sus dos paso altos (entrada y salida de cada etapa)
    float staticCents = 0.0f, cutoffSpread = 1.0f;
    // Ruido térmico del par de entrada del filtro, tras la etapa de Drive (no lo amplifica): uniforme ±2e-5, el del Minimoog
    // (Minimoog.h:548-550: 2e-5 en unidades de 2VT; un oscilador a tope llega a la escalera con 0,478 allí y 0,5 aquí:
    // -88 dB). Inaudible, pero sin él una escalera sin señal no autooscila nunca: con Reso al máximo y los osciladores en 0,
    // el filtro analógico real canta. LCG de Numerical Recipes, sembrado por nota (reproducible)
    juce::uint32 thermalState = 1u;
    float thermalNoise() noexcept
    {
        thermalState = thermalState * 1664525u + 1013904223u;
        return 2.0e-5f * ((float) (thermalState >> 8) * (2.0f / 16777216.0f) - 1.0f);
    }
    // Deriva (updateDrift): cents por unidad de Drift, valor actual y paso de la rampa
    static constexpr int driftHop = 128; // 2,7 ms a 48 kHz (la deriva corta hacia 10 Hz)
    KoniRandom::Pink voicePink, osc2Pink, osc3Pink;
    float tempco = 0.0f, osc2StaticCents = 0.0f, driftCents = 0.0f, osc2DriftCents = 0.0f, driftStep = 0.0f, osc2DriftStep = 0.0f;
    float osc3StaticCents = 0.0f, osc3DriftCents = 0.0f, osc3DriftStep = 0.0f;
    int driftCountdown = 0;

    // Deriva en cents por unidad de Drift en el instante t (s, de la línea de tiempo; Dsp/RandomClock.h):
    //  voz: 1/f propia, σ 3 ct, 10 bandas desde 0,05 Hz (la de 25,6 Hz corta hacia ~10 Hz: el ruido de valor de una banda f
    //    concentra su energía por debajo de ~f/2; medido en réplica, pendiente -1,2 de 0,02 a 1 Hz con 8 bandas y -2,9 por encima);
    //  común a todas las voces de la instancia (fuente y temperatura): 1/f, σ 2 ct, 0,005-0,64 Hz;
    //  error de escala térmico: tempco de la voz · octavas desde C4 · temperatura común (1/f, σ 1, 0,002-0,032 Hz);
    //  Osc 2 y Osc 3: 1/f propia de cada uno, σ 2 ct, mismas 10 bandas.
    // Con Drift al 20 % (por defecto): σ de la voz + común = √(0,6² + 0,4²) = 0,72 ct (antes: 0,8 ct de ruido blanco filtrado a 0,5 Hz)
    // offset: muestra del bloque actual (puede pasar del final: la parte común se extrapola con la misma recta)
    void updateDrift (int offset, float& voiceCents, float& osc2Cents, float& osc3Cents) const
    {
        const auto& clock = params.randomClock;
        const auto t = clock.seconds (offset);
        voiceCents = (float) (3.0 * voicePink.at (t) + 2.0 * clock.common (offset) + tempco * keyOctaves * clock.temperature (offset));
        osc2Cents = (float) (2.0 * osc2Pink.at (t));
        osc3Cents = (float) (2.0 * osc3Pink.at (t));
    }
    float voicePanL = 1.0f, voicePanR = 1.0f; // Voice Pan: ganancias equal-power (1, 1 = centro)
    // Matriz de modulación: ranuras del bloque y fuentes propias de la voz
    ModMatrix::Block matrix;
    std::array<float, ModMatrix::numDestinations> lastMtx {};
    std::array<float, ModMatrix::numSources> lastSrc {}; // valores de las fuentes en la última muestra (lámparas de la UI)
public:
    int cardIndex = 0; // voz física (Tolerances: Per Voice Card)
    // Mono, Legato y Unison de una nota: una línea monofónica (redisparo desde el nivel actual al robar la voz). Poly,
    // Paraphonic y Unison polifónico, no (el robo corta como en Poly)
    bool monoLike() const { const auto m = params.activeVoiceMode(); return m == 1 || m == 2 || m == 5 || (m == 3 && ! params.unisonPoly); }
    // Unison (Voice Mode): desafinación de esta voz (cents) y ganancia 1/√8 (las 8 voces desafinadas suman en potencia: el
    // nivel de una); fuera de Unison, 0 y 1 (los fija el procesador, VoiceManager::onStackVoice)
    float stackCents = 0.0f, stackGain = 1.0f;
    double voiceLastHz = 0.0; // última nota que tocó esta voz (Glide Mode Per Voice)
    // Paraphonic con filtro único: esta voz es la del bus (no toca notas propias; su mezcla es params.paraBus). setKeyNote:
    // la tecla que sigue el filtro (Key Track) y la fuente Key Track, la última pulsada; centerPan: el paneo ya va en el bus
    bool busInput = false;
    void setKeyNote (int note) { keyOctaves = (float) (note - 60) / 12.0f; }
    void centerPan() { voicePanL = voicePanR = 1.0f; panBase = 0.0f; }
private:
    bool paraClosing = false; // Paraphonic: tecla suelta con otras pulsadas, cerrando en 5 ms
    float paraGate = 1.0f;
    juce::int64 lastRenderEnd = 0;
    double lastDt = 0.0, lastDt2 = 0.0, lastSubRatio = 0.5;
    float wheelTarget = 0.0f, wheelSmoothed = 0.0f, mpeTimbre = 0.0f, timbreSmoothed = 0.0f, noteRandom = 0.0f, panBase = 0.0f;
    float memberBend = 0.0f, memberBendSmoothed = 0.0f; // MPE: bend del canal de la nota (-1..1) y en semitonos suavizado
    juce::Random rng;
    SynthEnvelope adsr, filterEnv; // lineal o analógica RC (Dsp/AnalogEnvelope.h)
    VoiceFilters::VoiceFilter filter, filterR; // ladder y demás modelos (Dsp/Filters.h); filterR solo con unísono en estéreo
    // Sobremuestreo del ladder (Balanced / High Quality) por canal: interpoladores y diezmadores de las dos etapas 2x y la
    // memoria de la ADAA; se vacían en cada note-on
    struct LadderOs
    {
        VoiceSat::Upsampler2x u1, u2;
        VoiceSat::Downsampler2x d1, d2;
        double ax = 0.0, af = 0.0;
        float xPrev = 0.0f;
    };
    LadderOs osL, osR;
};
