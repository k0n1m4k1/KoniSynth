// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación; usa las declaraciones previas de KoniSynth.cpp
// (JUCE, Params, KoniTuning, KoniRandom, simdActive). No es una cabecera independiente.
#pragma once

#include "DdspModel.h"
#include "DdspHarmony.h"

//==============================================================================
// Motor 18: DDSP Neural Network («Neural Differentiable DSP»). Cada nota es una instancia del modelo por capa del ensemble.
//
// Tiempo: el modelo trabaja a 50 tramas/s y las amplitudes se interpolan entre dos tramas. Al empezar la nota se calculan en el
// mismo callback la trama de ese instante y la de 20 ms después (envolvente, glide y vibrato son funciones del tiempo, así que
// la siguiente se conoce): sin anticipación, la nota suena en su muestra. Solo los controladores llegan con el paso de la
// trama (0-20 ms, más su interpolación). La altura de los osciladores se recalcula cada 16 muestras.
//
// Frecuencia de muestreo: se sintetiza a la del host. El banco de osciladores no cambia (armónicos hasta 22 050 Hz, lo
// entrenado, y nunca sobre Nyquist); el FIR del ruido (128 coeficientes a 44,1 kHz, centrado: 1,45 ms) se evalúa en los
// instantes del host desde sus 65 bandas, con ganancia raíz (44100 / fs) para conservar la densidad espectral del ruido.
struct DdspEngine
{
    static constexpr int kMaxInstances = 72;  // 64 (Max Inst) + las que se apagan al robar
    static constexpr int kBlock = konisimd::kDdspBlock;
    static constexpr float kFloor = -80.0f;   // suelo de la envolvente (dB)
    static constexpr float kModelFloor = -50.0f; // por debajo, el modelo casi no tiene datos: el resto lo pone la ganancia [E]

    std::atomic<bool> nativeMath { false };   // propiedad de la instancia (Math), no un parámetro
    // Cantante arrastrado en el panel (Auto Harmony): 0 = ninguno; si no, (parte + 1) << 8 | nota. El audio lo lee en cada bloque
    std::atomic<int> singRequest { 0 };

    // Lo que dibuja el panel. Lo escribe el hilo de audio sin cerrojos (cada valor por separado: puede mezclar dos tramas)
    struct Monitor
    {
        std::atomic<int> instances { 0 }, notes { 0 }, dropped { 0 };
        std::array<std::atomic<int>, 16> note {};              // nota (MIDI) + 1, con parte SATB en los bits 8-10 y registro en 12-14
        std::array<std::atomic<float>, Ddsp::kHarm> harm {};   // última trama de la última nota
        std::array<std::atomic<float>, Ddsp::kBands> noise {};
        std::array<std::atomic<float>, Ddsp::kStyle> style {};
        std::atomic<float> f0 { 0.0f }, db { -80.0f }, gain { -80.0f }, morph { 0.0f }, effort { 0.0f }, velocity { 100.0f }, expr { 1.0f }, touch { 0.0f }, peakL { 0.0f }, peakR { 0.0f };
        std::atomic<int> family { -1 }, reg { 0 };
        std::atomic<juce::uint32> frames { 0 };
        std::array<std::atomic<float>, 17> activity {};
        // Capas de la última nota: intérprete (posición en el registro, -1 = el Character) y desplazamientos sembrados
        struct Layer { std::atomic<float> pan { 0.0f }, detune { 0.0f }, delay { 0.0f }, color { 0.0f }, effort { 0.0f }, loud { 0.0f }; std::atomic<int> who { -1 }, whoB { -1 }; };
        std::array<Layer, 8> layer;
        std::atomic<int> layers { 0 };
    };
    Monitor monitor;

    // Para el panel, en un motor aparte: deja en monitor lo que sale de la red con una nota sostenida (12 tramas = 240 ms, el
    // estado de la GRU ya asentado). No produce audio
    void preview (const Params& params, const Ddsp::Bank* newBank, int key, float vel)
    {
        p = &params; bank = newBank;
        avx2 = simdActive(); native = nativeMath.load();
        readControls();
        reset();
        for (auto& i : inst) i.dec.styleOf = nullptr; // los modelos pueden haberse recargado en la misma dirección
        if (bank == nullptr) return;
        noteCounter = 0;
        startNote (key, 1, vel, false);
        auto& i = inst[0];
        if (! i.on) return;
        i.age = c.attack + c.decay + c.vibDelay;
        for (int k = 0; k < 12; ++k) { frame (i, 0.0); i.age += Ddsp::kFrameSeconds; }
        for (auto& v : inst) v.on = false;
    }
    int centreKey (const Ddsp::Family& f, int reg) const
    {
        const auto& r = f.regs[(size_t) juce::jlimit (0, (int) f.regs.size() - 1, reg)];
        return juce::jlimit (0, 127, juce::roundToInt (0.5f * (r.lo + r.hi)));
    }

    // Registro de cada parte: Voices salta Countertenor; los instrumentos van de agudo a grave
    static int partRegister (const Ddsp::Family& f, int part)
    {
        static constexpr int voices[] = { 0, 1, 3, 4 };
        return juce::jmin (f.index == 0 ? voices[part] : part, (int) f.regs.size() - 1);
    }

    // Pad X/Y: rango en semitonos (MIDI), redondeado a Do; al menos 3 octavas. Con Auto, el de toda la familia
    static std::pair<int, int> padRange (const Ddsp::Family& f, bool autoReg, int reg)
    {
        auto lo = 1000.0f, hi = -1000.0f;
        for (int r = 0; r < (int) f.regs.size(); ++r)
            if (autoReg || r == juce::jlimit (0, (int) f.regs.size() - 1, reg)) { lo = std::min (lo, f.regs[(size_t) r].lo); hi = std::max (hi, f.regs[(size_t) r].hi); }
        auto a = 12 * (int) std::floor (lo / 12.0f), b = 12 * (int) std::ceil (hi / 12.0f);
        if (b - a < 24) { a -= 12; b = a + 36; }
        return { a, b };
    }
    // Nivel del pad con la curva de volumen MIDI (40 log10 y: -12 dB a la mitad); suelo de -60 dB
    static double padDb (float y) { return y <= 0.0f ? -80.0 : std::max (-60.0, 40.0 * std::log10 ((double) std::min (y, 1.0f))); }

    void reseed (juce::int64 s) { seed = (juce::uint64) s; noteCounter = 0; time = 0.0; }

    void prepare (double rate)
    {
        fs = rate;
        // FIR de ruido a la frecuencia del host: tau = n 44100 / fs - 64 (en muestras del modelo) en [-64, 64)
        const auto ratio = Ddsp::kModelFs / fs;
        taps = (int) std::ceil (128.0 / ratio - 1.0e-9);
        cosines.assign ((size_t) (Ddsp::kBands * taps), 0.0f);
        const auto scale = std::sqrt (ratio) / 128.0;
        for (int k = 0; k < Ddsp::kBands; ++k)
        {
            if (k * Ddsp::kModelFs / 128.0 > 0.5 * fs) break; // (hosts por debajo de 44,1 kHz)
            for (int n = 0; n < taps; ++n)
            {
                const auto t = n * ratio;
                double s, co, sh, ch;
                Ddsp::Math::sinCos<false> (k * (t - 64.0) / 128.0, s, co);
                Ddsp::Math::sinCos<false> (t / 128.0, sh, ch);
                cosines[(size_t) (k * taps + n)] = (float) (scale * (k == 0 || k == Ddsp::kBands - 1 ? 1.0 : 2.0) * co * (0.5 - 0.5 * ch));
            }
        }
        frameLength = Ddsp::kFrameSeconds * fs;
        for (auto& i : inst) { i.irA.assign ((size_t) taps, 0.0f); i.irB.assign ((size_t) taps, 0.0f); i.noise.assign ((size_t) (taps + kBlock), 0.0f); }
        irNow.assign ((size_t) taps, 0.0f);
        reset();
    }

    void reset()
    {
        for (auto& i : inst) i.on = false;
        numHeld = 0;
        numCues = 0;
        harmonizer.reset(); singing = 0; padOn = false;
        pedal.fill (false); touch.fill (0.0f); polyTouch.fill (0.0f);
        cc2 = cc7 = cc11 = 1.0f;
        for (auto& n : monitor.note) n = 0;
        monitor.instances = 0; monitor.notes = 0;
        lastNote = -1.0;
    }

    void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const Params& params, const Ddsp::Bank* newBank)
    {
        p = &params;
        if (newBank != bank) // modelos recargados: ninguna instancia puede quedarse con el puntero antiguo
        {
            bank = newBank;
            for (auto& i : inst) { i.on = false; i.dec.styleOf = nullptr; }
            numHeld = 0;
            numCues = 0;
        }
        avx2 = simdActive();
        native = nativeMath.load();
        readControls();
        readLead();
        readSinger();
        readPad();
        const auto numSamples = buffer.getNumSamples();
        auto* left = buffer.getWritePointer (0);
        auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        int pos = 0;
        float peakL = 0.0f, peakR = 0.0f;
        const auto run = [&] (int until)
        {
            while (pos < until)
            {
                const auto n = std::min (kBlock, until - pos);
                float l[kBlock] = {}, r[kBlock] = {};
                if (padOn) // la mano, suavizada: 30 ms en altura y 20 ms en nivel
                {
                    padPitch += (padNote - padPitch) * (1.0 - Ddsp::Math::expP (-n / (0.030 * fs)));
                    padLevel += (padDb (p->ddspPadY->load()) - padLevel) * (1.0 - Ddsp::Math::expP (-n / (0.020 * fs)));
                }
                playCues (n / fs);
                for (auto& i : inst) if (i.on) renderInstance (i, l, r, n);
                for (int k = 0; k < n; ++k)
                {
                    peakL = std::max (peakL, std::abs (l[k])); peakR = std::max (peakR, std::abs (r[k]));
                    if (right != nullptr) { left[pos + k] += l[k]; right[pos + k] += r[k]; }
                    else left[pos + k] += 0.70710678f * (l[k] + r[k]);
                }
                pos += n; time += n / fs;
            }
        };
        for (const auto metadata : midi)
        {
            if (metadata.numBytes > 3) continue;
            run (juce::jlimit (0, numSamples, metadata.samplePosition));
            handle (metadata.getMessage());
        }
        run (numSamples);
        monitor.peakL = std::max (peakL, monitor.peakL.load() * 0.93f); monitor.peakR = std::max (peakR, monitor.peakR.load() * 0.93f);
        publish();
    }

private:
    struct Controls
    {
        int family = 0, reg = 0, regB = 1, guard = 1, from = 0, to = 3, modSrc = 0, techA = 0, techB = 2, exprSource = 1, polyMode = 0, voices = 8,
            priority = 0, octave = 0, ensMode = 0, cast = 1, size = 4, assign = 0, harmKey = 0, maxInst = 32, harmonics = 80;
        bool autoReg = false, lfoGlobal = false, glideLegato = true, slurRestart = false, ens = false, harmMinor = false;
        float character = 1, blend = 0, morph = 0, depth = 0, rate = 0.3f, slew = 0.04f, keyTrack = 0, techBlend = 0, effort = 0, velEffort = 0, onset = 0,
              onsetTime = 0.12f, release = 0, atEffort = 0, glide = 0.05f, scoop = 0, scoopTime = 0.08f, drift = 3, fall = 0, fallTime = 0.2f, overshoot = 0,
              jitter = 0, vibRate = 5.5f, vibDepth = 30, vibDelay = 0.35f, vibFade = 0.4f, vibRateVar = 0, vibLoud = 0, wheelVib = 0, atVib = 0, attack = 0.06f,
              decay = 0.3f, sustain = -3, rel = 0.25f, level = -15, velLoud = 18, exprDepth = 24, follow = 1, exprEffort = 0, noise = 0, bright = 0,
              formant = 0, out = 0, detune = 8, timing = 0.02f, width = 0.7f, vibSpread = 0.3f, colorSpread = 0, effortSpread = 0, loudSpread = 0;
        std::array<int, 4> partFam {};
        std::array<float, 4> partLevel {};
        float followDelay = 0.0f; // s que tardan en seguir a la voz que guía las demás (Auto Harmony)
        bool lowerOnly = false;   // solo siguen las partes por debajo de la que guía
        int lead = 0;             // la parte que llevan las teclas y el pad
    } c;

    struct Instance
    {
        bool on = false, held = false, released = false, fast = false;
        int key = 60, channel = 1, layer = 0, part = -1, reg = 0;
        bool ownReg = false;             // registro fijado al empezar (Auto o SATB): no sigue al mando
        const Ddsp::Family* fam = nullptr;
        juce::uint64 serial = 0, seed = 0;
        double age = 0.0, offAge = 0.0, start = 0.0; // s desde el inicio, desde la suelta, y espera de la capa (Timing)
        double vel = 1.0, envFrom = 0.0, envAtOff = 0.0;
        // Altura
        double noteFrom = 60.0, noteTo = 60.0, glideAge = 0.0, vibPhase = 0.0, vibVar = 0.0, phase = 0.0, inc = 0.0, jitLp = 0.0, jitHold = 0.0;
        bool gliding = false;
        KoniRandom::Pink drift;
        // Capa
        double detune = 0.0, vibScale = 1.0, color = 0.0, effort = 0.0, loud = 0.0, lfoPhase = 0.0, noteRandom = 0.0;
        double gainL = 0.70710678, gainR = 0.70710678;
        int whoA = -1, whoB = -1;        // intérpretes (filas de emb); -1: el Character
        // Estilo suavizado
        std::array<float, Ddsp::kSlots> colour {}, tech {};
        bool styleReady = false;
        // Tramas
        Ddsp::Decoder dec;
        double pos = 0.0;                // muestras desde la trama A
        int count = 0, nextCount = 0;    // armónicos activos en las tramas A y B
        int quiet = 0;                   // tramas seguidas en el suelo
        double ramp = 0.0;               // rampa de entrada (s) con Attack por debajo de una trama
        std::array<double, Ddsp::kHarm> a {}, b {}, d {};
        std::vector<float> irA, irB, noise; // noise: historial + bloque
        juce::uint32 rng = 1;
    };

    // Tecla pulsada (o con el pedal), para Mono / Legato y para el reparto SATB
    struct Held { int key, channel; float vel; bool down; juce::uint64 order; };

    double fs = 44100.0, frameLength = 882.0, time = 0.0, lastNote = -1.0;
    // Pad X/Y: nota propia, en el canal 0 (ninguna tecla la suelta)
    double padNote = 60.0, padPitch = 60.0, padLevel = 0.0; // altura pedida y suavizada (MIDI), nivel suavizado (dB)
    bool padOn = false;
    int taps = 128, numHeld = 0, singing = 0;
    DdspHarmony harmonizer;

    // Auto Harmony: lo que canta una parte. Con Follow, las que no guían lo guardan aquí hasta que les toca
    struct Cue
    {
        double wait = 0.0; // s que faltan
        int part = 0, key = 60, channel = 1;
        float velocity = 100.0f;
        bool attack = false, release = false;
    };
    std::array<Cue, 128> cues; // en orden de entrada
    int numCues = 0;
    int leader = 0; // la parte que guía

    bool avx2 = false, native = false;
    juce::uint64 seed = 1, noteCounter = 0, serials = 0;
    const Params* p = nullptr;
    const Ddsp::Bank* bank = nullptr;
    std::array<Instance, kMaxInstances> inst;
    std::array<Held, 128> held {};
    std::array<bool, 17> pedal {};
    std::array<float, 17> touch {};
    std::array<float, 128> polyTouch {};
    float cc2 = 1.0f, cc7 = 1.0f, cc11 = 1.0f; // sin recibir ninguno, a fondo
    std::vector<float> cosines, irNow;

    void readControls()
    {
        const auto i = [] (std::atomic<float>* v) { return juce::roundToInt (v->load()); };
        const auto on = [] (std::atomic<float>* v) { return v->load() > 0.5f; };
        const auto s = [] (std::atomic<float>* v) { return 0.001f * v->load(); };
        const auto& q = *p;
        const auto harmonyBefore = harmony(); // antes de leer Ensemble, su modo y Assign: los tres la apagan
        c.family = i (q.ddspFamily); c.reg = i (q.ddspRegister); c.regB = i (q.ddspRegisterB); c.character = q.ddspCharacter->load();
        c.autoReg = on (q.ddspAutoReg); c.blend = q.ddspRegBlend->load(); c.guard = i (q.ddspRangeGuard);
        c.from = i (q.ddspColorFrom); c.to = i (q.ddspColorTo); c.morph = q.ddspColorMorph->load(); c.modSrc = i (q.ddspColorModSrc);
        c.depth = q.ddspColorModDepth->load(); c.rate = q.ddspColorModRate->load(); c.lfoGlobal = on (q.ddspColorLfoMode);
        c.slew = s (q.ddspColorSlew); c.keyTrack = q.ddspColorKeyTrack->load();
        c.techA = i (q.ddspTechA); c.techB = i (q.ddspTechB); c.techBlend = q.ddspTechBlend->load(); c.effort = q.ddspEffort->load();
        c.velEffort = 100.0f * q.ddspVelEffort->load(); c.onset = q.ddspOnsetTech->load(); c.onsetTime = s (q.ddspOnsetTime);
        c.release = q.ddspReleaseTech->load(); c.atEffort = 100.0f * q.ddspAtEffort->load();
        c.glideLegato = on (q.ddspGlideMode); c.glide = s (q.ddspGlide); c.scoop = q.ddspScoop->load(); c.scoopTime = s (q.ddspScoopTime);
        c.drift = q.ddspDrift->load(); c.fall = q.ddspFall->load(); c.fallTime = s (q.ddspFallTime); c.overshoot = q.ddspOvershoot->load();
        c.jitter = q.ddspJitter->load(); c.vibRate = q.ddspVibRate->load(); c.vibDepth = q.ddspVibDepth->load(); c.vibDelay = s (q.ddspVibDelay);
        c.vibFade = s (q.ddspVibFade); c.vibRateVar = q.ddspVibRateVar->load(); c.vibLoud = q.ddspVibLoud->load();
        c.wheelVib = q.ddspWheelVib->load(); c.atVib = q.ddspAtVib->load();
        c.exprSource = i (q.ddspExprSource); c.attack = s (q.ddspAttack); c.decay = s (q.ddspDecay); c.sustain = q.ddspSustain->load();
        c.rel = s (q.ddspRelease); c.level = q.ddspLevel->load(); c.velLoud = q.ddspVelLoud->load(); c.exprDepth = q.ddspExprDepth->load();
        c.follow = q.ddspTimbreFollow->load(); c.exprEffort = 100.0f * q.ddspExprEffort->load();
        c.noise = q.ddspNoise->load(); c.bright = q.ddspBright->load(); c.formant = q.ddspFormant->load(); c.harmonics = i (q.ddspHarmonics);
        c.out = q.ddspOutLevel->load();
        c.voices = i (q.ddspVoices); c.priority = i (q.ddspPriority); c.slurRestart = on (q.ddspSlur); c.octave = i (q.ddspOctave);
        c.ens = on (q.ddspEnsOn); c.ensMode = i (q.ddspEnsMode); c.cast = i (q.ddspEnsCast); c.size = i (q.ddspEnsSize);
        c.detune = q.ddspEnsDetune->load(); c.timing = s (q.ddspEnsTiming); c.width = q.ddspEnsWidth->load(); c.vibSpread = q.ddspEnsVibSpread->load();
        c.harmKey = i (q.ddspHarmKey); c.harmMinor = on (q.ddspHarmScale);
        c.followDelay = s (q.ddspFollow); c.lowerOnly = on (q.ddspFollowers);
        c.assign = i (q.ddspSatbAssign); c.colorSpread = q.ddspEnsColorSpread->load(); c.effortSpread = q.ddspEnsEffortSpread->load();
        c.loudSpread = q.ddspEnsLoudSpread->load(); c.maxInst = i (q.ddspMaxInstances);
        c.partFam = { i (q.ddspPartFamS), i (q.ddspPartFamA), i (q.ddspPartFamT), i (q.ddspPartFamB) };
        c.partLevel = { q.ddspPartLevelS->load(), q.ddspPartLevelA->load(), q.ddspPartLevelT->load(), q.ddspPartLevelB->load() };
        // Cambiar de modo con notas sonando: se sueltan (si no, las de Poly quedarían colgadas en Mono)
        if (const auto mode = i (q.ddspPolyMode); mode != c.polyMode || harmony() != harmonyBefore)
        {
            c.polyMode = mode;
            for (auto& v : inst) if (v.on) release (v);
            numHeld = 0; singing = 0;
            numCues = 0;
            harmonizer.reset();
        }
    }

    //==========================================================================
    // MIDI
    void handle (const juce::MidiMessage& m)
    {
        const auto ch = juce::jlimit (1, 16, m.getChannel());
        if (m.isNoteOn()) noteOn (m.getNoteNumber(), ch, (float) m.getVelocity());
        else if (m.isNoteOff()) noteOff (m.getNoteNumber(), ch);
        else if (m.isAllSoundOff()) { for (auto& i : inst) i.on = false; numHeld = 0; numCues = 0; }
        else if (m.isAllNotesOff()) { for (auto& i : inst) if (i.on) release (i); numHeld = 0; numCues = 0; }
        else if (m.isResetAllControllers()) { cc2 = cc7 = cc11 = 1.0f; touch.fill (0.0f); polyTouch.fill (0.0f); setPedal (ch, false); }
        else if (m.isChannelPressure()) touch[(size_t) ch] = (float) m.getChannelPressureValue() / 127.0f;
        else if (m.isAftertouch()) polyTouch[(size_t) m.getNoteNumber()] = (float) m.getAfterTouchValue() / 127.0f;
        else if (m.isController())
        {
            const auto v = (float) m.getControllerValue() / 127.0f;
            switch (m.getControllerNumber())
            {
                case 2:  cc2 = v; break;
                case 7:  cc7 = v; break;
                case 11: cc11 = v; break;
                case 64: setPedal (ch, v >= 0.5f); break;
                default: break;
            }
        }
    }

    bool ensembleLayers() const { return c.ens && c.ensMode != 1; }
    bool satb() const { return c.ens && c.ensMode >= 1; }
    bool harmony() const { return satb() && c.assign == 2; }

    // Auto Harmony: una voz guía, al instante, y las demás la siguen tras Follow. Con Lower Voices, solo las de debajo:
    // la soprano lleva a tres, el tenor al bajo y el bajo canta solo; las de encima se quedan como estaban
    void sing (int lead, int note, int ch, float vel, bool attack)
    {
        const auto shift = 12 * c.octave;
        const auto notes = harmonizer.solve (lead, note + shift, c.harmKey, c.harmMinor);
        leader = lead;
        for (int part = c.lowerOnly ? lead : 0; part < 4; ++part)
        {
            Cue cue;
            cue.part = part;
            cue.key = notes[(size_t) part] - shift;
            cue.channel = ch;
            cue.velocity = vel;
            cue.attack = attack;
            sendCue (cue);
        }
    }
    void stopSinging (int parts = 4) // de la soprano hacia abajo
    {
        for (int part = 0; part < parts; ++part)
        {
            Cue cue;
            cue.part = part;
            cue.release = true;
            sendCue (cue);
        }
    }

    void sendCue (Cue cue)
    {
        if (cue.part == leader || c.followDelay <= 0.0f)
        {
            dropCues (cue.part); // lo que tuviera pendiente de cuando seguía a otra
            perform (cue);
            return;
        }
        if (numCues == (int) cues.size()) performFirstCue();
        const auto lastWait = numCues > 0 ? cues[(size_t) (numCues - 1)].wait : 0.0;
        cue.wait = std::max ((double) c.followDelay, lastWait); // al bajar Follow, nadie adelanta a una nota anterior
        cues[(size_t) numCues++] = cue;
    }
    void dropCues (int part)
    {
        const auto end = std::remove_if (cues.begin(), cues.begin() + numCues, [part] (const Cue& cue) { return cue.part == part; });
        numCues = (int) (end - cues.begin());
    }
    void performFirstCue()
    {
        const auto first = cues.front();
        std::move (cues.begin() + 1, cues.begin() + numCues, cues.begin());
        --numCues;
        perform (first);
    }
    void playCues (double seconds)
    {
        for (int k = 0; k < numCues; ++k) cues[(size_t) k].wait -= seconds;
        while (numCues > 0 && cues.front().wait <= 0.0) performFirstCue();
    }

    // La parte que ya canta va a su nota nueva (Glide) o se suelta; la que está callada, entra
    void perform (const Cue& cue)
    {
        bool sounding = false;
        for (auto& i : inst)
        {
            if (! i.on || ! i.held || i.part != cue.part) continue;
            sounding = true;
            if (cue.release) release (i);
            else moveTo (i, cue);
        }
        if (! sounding && ! cue.release) startNote (cue.key, cue.channel, cue.velocity, false, cue.part);
    }
    void moveTo (Instance& i, const Cue& cue)
    {
        i.key = cue.key;
        i.channel = cue.channel;
        glideTo (i, target (i));
        if (! cue.attack) return;
        i.envFrom = envelopeAmp (i, i.age); // desde donde esté: sin escalón
        i.age = 0.0;
        i.vel = cue.velocity;
        i.vibPhase = 0.0;
    }

    // La tecla que manda (Priority) la canta la parte de Lead, una nota cada vez
    void singHeld (bool attack)
    {
        const auto h = held[(size_t) leadingKey()];
        sing (c.lead, h.key, h.channel, h.vel, attack && c.polyMode != 2);
    }
    // Al soltar lo que guiaba: vuelve la tecla que siga pulsada y, si no hay ninguna, el coro calla
    void restoreHeld()
    {
        if (numHeld == 0)
        {
            stopSinging();
            return;
        }
        if (c.lowerOnly) stopSinging (c.lead); // las de encima de Lead solo sonaban por lo que se ha soltado
        singHeld (false);
    }
    void singPad (bool attack)
    {
        const auto key = juce::jlimit (0, 127, juce::roundToInt (padNote) - 12 * c.octave);
        sing (c.lead, DdspHarmony::snap (key, c.harmKey, c.harmMinor), 0, 127.0f, attack);
    }
    // Al cambiar Lead con algo sonando, la parte nueva toma la nota de la tecla o del pad
    void readLead()
    {
        const auto wanted = juce::jlimit (0, 3, juce::roundToInt (p->ddspLead->load()));
        if (wanted == c.lead) return;
        c.lead = wanted;
        if (! harmony() || bank == nullptr || singing != 0) return;
        if (! padOn && numHeld == 0) return;
        if (c.lowerOnly) stopSinging (c.lead);
        if (padOn) singPad (false);
        else singHeld (false);
    }
    // La parte que lleva el pad: la de Lead con Auto Harmony; si no, la S. Sin SATB, ninguna
    int padPart() const { return harmony() ? c.lead : satb() ? 0 : -1; }

    void readPad()
    {
        const auto y = p->ddspPadY->load();
        const auto* f = bank != nullptr ? partFamily (padPart()) : nullptr; // sin modelos cargados, callado
        if (y <= 0.0f || f == nullptr)
        {
            if (! padOn) return;
            padOn = false; // el nivel se queda donde estaba: la suelta la hace Release
            if (harmony()) restoreHeld();
            else for (auto& i : inst) if (i.on && i.channel == 0) release (i);
            return;
        }
        const auto range = padRange (*f, c.autoReg || satb(), c.reg);
        auto note = range.first + (double) p->ddspPadX->load() * (range.second - range.first);
        if (p->ddspPadSnap->load() > 0.5f) note = std::round (note);
        const auto key = juce::jlimit (0, 127, juce::roundToInt (note) - 12 * c.octave), before = juce::roundToInt (padNote) - 12 * c.octave;
        padNote = note;
        const auto start = ! padOn;
        if (start) { padOn = true; padPitch = note; padLevel = padDb (y); }
        if (harmony())
        {
            if (start || key != before) singPad (start);
        }
        else if (start) startNote (key, 0, 127.0f, false);
        else for (auto& i : inst) if (i.on && i.held && i.channel == 0) i.key = key;
    }
    bool onPad (const Instance& i) const { return i.channel == 0 && ! harmony(); }

    void readSinger()
    {
        const auto now = singRequest.load();
        if (now == singing) return;
        if (harmony() && bank != nullptr)
        {
            const auto part = juce::jlimit (0, 3, (now >> 8) - 1);
            // De un cantante a otro sin soltar: con Lower Voices, los de encima del segundo callan
            if (c.lowerOnly && now != 0 && singing != 0 && part != leader && numHeld == 0) stopSinging (part);
            if (now != 0) sing (part, DdspHarmony::snap ((now & 127) - 12 * c.octave, c.harmKey, c.harmMinor), 1, 100.0f, false);
            else restoreHeld();
        }
        singing = now;
    }

    void removeHeld (int index)
    {
        for (int k = index + 1; k < numHeld; ++k) held[(size_t) (k - 1)] = held[(size_t) k];
        --numHeld;
    }
    int findHeld (int key, int ch) const
    {
        for (int k = 0; k < numHeld; ++k) if (held[(size_t) k].key == key && held[(size_t) k].channel == ch) return k;
        return -1;
    }

    void noteOn (int key, int ch, float vel)
    {
        if (bank == nullptr) return;
        polyTouch[(size_t) key] = 0.0f;
        if (const auto k = findHeld (key, ch); k >= 0) removeHeld (k);
        const auto overlap = numHeld > 0;
        if (numHeld == (int) held.size()) removeHeld (0);
        held[(size_t) numHeld++] = { key, ch, vel, true, ++serials };
        monitor.velocity = vel;
        if (harmony()) { if (singing == 0) singHeld (true); }
        else if (c.polyMode == 0)
        {
            // La misma tecla otra vez (con el pedal o en su caída): la anterior se apaga deprisa
            for (auto& i : inst) if (i.on && ! i.fast && i.key == key && i.channel == ch) fadeOut (i);
            startNote (key, ch, vel, lastNote >= 0.0 && (! c.glideLegato || overlap));
            if (satb()) reassignParts();
        }
        else playMono (overlap, true);
    }

    void noteOff (int key, int ch)
    {
        const auto k = findHeld (key, ch);
        if (k < 0) return;
        if (pedal[(size_t) ch]) { held[(size_t) k].down = false; return; }
        removeHeld (k);
        letGo (key, ch);
    }

    void letGo (int key, int ch)
    {
        if (harmony())
        {
            if (singing != 0) return; // manda el cantante arrastrado
            restoreHeld();
        }
        else if (c.polyMode == 0)
        {
            for (auto& i : inst) if (i.on && i.held && i.key == key && i.channel == ch) release (i);
        }
        else if (numHeld > 0) playMono (true, false);
        else for (auto& i : inst) if (i.on && i.channel != 0) release (i);
    }

    void setPedal (int ch, bool down)
    {
        pedal[(size_t) ch] = down;
        if (down) return;
        for (int k = numHeld - 1; k >= 0; --k)
            if (const auto h = held[(size_t) k]; h.channel == ch && ! h.down) { removeHeld (k); letGo (h.key, h.channel); }
    }

    int leadingKey() const // la tecla pulsada que manda, según Priority
    {
        int best = 0;
        for (int k = 1; k < numHeld; ++k)
        {
            const auto& a = held[(size_t) k]; const auto& b = held[(size_t) best];
            if (c.priority == 0 ? a.order > b.order : c.priority == 1 ? a.key < b.key : a.key > b.key) best = k;
        }
        return best;
    }

    // Mono y Legato: la nota que manda según Priority; se vuelve a la anterior al soltar
    void playMono (bool overlap, bool attack)
    {
        const auto h = held[(size_t) leadingKey()];
        bool sounding = false, same = true;
        for (auto& i : inst) if (i.on && i.held && i.channel != 0) { sounding = true; same = same && i.key == h.key && i.channel == h.channel; }
        if (sounding && overlap)
        {
            if (same) return; // la prioridad deja la que ya sonaba
            const auto restart = attack && c.polyMode == 1;
            for (auto& i : inst)
                if (i.on && i.held && i.channel != 0)
                {
                    i.key = h.key; i.channel = h.channel;
                    glideTo (i, target (i));
                    if (restart || (c.polyMode == 2 && c.slurRestart))
                    {
                        i.envFrom = envelopeAmp (i, i.age); // desde donde esté: sin escalón
                        i.age = 0.0; i.vel = h.vel; i.vibPhase = 0.0;
                        if (c.polyMode == 2) i.dec.reset();
                    }
                }
            lastNote = h.key;
            return;
        }
        for (auto& i : inst) if (i.on && ! i.fast && i.channel != 0) fadeOut (i);
        startNote (h.key, h.channel, h.vel, lastNote >= 0.0 && (! c.glideLegato || overlap));
    }

    //==========================================================================
    // Notas e instancias
    static double unit (juce::uint64 a, juce::uint64 b) { return KoniRandom::unit (KoniRandom::key (a, b)); } // [-1, 1)

    const Ddsp::Family* partFamily (int part) const
    {
        const auto f = part >= 0 ? c.partFam[(size_t) part] : 0;
        return bank->get (f == 0 ? c.family : f - 1);
    }

    // Parte de una nota: Top Down por su lugar entre las que suenan (aguda S, grave B, internas A y T); By Range, el registro
    // de centro más próximo
    int partFor (int key) const
    {
        const auto note = key + 12 * c.octave;
        if (c.assign == 1)
        {
            int best = 0; auto dist = 1.0e9f;
            for (int k = 0; k < 4; ++k)
                if (const auto* f = partFamily (k))
                {
                    const auto& r = f->regs[(size_t) partRegister (*f, k)];
                    if (const auto d = std::abs ((float) note - 0.5f * (r.lo + r.hi)); d <= dist) { dist = d; best = k; }
                }
            return best;
        }
        int above = 0, below = 0;
        for (int k = 0; k < numHeld; ++k)
        {
            above += held[(size_t) k].key > key ? 1 : 0;
            below += held[(size_t) k].key < key ? 1 : 0;
        }
        return above == 0 ? 0 : below == 0 ? 3 : juce::jmin (above, 2);
    }

    // Las notas de un acorde llegan de una en una: durante 50 ms, la que ya sonaba cambia de parte si la nueva la desplaza
    void reassignParts()
    {
        for (auto& i : inst)
            if (i.on && i.held && i.age < 0.05)
                if (const auto part = partFor (i.key); part != i.part)
                    if (const auto* f = partFamily (part))
                    {
                        i.part = part; i.fam = f; i.reg = partRegister (*f, part);
                        castLayer (i);
                        i.styleReady = false; i.dec.reset(); i.count = 0;
                        glideTo (i, target (i), true);
                        firstFrames (i);
                    }
    }

    void startNote (int key, int ch, float vel, bool glide, int givenPart = -1)
    {
        const auto part = givenPart >= 0 ? givenPart : satb() ? partFor (key) : -1;
        const auto* f = partFamily (part);
        if (f == nullptr) return; // la familia no está en los modelos cargados: silencio
        const auto layers = ensembleLayers() ? c.size : 1;

        // Voces: por encima del límite se roba la soltada más antigua y, si no hay, la más antigua
        const auto limit = harmony() ? std::max (4, c.voices)                          // las cuatro partes, también en Mono y Legato
                         : c.polyMode == 0 ? c.voices : padOn && ch != 0 ? 2 : 1;      // (el pad suena aparte de la tecla)
        for (int guard = 0; guard < 16 && countNotes() >= limit; ++guard) stealNote();
        // Tope de instancias: primero pierden capas las notas más antiguas (cada una conserva la 0)
        int room = c.maxInst - countInstances(), dropped = 0;
        while (room < layers)
        {
            Instance* victim = nullptr;
            for (auto& i : inst)
                if (i.on && ! i.fast && i.layer > 0 && (victim == nullptr || i.serial < victim->serial || (i.serial == victim->serial && i.layer > victim->layer))) victim = &i;
            if (victim == nullptr) break;
            fadeOut (*victim); ++room; ++dropped;
        }
        if (room < 1) { stealNote(); room = c.maxInst - countInstances(); }
        const auto n = juce::jlimit (1, layers, juce::jmax (1, room));
        monitor.dropped = dropped + layers - n;

        const auto serial = ++serials;
        const auto noteSeed = KoniRandom::key (seed, noteCounter++, (juce::uint64) key);
        for (int layer = 0; layer < n; ++layer)
        {
            Instance* slot = nullptr;
            for (auto& i : inst) if (! i.on) { slot = &i; break; }
            if (slot == nullptr) // todas ocupadas: la que se está apagando y lleva más tiempo
                for (auto& i : inst) if (i.fast && (slot == nullptr || i.serial < slot->serial)) slot = &i;
            if (slot == nullptr) return;
            auto& i = *slot;
            i.on = i.held = true; i.released = i.fast = false;
            i.key = key; i.channel = ch; i.layer = layer; i.part = part; i.fam = f; i.serial = serial;
            i.seed = KoniRandom::key (noteSeed, (juce::uint64) layer);
            i.ownReg = part >= 0 || c.autoReg;
            i.reg = part >= 0 ? partRegister (*f, part) : c.autoReg ? f->autoRegister (key + 12 * c.octave) : juce::jmin (c.reg, (int) f->regs.size() - 1);
            i.age = i.offAge = i.envFrom = 0.0; i.vel = vel;
            i.phase = 0.0; i.jitLp = i.jitHold = 0.0; i.vibVar = 0.0;
            i.drift.init (KoniRandom::key (i.seed, 77u), 0.2, 5);
            std::fill (i.noise.begin(), i.noise.end(), 0.0f);
            i.rng = (juce::uint32) (KoniRandom::key (i.seed, 5u) >> 32) | 1u;
            i.dec.reset(); i.styleReady = false; i.count = 0; i.quiet = 0;
            i.lfoPhase = c.lfoGlobal ? 0.0 : 0.5 + 0.5 * unit (i.seed, 10u);
            i.noteRandom = 0.5 + 0.5 * unit (noteSeed, 11u);
            // Desplazamientos de la capa, sembrados por proyecto
            const auto ens = ensembleLayers() && layers > 1;
            i.detune = ens ? c.detune * unit (i.seed, 3u) : 0.0;
            i.start = ens && layer > 0 ? c.timing * (0.5 + 0.5 * unit (i.seed, 4u)) : 0.0; // la primera capa, sin retraso
            i.vibScale = ens ? 1.0 + 0.2 * c.vibSpread * unit (i.seed, 5u) : 1.0;
            i.vibPhase = ens ? c.vibSpread * (0.5 + 0.5 * unit (i.seed, 6u)) : 0.0;
            i.color = ens ? 0.25 * c.colorSpread * unit (i.seed, 7u) : 0.0;
            i.effort = ens ? 50.0 * c.effortSpread * unit (i.seed, 8u) : 0.0;
            i.loud = ens ? c.loudSpread * unit (i.seed, 9u) : 0.0;
            castLayer (i);
            auto pan = ens ? (-1.0 + 2.0 * layer / (layers - 1)) * c.width : 0.0;
            if (part >= 0) pan = juce::jlimit (-1.0, 1.0, (ens ? 0.4 * pan : 0.0) + (-0.6 + 0.4 * part) * c.width); // S a la izquierda, B a la derecha
            double s, co;
            Ddsp::Math::sinCos<false> ((pan + 1.0) / 8.0, s, co); // potencia constante
            const auto norm = 1.0 / std::sqrt ((double) layers);   // capas incoherentes: la potencia no crece con Size
            i.gainL = co * norm; i.gainR = s * norm;
            if (layer < 8)
            {
                auto& m = monitor.layer[(size_t) layer];
                const auto& who = f->regs[(size_t) i.reg].performers;
                const auto place = [&who] (int row) { const auto it = std::find (who.begin(), who.end(), row); return row < 0 || it == who.end() ? -1 : (int) (it - who.begin()); };
                m.pan = (float) pan; m.detune = (float) i.detune; m.delay = (float) (1000.0 * i.start); m.color = (float) i.color;
                m.effort = (float) i.effort; m.loud = (float) i.loud; m.who = place (i.whoA); m.whoB = place (i.whoB);
                monitor.layers = layer + 1;
            }
            const auto to = target (i);
            i.noteFrom = i.noteTo = to; i.gliding = false;
            if (glide && c.glide > 0.0005f) { i.noteFrom = to + (lastNote - key); i.gliding = std::abs (lastNote - key) > 0.01; i.glideAge = 0.0; }
            if (i.start <= 0.0) firstFrames (i);
        }
        lastNote = key;
    }

    // Quién toca la capa (Cast): intérpretes anónimos del registro
    void castLayer (Instance& i) const
    {
        i.whoA = i.whoB = -1;
        if (! ensembleLayers() || c.cast == 0) return;
        const auto& who = i.fam->regs[(size_t) i.reg].performers;
        const auto n = (int) who.size();
        const auto pick = [&] (juce::uint64 k) { return juce::jlimit (0, n - 1, (int) ((0.5 + 0.5 * unit (i.seed, k)) * n)); };
        if (c.cast == 1) i.whoA = who[(size_t) (((juce::uint64) i.layer + noteCounter + KoniRandom::key (seed, 9u) % 64u) % (juce::uint64) n)];
        else i.whoA = who[(size_t) pick (1u)];
        if (c.cast == 3) i.whoB = who[(size_t) pick (2u)];
    }

    int countNotes() const
    {
        std::array<juce::uint64, kMaxInstances> seen; int n = 0;
        for (auto& i : inst)
            if (i.on && ! i.fast && std::find (seen.begin(), seen.begin() + n, i.serial) == seen.begin() + n) seen[(size_t) n++] = i.serial;
        return n;
    }
    int countInstances() const { int n = 0; for (auto& i : inst) n += i.on && ! i.fast ? 1 : 0; return n; }

    void stealNote()
    {
        const Instance* v = nullptr;
        for (auto& i : inst)
            if (i.on && ! i.fast && (v == nullptr || (i.released && ! v->released) || (i.released == v->released && i.serial < v->serial))) v = &i;
        if (v == nullptr) return;
        const auto s = v->serial;
        for (auto& i : inst) if (i.on && i.serial == s) fadeOut (i);
    }

    void release (Instance& i)
    {
        i.held = false;
        if (i.released) return;
        if (i.start > 0.0) { i.on = false; return; } // capa que aún no había entrado
        i.envAtOff = envelope (i, i.age);
        i.released = true; i.offAge = 0.0;
    }
    void fadeOut (Instance& i) { if (i.start > 0.0) { i.on = false; return; } i.fast = true; i.held = false; i.ramp = 0.0; fadeGain (i) = 1.0; }
    std::array<double, kMaxInstances> fades {};
    double& fadeGain (const Instance& i) { return fades[(size_t) (&i - inst.data())]; }

    //==========================================================================
    // Altura (semitonos MIDI)
    double target (const Instance& i) const
    {
        auto n = i.key + 12.0 * c.octave + 12.0 * std::log2 (KoniTuning::ratio (i.key));
        if (c.guard == 2) // Fold Octave: a la octava más próxima dentro de lo entrenado
        {
            const auto& r = i.fam->regs[(size_t) i.reg];
            while (n < r.lo - 0.5 && n + 12.0 <= r.hi + 0.5) n += 12.0;
            while (n > r.hi + 0.5 && n - 12.0 >= r.lo - 0.5) n -= 12.0;
        }
        return n;
    }
    void glideTo (Instance& i, double to, bool instant = false)
    {
        i.noteFrom = instant ? to : glideNote (i, 0.0); i.noteTo = to; i.glideAge = 0.0;
        i.gliding = ! instant && std::abs (i.noteTo - i.noteFrom) > 0.01;
    }
    double glideNote (const Instance& i, double ahead) const
    {
        if (onPad (i)) return padPitch;
        if (! i.gliding) return i.noteTo;
        const auto t = i.glideAge + ahead, g = (double) c.glide, over = 0.01 * c.overshoot * (i.noteTo > i.noteFrom ? 1.0 : -1.0);
        const auto u = g > 0.0005 ? t / g : 1.0;
        if (u < 1.0) return i.noteFrom + (i.noteTo - i.noteFrom) * u * u * (3.0 - 2.0 * u) + over * u * u;
        return i.noteTo + over * Ddsp::Math::expP (-(t - g) / 0.06);
    }
    float touchOf (const Instance& i) const { return std::max (touch[(size_t) i.channel], polyTouch[(size_t) i.key]); }

    double vibratoAmount (double t) const // 0..1
    {
        const auto u = t - c.vibDelay;
        return u < 0.0 ? 0.0 : c.vibFade < 0.001f ? 1.0 : std::min (1.0, u / c.vibFade);
    }
    double vibratoRate (const Instance& i) const { return c.vibRate * i.vibScale * (1.0 + 0.15 * c.vibRateVar * i.vibVar); }
    double vibratoSine (const Instance& i, double ahead) const
    {
        double s, co;
        Ddsp::Math::sinCos<false> (i.vibPhase + vibratoRate (i) * ahead, s, co);
        return s;
    }
    double pitch (const Instance& i, double ahead) const
    {
        const auto t = i.age + ahead;
        auto cents = i.detune + c.drift * 0.5 * i.drift.at (time + ahead);
        if (c.scoop > 0.5f && t < c.scoopTime) { const auto u = 1.0 - t / c.scoopTime; cents -= c.scoop * u * u; }
        cents += (c.vibDepth + c.wheelVib * p->modWheel.load() + c.atVib * touchOf (i)) * vibratoAmount (t) * vibratoSine (i, ahead);
        if (i.released && c.fall > 0.5f)
        {
            const auto u = std::min (1.0, (i.offAge + ahead) / c.fallTime);
            cents -= c.fall * u * u * (3.0 - 2.0 * u);
        }
        return glideNote (i, ahead) + p->pitchBend.load() + 0.01 * cents;
    }
    static double hertz (double note) { return 440.0 * Ddsp::Math::semitones (note - 69.0); }

    //==========================================================================
    // Sonoridad (dB respecto al pico)
    double envelopeAmp (const Instance& i, double t) const { return Ddsp::Math::dbToGain (envelope (i, t)); }
    double envelope (const Instance& i, double t) const
    {
        if (i.released) // caída lineal en dB hasta el suelo
        {
            const auto u = (i.offAge + (t - i.age)) / c.rel;
            return u >= 1.0 ? kFloor : i.envAtOff + (kFloor - i.envAtOff) * u;
        }
        if (t < c.attack) // subida lineal en amplitud
            return std::max ((double) kFloor, 8.685889638065036 * Ddsp::Math::logP (std::max (1.0e-5, i.envFrom + (1.0 - i.envFrom) * t / c.attack)));
        return c.sustain * (1.0 - Ddsp::Math::expP (-5.0 * std::min (1.0, (t - c.attack) / c.decay))) / 0.9932620530009145; // 1 - e^-5
    }
    float expression (const Instance& i) const
    {
        switch (c.exprSource)
        {
            case 1: return cc11;
            case 2: return cc2;
            case 3: return cc7;
            case 4: return touchOf (i);
            case 5: return touch[(size_t) i.channel];
            default: return 1.0f;
        }
    }

    //==========================================================================
    // Trama
    void slewTo (std::array<float, Ddsp::kSlots>& w, const std::array<float, Ddsp::kSlots>& to, bool jump) const
    {
        const auto k = jump || c.slew < 0.001f ? 1.0f : (float) (1.0 - Ddsp::Math::expP (-Ddsp::kFrameSeconds / c.slew));
        for (size_t j = 0; j < w.size(); ++j) w[j] += k * (to[j] - w[j]);
    }

    void styleOf (Instance& i, double ahead)
    {
        const auto& f = *i.fam;
        const auto t = i.age + ahead;
        const auto mine = f.index == c.family; // otra familia en una parte SATB: la articulación por defecto de su modelo
        std::array<float, Ddsp::kStyle> v {};
        // Registro y Character, o el intérprete de la capa
        const auto character = [this] (const Ddsp::Register& r, float w, float* z)
        {
            const auto u = juce::jlimit (0.0f, 2.0f, c.character);
            for (size_t k = 0; k < Ddsp::kZ; ++k)
                z[k] += w * (u <= 1.0f ? r.medoid[k] + (r.centroid[k] - r.medoid[k]) * u : r.centroid[k] + (r.type[k] - r.centroid[k]) * (u - 1.0f));
        };
        const auto regs = (int) f.regs.size(), regB = juce::jmin (c.regB, regs - 1);
        const auto blend = ! i.ownReg && c.blend > 0.0f && f.canBlend (i.reg, regB) ? c.blend : 0.0f;
        if (i.whoA >= 0)
            for (int k = 0; k < Ddsp::kZ; ++k)
            {
                const auto a = f.emb[(size_t) (i.whoA * Ddsp::kZ + k)];
                v[(size_t) k] = (1.0f - blend) * (i.whoB >= 0 ? 0.5f * (a + f.emb[(size_t) (i.whoB * Ddsp::kZ + k)]) : a);
            }
        else character (f.regs[(size_t) i.reg], 1.0f - blend, v.data());
        if (blend > 0.0f) character (f.regs[(size_t) regB], blend, v.data());

        // Color: vocal (Voices) o técnica (instrumentos)
        const auto note = glideNote (i, ahead);
        double mod = 0.0;
        switch (c.modSrc)
        {
            case 1: { double s, co; Ddsp::Math::sinCos<false> (c.rate * (c.lfoGlobal ? time + ahead : t) + i.lfoPhase, s, co); mod = s; break; }
            case 2: mod = p->modWheel.load(); break;
            case 3: mod = touchOf (i); break;
            case 4: mod = (i.vel - 1.0) / 126.0; break;
            case 5: mod = i.noteRandom; break;
            default: break;
        }
        const auto morph = (float) juce::jlimit (0.0, 1.0, c.morph + c.depth * mod + i.color);
        const auto slots = f.index == 0 ? f.vowels.size() : f.techniques.size();
        std::array<float, Ddsp::kSlots> colour {}, tech {};
        if (mine)
        {
            const auto a = (size_t) juce::jlimit (0, slots - 1, c.from), b = (size_t) juce::jlimit (0, slots - 1, c.to);
            colour[a] += 1.0f - morph; colour[b] += morph;
            if (c.keyTrack != 0.0f) // hacia la opción 1 al subir desde el centro de la tesitura
            {
                const auto& r = f.regs[(size_t) i.reg];
                const auto pull = (float) juce::jlimit (0.0, 1.0, c.keyTrack * (note - 0.5 * (r.lo + r.hi)) / 12.0);
                for (auto& w : colour) w *= 1.0f - pull;
                colour[0] += pull;
            }
        }
        else colour[0] = 1.0f;
        if (f.index == 0 && mine)
        {
            auto m = c.techBlend;
            if (c.onset > 0.0f && t < c.onsetTime) m += c.onset * (float) (1.0 - t / c.onsetTime);
            if (i.released && c.release > 0.0f) m += c.release * (float) std::min (1.0, (i.offAge + ahead) / c.rel);
            m = juce::jlimit (0.0f, 1.0f, m);
            tech[(size_t) juce::jlimit (0, f.techniques.size() - 1, c.techA)] += 1.0f - m;
            tech[(size_t) juce::jlimit (0, f.techniques.size() - 1, c.techB)] += m;
        }
        else tech[0] = 1.0f;
        slewTo (i.colour, colour, ! i.styleReady);
        i.tech = tech;
        i.styleReady = true;

        std::array<float, Ddsp::kSlots> first { { 1.0f } };
        const auto& vowel = f.index == 0 ? i.colour : first;
        const auto& technique = f.index == 0 ? i.tech : i.colour;
        for (int s = 0; s < Ddsp::kSlots; ++s)
        {
            for (int k = 0; k < Ddsp::kVowel; ++k) v[(size_t) (Ddsp::kZ + k)] += vowel[(size_t) s] * f.vemb[(size_t) (s * Ddsp::kVowel + k)];
            for (int k = 0; k < Ddsp::kTech; ++k) v[(size_t) (Ddsp::kZ + Ddsp::kVowel + k)] += technique[(size_t) s] * f.temb[(size_t) (s * Ddsp::kTech + k)];
        }
        // Esfuerzo: fila 0 sin especificar (o mezzo), 1 piano, 2 forte
        auto effort = (mine ? c.effort : 0.0f) + c.velEffort * (float) (i.vel - 64.0) / 63.0f + c.atEffort * touchOf (i) + (float) i.effort;
        if (c.exprSource != 0) effort += c.exprEffort * expression (i);
        effort = juce::jlimit (-1.0f, 1.0f, 0.01f * effort);
        const auto side = effort < 0.0f ? 1 : 2; const auto e = std::abs (effort);
        for (int k = 0; k < Ddsp::kEffort; ++k)
            v[(size_t) (Ddsp::kZ + Ddsp::kVowel + Ddsp::kTech + k)] = (1.0f - e) * f.eemb[(size_t) k] + e * f.eemb[(size_t) (side * Ddsp::kEffort + k)];
        i.dec.setStyle (f, v, avx2);
        if (i.serial == watched) { monitor.morph = morph; monitor.effort = 100.0f * effort; for (size_t k = 0; k < v.size(); ++k) monitor.style[k] = v[k]; }
    }

    juce::uint64 watched = 0; // nota que enseña el panel

    // Calcula la trama del instante age + ahead en b / irB
    void frame (Instance& i, double ahead)
    {
        const auto& f = *i.fam;
        if (! i.ownReg) i.reg = juce::jmin (c.reg, (int) f.regs.size() - 1);
        if (i.layer == 0) watched = i.serial;
        styleOf (i, ahead);
        const auto regs = (int) f.regs.size(), regB = juce::jmin (c.regB, regs - 1);
        auto top = f.regs[(size_t) i.reg].top;
        if (! i.ownReg && c.blend > 0.0f && f.canBlend (i.reg, regB)) top += c.blend * (f.regs[(size_t) regB].top - top);

        // Sonoridad: ref = lo que el modelo oye en el pico a velocidad 127. Con Level en su defecto (-15 dB), el p95 de lo
        // entrenado en el registro: cada registro se grabó a un nivel distinto (de -14 dB las sopranos a -22 dB el violín)
        const auto ref = juce::jmin (0.0, (double) top + c.level + 15.0);
        auto env = envelope (i, i.age + ahead);
        if (! i.released && c.attack < Ddsp::kFrameSeconds && i.age + ahead < c.attack) env = 0.0; // la subida la da i.ramp
        const auto off = env <= kFloor + 0.01;
        const auto loud = ref + env - c.velLoud * (1.0 - (i.vel - 1.0) / 126.0) - (c.exprSource != 0 ? c.exprDepth * (1.0 - expression (i)) : 0.0f)
                        + c.vibLoud * vibratoAmount (i.age + ahead) * vibratoSine (i, ahead) + i.loud + (i.channel == 0 ? padLevel : 0.0);
        const auto heard = juce::jlimit ((double) kModelFloor, 0.0, ref + c.follow * (loud - ref));
        const auto gain = off ? 0.0 : Ddsp::Math::dbToGain (loud - heard + (i.part >= 0 ? c.partLevel[(size_t) i.part] : 0.0f));

        const auto f0 = juce::jlimit (16.0, 12000.0, hertz (pitch (i, ahead)));
        alignas (32) float o[Ddsp::kOut];
        if (native) { i.dec.step<true> (f, f0, heard, avx2, o); shape<true> (i, o, f0, gain); }
        else        { i.dec.step<false> (f, f0, heard, avx2, o); shape<false> (i, o, f0, gain); }
        i.quiet = off ? i.quiet + 1 : 0;
        if (i.serial == watched)
        {
            monitor.f0 = (float) f0; monitor.db = (float) heard; monitor.gain = (float) loud; monitor.family = f.index; monitor.reg = i.reg;
            for (size_t k = 0; k < i.dec.activity.size(); ++k) monitor.activity[k] = i.dec.activity[k];
            monitor.expr = expression (i); monitor.touch = touchOf (i); monitor.frames.fetch_add (1, std::memory_order_relaxed);
        }
    }

    // Salida del decodificador -> amplitudes de armónicos (con Tone) y FIR del ruido
    template <bool nativeMode> void shape (Instance& i, const float* o, double f0, double gain)
    {
        using namespace Ddsp;
        const auto amp = Math::expSigmoid<nativeMode> (o[0]);
        const auto limit = 0.5 * std::min (fs, kModelFs);
        std::array<double, kHarm> h {};
        double sum = 0.0;
        int count = 0;
        for (int k = 0; k < kHarm && f0 * (k + 1) < limit; ++k, count = k) sum += h[(size_t) k] = Math::expSigmoid<nativeMode> (o[1 + k]);
        const auto norm = amp / std::max (sum, 1.0e-7);
        for (auto& v : h) v *= norm;

        if (std::abs (c.formant) > 0.05f || std::abs (c.bright) > 0.01f || c.harmonics < kHarm)
        {
            // Formant: la envolvente de los armónicos se lee en k / 2^(st/12) (interpolada en dB). Bright: dB por octava desde
            // el fundamental. La potencia se conserva: cambia el color, no el nivel. Harmonics recorta después
            double before = 1.0e-20, after = 1.0e-20;
            std::array<double, kHarm> g {};
            const auto shift = Math::semitones (-c.formant);
            for (int k = 0; k < count; ++k)
            {
                before += h[(size_t) k] * h[(size_t) k];
                const auto x = juce::jlimit (0.0, count - 1.0, (k + 1) * shift - 1.0);
                const auto j = std::min ((int) x, count - 1), j1 = std::min (j + 1, count - 1);
                const auto a = Math::logP (h[(size_t) j] + 1.0e-12), b = Math::logP (h[(size_t) j1] + 1.0e-12);
                g[(size_t) k] = Math::expP (a + (b - a) * (x - j) + c.bright * 0.16609640474436813 * Math::logP (k + 1.0)); // ln10/20/ln2
                after += g[(size_t) k] * g[(size_t) k];
            }
            const auto r = std::sqrt (before / after);
            count = std::min (count, c.harmonics);
            for (int k = 0; k < kHarm; ++k) h[(size_t) k] = k < count ? g[(size_t) k] * r : 0.0;
        }
        const auto noiseGain = gain * Math::dbToGain (c.noise);
        std::fill (i.irB.begin(), i.irB.end(), 0.0f);
        const auto show = i.serial == watched;
        for (int k = 0; k < kBands; ++k)
        {
            const auto m = Math::expSigmoid<nativeMode> (o[1 + kHarm + k] - 5.0);
            if (show) monitor.noise[(size_t) k].store ((float) m, std::memory_order_relaxed);
            const auto v = (float) (m * noiseGain);
            const auto* co = cosines.data() + (size_t) (k * taps);
            for (int n = 0; n < taps; ++n) i.irB[(size_t) n] += v * co[n];
        }
        bool finite = std::isfinite (sum) && std::isfinite (amp);
        for (int k = 0; k < kHarm; ++k)
        {
            if (show) monitor.harm[(size_t) k].store ((float) h[(size_t) k], std::memory_order_relaxed);
            i.b[(size_t) k] = h[(size_t) k] * gain;
        }
        if (! finite) { i.b.fill (0.0); std::fill (i.irB.begin(), i.irB.end(), 0.0f); i.dec.reset(); } // un fichero raro no puede dejar NaN en la cadena
        i.count = std::max (i.count, count);
        i.nextCount = count;
    }

    void advance (Instance& i, double ahead)
    {
        i.a = i.b; std::swap (i.irA, i.irB); i.count = i.nextCount;
        frame (i, ahead);
        for (size_t k = 0; k < i.d.size(); ++k) i.d[k] = i.b[k] - i.a[k];
    }
    void firstFrames (Instance& i)
    {
        i.pos = 0.0; i.count = i.nextCount = 0;
        i.ramp = c.attack < Ddsp::kFrameSeconds ? c.attack : 0.0;
        const auto u = freeSlot (i);
        frame (i, 0.0);
        advance (i, (1.0 - u) * Ddsp::kFrameSeconds);
        if (u > 0.0)
        {
            // Primer tramo más corto: se empieza en u con la recta que pasa por A en u y por B en 1
            const auto k = 1.0 / (1.0 - u); const auto kf = (float) k;
            for (size_t n = 0; n < i.d.size(); ++n) { i.d[n] *= k; i.a[n] = i.b[n] - i.d[n]; }
            for (size_t t = 0; t < i.irA.size(); ++t) i.irA[t] = i.irB[t] - (i.irB[t] - i.irA[t]) * kf;
            i.pos = u * frameLength;
        }
        i.inc = hertz (pitch (i, 0.0)) / fs;
    }
    // Reparto del cálculo: sin él, las voces de un acorde simultáneo calculan su trama en el mismo bloque cada 20 ms (8 notas,
    // 48 kHz: p99 de 3,8 ms, más que un buffer de 128 muestras). Cada instancia empieza en el dieciseisavo de trama más
    // alejado de las que ya suenan. Solo depende de lo que suena (reproducible); una nota sola empieza en 0, sin cambio
    double freeSlot (const Instance& self) const
    {
        double best = 0.0, far = -1.0;
        for (int k = 0; k < 16; ++k)
        {
            const auto u = k / 16.0; auto near = 1.0;
            for (const auto& o : inst)
                if (&o != &self && o.on && o.start <= 0.0)
                {
                    const auto d = std::abs (u - std::min (1.0, o.pos / frameLength));
                    near = std::min (near, std::min (d, 1.0 - d));
                }
            if (near > far + 1.0e-9) { far = near; best = u; }
        }
        return best;
    }

    //==========================================================================
    // Audio: n <= 16 muestras
    void renderInstance (Instance& i, float* left, float* right, int n)
    {
        if (i.start > 0.0) // capa retrasada (Timing), con paso de 16 muestras
        {
            i.start -= n / fs;
            if (i.start > 0.0) return;
            i.start = 0.0;
            firstFrames (i);
        }
        if (i.pos >= frameLength)
        {
            i.pos -= frameLength;
            if (i.quiet >= 2) { i.on = false; return; }
            advance (i, Ddsp::kFrameSeconds - i.pos / fs);
        }
        const auto dt = n / fs;
        const auto endInc = std::min (0.49, hertz (pitch (i, dt) + 0.01 * c.jitter * i.jitLp) / fs);
        alignas (32) double fr[kBlock], c2[kBlock], sine[kBlock], b[kBlock];
        const auto step = (endInc - i.inc) / n;
        const auto invFrame = 1.0 / frameLength;
        bool cycle = false;
        for (int k = 0; k < kBlock; ++k)
        {
            if (k < n)
            {
                i.inc += step; i.phase += i.inc;
                if (i.phase >= 1.0) { i.phase -= 1.0; cycle = true; }
            }
            double s, co;
            if (native) Ddsp::Math::sinCos<true> (i.phase, s, co); else Ddsp::Math::sinCos<false> (i.phase, s, co);
            sine[k] = s; c2[k] = 2.0 * co;
            fr[k] = std::min (1.0, (i.pos + k) * invFrame);
        }
        // Ningún armónico sobre Nyquist aunque la altura suba dentro de la trama
        const auto safe = std::min (std::max (i.count, i.nextCount), (int) (0.5 / std::max (i.inc, 1.0e-6)));
        Ddsp::oscBank (avx2, i.a.data(), i.d.data(), safe, fr, c2, b);

        // Ruido blanco uniforme por el FIR interpolado entre las dos tramas (un valor por bloque)
        auto* hist = i.noise.data();
        for (int k = 0; k < kBlock; ++k)
        {
            if (k < n)
            {
                i.rng ^= i.rng << 13; i.rng ^= i.rng >> 17; i.rng ^= i.rng << 5;
                hist[taps - 1 + k] = (float) (i.rng * (2.0 / 4294967296.0) - 1.0);
            }
            else hist[taps - 1 + k] = 0.0f;
        }
        const auto mid = (float) fr[n / 2];
        for (int t = 0; t < taps; ++t) irNow[(size_t) t] = i.irA[(size_t) t] + (i.irB[(size_t) t] - i.irA[(size_t) t]) * mid;
        alignas (32) float air[kBlock];
        Ddsp::fir (avx2, irNow.data(), taps, hist + taps - 1, air);
        std::memmove (hist, hist + n, (size_t) (taps - 1) * sizeof (float)); // historial para el bloque siguiente

        const auto level = Ddsp::Math::dbToGain (c.out);
        const auto gl = i.gainL * level, gr = i.gainR * level;
        auto& fade = fadeGain (i);
        const auto fadeStep = i.fast ? 1.0 / (0.012 * fs) : 0.0; // robo: 12 ms
        for (int k = 0; k < n; ++k)
        {
            auto y = b[k] * sine[k] + air[k];
            if (i.ramp > 0.0) y *= std::min (1.0, (i.age + k / fs) / i.ramp);
            if (i.fast) { fade = std::max (0.0, fade - fadeStep); y *= fade; }
            left[k] += (float) (y * gl); right[k] += (float) (y * gr);
        }
        if (i.fast && fade <= 0.0) { i.on = false; return; }

        // Relojes de la instancia
        i.pos += n; i.age += dt; i.glideAge += dt;
        if (i.released) i.offAge += dt;
        if (i.age > i.ramp) i.ramp = 0.0;
        if (cycle)
        {
            i.rng ^= i.rng << 13; i.rng ^= i.rng >> 17; i.rng ^= i.rng << 5;
            i.jitHold = i.rng * (2.0 / 4294967296.0) - 1.0; // valor nuevo por ciclo, suavizado a 30 Hz
        }
        i.jitLp += (i.jitHold - i.jitLp) * std::min (1.0, 188.5 * dt);
        i.vibPhase += vibratoRate (i) * dt;
        if (i.vibPhase >= 1.0) { i.vibPhase -= std::floor (i.vibPhase); i.vibVar = unit (i.seed, (juce::uint64) (i.age * 1000.0) + 100u); }
    }

    void publish()
    {
        std::array<juce::uint64, 16> seen {}; int n = 0, count = 0;
        for (auto& i : inst)
        {
            if (! i.on) continue;
            ++count;
            if (i.fast || i.released || i.layer != 0 || n >= 16) continue;
            if (std::find (seen.begin(), seen.begin() + n, i.serial) != seen.begin() + n) continue;
            seen[(size_t) n] = i.serial;
            monitor.note[(size_t) n++] = (juce::jlimit (0, 127, i.key + 12 * c.octave) + 1) | ((i.part + 1) << 8) | (i.reg << 12);
        }
        for (int k = n; k < 16; ++k) monitor.note[(size_t) k] = 0;
        monitor.notes = n; monitor.instances = count;
    }
};

#if defined (__clang__)
 #pragma clang fp contract (on) // el resto del plugin, como estaba
#endif
