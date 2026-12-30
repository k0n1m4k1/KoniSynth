// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación; usa las declaraciones previas de KoniSynth.cpp
// (JUCE, Params, KoniTuning, KoniRandom, simdActive). No es una cabecera independiente.
#pragma once

#include "DdspModel.h"
#include "DdspHarmony.h"
#include "DdspConsonants.h"
#include "DdspPhones.h"
#include "DdspSolfege.h"
#include "DdspLyrics.h"
#include "DdspLyricsReader.h"
#include "DdspControls.h"
#include "../Midi/PadHand.h"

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
    static constexpr int numParts = DdspControls::numParts;

    std::atomic<bool> nativeMath { false };   // propiedad de la instancia (Math), no un parámetro
    // Cantante arrastrado en el panel (Auto Harmony): 0 = ninguno; si no, (parte + 1) << 8 | nota. El audio lo lee en cada bloque
    std::atomic<int> singRequest { 0 };

    // Desde el panel o al arrancar el transporte (Lyrics): nada, volver al principio o, desde 0, la sílaba que cantará la próxima tecla
    static constexpr int noLyricsRequest = -2, rewindLyrics = -1;
    std::atomic<int> lyricsRequest { noLyricsRequest };

    static constexpr int noVowel = Ddsp::Lyrics::noVowel; // sin Random Vowel, Solfège ni letra: mandan From, To y Morph
    static constexpr int noDegree = -1;
    static constexpr int noSyllable = -1;

    // Lo que dibuja el panel. Lo escribe el hilo de audio sin cerrojos (cada valor por separado: puede mezclar dos tramas)
    struct Monitor
    {
        static constexpr int maxNotes = 16, maxLayers = 8;

        std::atomic<int> instances { 0 }, notes { 0 }, dropped { 0 };
        std::array<std::atomic<int>, maxNotes> note {};        // nota (MIDI) + 1, con parte SATB en los bits 8-10 y registro en 12-14
        std::array<std::atomic<float>, Ddsp::kHarm> harm {};   // última trama de la última nota
        std::array<std::atomic<float>, Ddsp::kBands> noise {};
        std::array<std::atomic<float>, Ddsp::kStyle> style {};
        std::atomic<float> f0 { 0.0f }, db { -80.0f }, gain { -80.0f }, morph { 0.0f }, effort { 0.0f };
        std::atomic<float> velocity { 100.0f }, expr { 1.0f }, touch { 0.0f }, peakL { 0.0f }, peakR { 0.0f };
        std::atomic<int> family { -1 }, reg { 0 };
        std::atomic<int> vowel { noVowel };                    // la de Random Vowel que canta la última nota
        std::atomic<int> consonant { Ddsp::Speech::none };     // la de su última sílaba
        std::atomic<int> degree { noDegree };                  // y, con Solfège, su nombre
        std::atomic<int> syllable { noSyllable };              // con Lyrics, su lugar en la letra; se queda al callar
        std::atomic<juce::uint32> frames { 0 };
        std::array<std::atomic<float>, 17> activity {};
        // Capas de la última nota: intérprete (posición en el registro, -1 = el Character) y desplazamientos sembrados
        struct Layer
        {
            std::atomic<float> pan { 0.0f }, detune { 0.0f }, delay { 0.0f }, color { 0.0f }, effort { 0.0f }, loud { 0.0f };
            std::atomic<int> who { -1 }, whoB { -1 };
        };
        std::array<Layer, maxLayers> layer;
        std::atomic<int> layers { 0 };
    };
    Monitor monitor;

    // Para el panel, en un motor aparte: deja en monitor lo que sale de la red con una nota sostenida (12 tramas = 240 ms, el
    // estado de la GRU ya asentado). No produce audio
    void preview (const Params& newParams, const Ddsp::Bank* newBank, int key, float velocity)
    {
        constexpr int settlingFrames = 12;
        params = &newParams;
        bank = newBank;
        avx2 = simdActive();
        native = nativeMath.load();
        readControls();
        reset();
        for (auto& i : instances)
            i.decoder.styleOf = nullptr; // los modelos pueden haberse recargado en la misma dirección
        if (bank == nullptr)
            return;
        noteCounter = 0;
        startNote (key, 1, velocity, false, noPart, {});
        auto& i = instances[0];
        if (! i.on)
            return;
        i.age = controls.attack + controls.decay + controls.vibratoDelay;
        for (int k = 0; k < settlingFrames; ++k)
        {
            computeFrame (i, 0.0);
            i.age += Ddsp::kFrameSeconds;
        }
        silence();
    }

    // Registro de cada parte: Voices salta Countertenor; los instrumentos van de agudo a grave
    static int partRegister (const Ddsp::Family& family, int part)
    {
        static constexpr int voiceRegisters[numParts] = { 0, 1, 3, 4 };
        const auto wanted = isVoices (family) ? voiceRegisters[part] : part;
        return juce::jmin (wanted, lastRegister (family));
    }

    void reseed (juce::int64 newSeed)
    {
        seed = (juce::uint64) newSeed;
        noteCounter = 0;
        forgetSyllable();
        time = 0.0;
    }

    void prepare (double newRate)
    {
        rate = newRate;
        frameLength = Ddsp::kFrameSeconds * rate;
        prepareNoiseFilter();
        for (auto& i : instances)
        {
            i.filterA.assign ((size_t) taps, 0.0f);
            i.filterB.assign ((size_t) taps, 0.0f);
            i.burstFilter.assign ((size_t) taps, 0.0f);
            i.breathFilter.assign ((size_t) taps, 0.0f);
            i.noise.assign ((size_t) (taps + kBlock), 0.0f);
        }
        filterNow.assign ((size_t) taps, 0.0f);
        reset();
    }

    void reset()
    {
        silence();
        numHeld = 0;
        numCues = 0;
        harmonizer.reset();
        singing = 0;
        padOn = false;
        forgetSyllable();
        pedal.fill (false);
        resetControllers();
        for (auto& note : monitor.note)
            note = 0;
        monitor.instances = 0;
        monitor.notes = 0;
        lastNote = noNote;
    }

    void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const Params& newParams, const Ddsp::Bank* newBank,
                 const Ddsp::Lyrics::Score* newScore)
    {
        params = &newParams;
        useBank (newBank);
        useScore (newScore);
        avx2 = simdActive();
        native = nativeMath.load();
        readControls();
        readLyricsRequest();
        readLead();
        readSinger();
        readPad();

        Output output;
        output.left = buffer.getWritePointer (0);
        output.right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        const auto numSamples = buffer.getNumSamples();
        for (const auto metadata : midi)
        {
            if (metadata.numBytes > 3)
                continue;
            renderUntil (output, juce::jlimit (0, numSamples, metadata.samplePosition));
            handle (metadata.getMessage());
        }
        renderUntil (output, numSamples);

        constexpr float peakFall = 0.93f; // por bloque
        monitor.peakL = std::max (output.peakL, monitor.peakL.load() * peakFall);
        monitor.peakR = std::max (output.peakR, monitor.peakR.load() * peakFall);
        publishNotes();
    }

private:
    static constexpr double noNote = -1.0;
    static constexpr int noPart = -1;              // la elige el reparto SATB, si lo hay
    static constexpr double chordWindow = 0.05;    // s: las teclas de un acorde no llegan a la vez
    static constexpr int padChannel = 0;           // ninguna tecla suelta la nota del pad
    static constexpr float fullVelocity = 127.0f;
    static constexpr double groupSeconds = 0.075;  // la primera de dos consonantes (t-ra) o la vocal breve (u-a) [E, de oído]
    using SlotWeights = std::array<float, Ddsp::kSlots>;
    using Style = std::array<float, Ddsp::kStyle>;

    // Lo que canta una tecla. La consonante, solo al pulsarla: al volver a una nota o al arrastrar, sigue la vocal
    struct Syllable
    {
        int vowel = noVowel;                       // de Random Vowel, Solfège o la letra
        int consonant = Ddsp::Speech::none;
        double gap = 0.0;                          // s desde la sílaba anterior
        int degree = noDegree;                     // de Solfège
        int coda = Ddsp::Speech::none;             // consonante final, al soltar

        // Solo con Lyrics
        int second = Ddsp::Speech::none;           // segunda consonante de un grupo
        int opening = noVowel;                     // vocal breve antes de la suya
        int glide = noVowel;                       // vocal en que acaba
        bool isSoft = false;                       // b, d o g entre vocales
        int place = noSyllable, last = noSyllable; // en la letra: la primera y la última que canta esta tecla
        bool isNew = false;                        // de una tecla recién pulsada
        bool isSilent = false;                     // la letra se acabó: la tecla no suena
    };

    struct Group // lo que falta de un principio de sílaba con dos sonidos
    {
        double wait = 0.0; // s
        int consonant = Ddsp::Speech::none;
        int vowel = noVowel;
        bool isPending = false;
    };

    struct Reading // la letra que una tecla mantenida sigue cantando sola
    {
        int place = noSyllable, last = noSyllable;
        double untilNext = 0.0; // s
        bool isClosed = false;  // el final de esta sílaba ya se ha cantado

        bool goesOn() const { return place != noSyllable && place < last; }
    };

    struct Segment // con una consonante en marcha: armónicos de 5 en 5 ms, no de trama en trama
    {
        double start = 0.0, end = 0.0; // muestras desde la trama A
        std::array<double, Ddsp::kHarm> amplitude {}, step {};
        bool isReady = false;
    };

    struct Instance
    {
        bool on = false, held = false, released = false;
        bool fast = false;               // robada: se apaga en 12 ms
        int key = 60, channel = 1, layer = 0, part = -1, registerIndex = 0;
        bool ownRegister = false;        // registro fijado al empezar (Auto o SATB): no sigue al mando
        const Ddsp::Family* family = nullptr;
        juce::uint64 serial = 0, seed = 0;
        double age = 0.0, offAge = 0.0;  // s desde el inicio y desde la suelta
        double start = 0.0;              // espera de la capa (Timing), s
        double velocity = 1.0, attackFrom = 0.0, levelAtRelease = 0.0;
        double padLevelAtRelease = 0.0;  // dB: la caída no sigue a lo que haga después el pad

        // Altura
        double noteFrom = 60.0, noteTo = 60.0, glideAge = 0.0;
        bool gliding = false;
        double vibratoPhase = 0.0, vibratoVar = 0.0;
        double phase = 0.0, increment = 0.0;
        double jitter = 0.0, jitterTarget = 0.0;
        KoniRandom::Pink drift;

        // Capa
        double detune = 0.0, vibratoScale = 1.0, colour = 0.0, effort = 0.0, loudness = 0.0, lfoPhase = 0.0, noteRandom = 0.0;
        double gainL = 0.70710678, gainR = 0.70710678;
        int performerA = -1, performerB = -1; // filas de emb; -1: el Character

        int vowel = noVowel;             // de Random Vowel, Solfège o la letra
        int consonant = Ddsp::Speech::none;
        int degree = noDegree;           // de Solfège
        int coda = Ddsp::Speech::none;   // al soltar
        int glide = noVowel;             // antes de ella
        Group group;
        Reading reading;
        bool quickAttack = false;        // con consonante, Attack se acorta
        Ddsp::Speech::Gesture gesture;
        Segment segment;
        std::vector<float> burstFilter, breathFilter; // ruido de la consonante
        SlotWeights colourWeights {};    // suavizados
        bool styleReady = false;

        // Tramas: el sonido va de la A a la B
        Ddsp::Decoder decoder;
        double position = 0.0;           // muestras desde la trama A
        int count = 0, nextCount = 0;    // armónicos activos en las tramas A y B
        int quietFrames = 0;             // seguidas en el suelo
        double ramp = 0.0;               // rampa de entrada (s) con Attack por debajo de una trama
        double fade = 1.0;               // ganancia mientras fast
        std::array<double, Ddsp::kHarm> amplitudeA {}, amplitudeB {}, amplitudeStep {};
        std::vector<float> filterA, filterB;
        std::vector<float> noise;        // historial + bloque
        juce::uint32 randomState = 1;

        bool isNote() const { return on && ! fast; }
        bool isHeldPart (int wanted) const { return on && held && part == wanted; }
        bool isHeldKey() const { return on && held && channel != padChannel; }

        double nextRandom() // xorshift32, [-1, 1)
        {
            randomState ^= randomState << 13;
            randomState ^= randomState >> 17;
            randomState ^= randomState << 5;
            return randomState * (2.0 / 4294967296.0) - 1.0;
        }
    };

    // Tecla pulsada (o con el pedal), para Mono / Legato y para el reparto SATB
    struct Held
    {
        int key, channel;
        float velocity;
        bool down;
        juce::uint64 order;
    };

    // Auto Harmony: lo que canta una parte. Con Follow, las que no guían lo guardan aquí hasta que les toca
    struct Cue
    {
        double wait = 0.0; // s que faltan
        int part = 0, key = 60, channel = 1;
        float velocity = 100.0f;
        Syllable syllable;
        bool attack = false, release = false;
    };

    struct Output
    {
        float* left = nullptr;
        float* right = nullptr; // nulo en mono
        int position = 0;
        float peakL = 0.0f, peakR = 0.0f;
    };

    static bool isVoices (const Ddsp::Family& family) { return family.index == 0; }
    static int lastRegister (const Ddsp::Family& family) { return (int) family.regs.size() - 1; }

    //==========================================================================
    // Preparación y bloque

    // FIR de ruido a la frecuencia del host: tau = n 44100 / fs - 64 (en muestras del modelo) en [-64, 64)
    void prepareNoiseFilter()
    {
        const auto ratio = Ddsp::kModelFs / rate;
        taps = (int) std::ceil (128.0 / ratio - 1.0e-9);
        cosines.assign ((size_t) (Ddsp::kBands * taps), 0.0f);
        const auto scale = std::sqrt (ratio) / 128.0;
        for (int band = 0; band < Ddsp::kBands; ++band)
        {
            if (band * Ddsp::kModelFs / 128.0 > 0.5 * rate)
                break; // hosts por debajo de 44,1 kHz
            const auto isEdge = band == 0 || band == Ddsp::kBands - 1;
            for (int n = 0; n < taps; ++n)
            {
                const auto t = n * ratio;
                double sine, cosine, windowSine, windowCosine;
                Ddsp::Math::sinCos<false> (band * (t - 64.0) / 128.0, sine, cosine);
                Ddsp::Math::sinCos<false> (t / 128.0, windowSine, windowCosine);
                cosines[(size_t) (band * taps + n)] = (float) (scale * (isEdge ? 1.0 : 2.0) * cosine * (0.5 - 0.5 * windowCosine));
            }
        }
    }

    void silence()
    {
        for (auto& i : instances)
            i.on = false;
    }

    void resetControllers()
    {
        breath = volume = expressionPedal = 1.0f;
        touch.fill (0.0f);
        polyTouch.fill (0.0f);
    }

    // Modelos recargados: ninguna instancia puede quedarse con el puntero antiguo
    void useBank (const Ddsp::Bank* newBank)
    {
        if (newBank == bank)
            return;
        bank = newBank;
        silence();
        for (auto& i : instances)
            i.decoder.styleOf = nullptr;
        numHeld = 0;
        numCues = 0;
    }

    // Letra nueva: lo que suena se queda en su sílaba, porque sus lugares ya no valen
    void useScore (const Ddsp::Lyrics::Score* newScore)
    {
        score = newScore;
        const auto newId = newScore != nullptr ? newScore->id : 0;
        if (std::exchange (scoreId, newId) == newId)
            return;
        for (auto& i : instances)
            i.reading = {};
    }

    void readLyricsRequest()
    {
        const auto request = lyricsRequest.exchange (noLyricsRequest);
        if (request == noLyricsRequest)
            return;
        if (request == rewindLyrics)
            rewindScore();
        else
            reader.startAt (request);
    }

    void rewindScore()
    {
        reader.rewind();
        monitor.syllable = noSyllable;
    }

    // Cambiar de modo con notas sonando las suelta (si no, las de Poly quedarían colgadas en Mono, y las del coro sin nadie que
    // las suelte)
    void readControls()
    {
        const auto polyModeBefore = controls.polyMode;
        const auto harmonyBefore = controls.harmony();
        controls.read (*params);
        const auto hasSingers = controls.family == 0 || controls.satb(); // la letra solo la cantan las voces
        controls.lyrics = controls.lyrics && hasSingers && score != nullptr && ! score->isEmpty();
        if (controls.polyMode == polyModeBefore && controls.harmony() == harmonyBefore)
            return;
        releaseIf ([] (const Instance&) { return true; });
        numHeld = 0;
        numCues = 0;
        singing = 0;
        harmonizer.reset();
    }

    void renderUntil (Output& output, int until)
    {
        while (output.position < until)
        {
            const auto n = std::min (kBlock, until - output.position);
            const auto seconds = n / rate;
            float left[kBlock] = {}, right[kBlock] = {};
            if (padOn)
                smoothPad (n);
            playCues (seconds);
            for (auto& i : instances)
                if (i.on)
                    renderInstance (i, left, right, n);
            mix (output, left, right, n);
            time += seconds;
        }
    }

    static void mix (Output& output, const float* left, const float* right, int n)
    {
        for (int k = 0; k < n; ++k)
        {
            output.peakL = std::max (output.peakL, std::abs (left[k]));
            output.peakR = std::max (output.peakR, std::abs (right[k]));
            const auto at = output.position + k;
            if (output.right == nullptr)
            {
                output.left[at] += 0.70710678f * (left[k] + right[k]);
                continue;
            }
            output.left[at] += left[k];
            output.right[at] += right[k];
        }
        output.position += n;
    }

    //==========================================================================
    // MIDI
    void handle (const juce::MidiMessage& message)
    {
        const auto channel = juce::jlimit (1, 16, message.getChannel());
        if (message.isNoteOn())
            noteOn (message.getNoteNumber(), channel, (float) message.getVelocity());
        else if (message.isNoteOff())
            noteOff (message.getNoteNumber(), channel);
        else if (message.isAllSoundOff())
            allSoundOff();
        else if (message.isAllNotesOff())
            allNotesOff();
        else if (message.isResetAllControllers())
        {
            resetControllers();
            setPedal (channel, false);
        }
        else if (message.isChannelPressure())
            touch[(size_t) channel] = (float) message.getChannelPressureValue() / 127.0f;
        else if (message.isAftertouch())
            polyTouch[(size_t) message.getNoteNumber()] = (float) message.getAfterTouchValue() / 127.0f;
        else if (message.isController())
            handleController (channel, message.getControllerNumber(), (float) message.getControllerValue() / 127.0f);
    }

    void handleController (int channel, int number, float value)
    {
        switch (number)
        {
            case 2:  breath = value; break;
            case 7:  volume = value; break;
            case 11: expressionPedal = value; break;
            case 64: setPedal (channel, value >= 0.5f); break;
            default: break;
        }
    }

    void allSoundOff()
    {
        silence();
        numHeld = 0;
        numCues = 0;
    }

    void allNotesOff()
    {
        releaseIf ([] (const Instance&) { return true; });
        numHeld = 0;
        numCues = 0;
    }

    //==========================================================================
    // Auto Harmony

    // Una voz guía, al instante, y las demás la siguen tras Follow. Con Lower Voices, solo las de debajo: la soprano lleva a
    // tres, el tenor al bajo y el bajo canta solo; las de encima se quedan como estaban
    void sing (int leadPart, int note, int channel, float velocity, bool attack)
    {
        const auto shift = 12 * controls.octave;
        const auto notes = harmonizer.solve (leadPart, note + shift, controls.harmonyKey, controls.harmonyMinor);
        leader = leadPart;
        for (int part = controls.onlyLowerFollow ? leadPart : 0; part < numParts; ++part)
        {
            Cue cue;
            cue.part = part;
            cue.key = notes[(size_t) part] - shift;
            cue.channel = channel;
            cue.velocity = velocity;
            cue.syllable = syllableOf (note); // todas, la de quien guía
            cue.attack = attack;
            sendCue (cue);
        }
    }

    void stopSinging (int parts = numParts) // de la soprano hacia abajo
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
        if (cue.part == leader || controls.followDelay <= 0.0f)
        {
            dropCues (cue.part); // lo que tuviera pendiente de cuando seguía a otra
            perform (cue);
            return;
        }
        if (numCues == (int) cues.size())
            performFirstCue();
        const auto lastWait = numCues > 0 ? cues[(size_t) (numCues - 1)].wait : 0.0;
        cue.wait = std::max ((double) controls.followDelay, lastWait); // al bajar Follow, nadie adelanta a una nota anterior
        cues[(size_t) numCues] = cue;
        ++numCues;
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
        for (int k = 0; k < numCues; ++k)
            cues[(size_t) k].wait -= seconds;
        while (numCues > 0 && cues.front().wait <= 0.0)
            performFirstCue();
    }

    // La parte que ya canta va a su nota nueva (Glide) o se suelta; la que está callada, entra
    void perform (const Cue& cue)
    {
        auto sounding = false;
        for (auto& i : instances)
        {
            if (! i.isHeldPart (cue.part))
                continue;
            sounding = true;
            if (cue.release)
                release (i);
            else
                moveTo (i, cue);
        }
        if (! sounding && ! cue.release)
            startNote (cue.key, cue.channel, cue.velocity, false, cue.part, cue.syllable);
    }

    void moveTo (Instance& i, const Cue& cue)
    {
        if (cue.syllable.isSilent)
        {
            release (i);
            return;
        }
        i.key = cue.key;
        articulate (i, cue.syllable, false);
        glideTo (i, targetNote (i));
        i.channel = cue.channel; // después: el glide sale de donde esté, también si la llevaba el pad
        if (cue.attack)
            restartEnvelope (i, cue.velocity);
    }

    // La tecla que manda (Priority) la canta la parte de Lead, una nota cada vez
    void singHeld (bool attack)
    {
        const auto& h = held[(size_t) leadingKey()];
        sing (lead, h.key, h.channel, h.velocity, attack && controls.polyMode != DdspControls::legato);
    }

    // Al soltar lo que guiaba: vuelve la tecla que siga pulsada y, si no hay ninguna, el coro calla
    void restoreHeld()
    {
        if (numHeld == 0)
        {
            stopSinging();
            return;
        }
        if (controls.onlyLowerFollow)
            stopSinging (lead); // las de encima de Lead solo sonaban por lo que se ha soltado
        singHeld (false);
    }

    // Al cambiar Lead con algo sonando, la parte nueva toma la nota de la tecla o del pad
    void readLead()
    {
        const auto wanted = juce::jlimit (0, numParts - 1, juce::roundToInt (params->ddspLead->load()));
        if (wanted == lead)
            return;
        lead = wanted;
        const auto leading = padOn || numHeld > 0;
        if (! controls.harmony() || bank == nullptr || singing != 0 || ! leading)
            return;
        if (controls.onlyLowerFollow)
            stopSinging (lead);
        if (padOn)
            singPad (false);
        else
            singHeld (false);
    }

    // Cantante arrastrado en el panel (singRequest)
    void readSinger()
    {
        const auto requested = singRequest.load();
        if (requested == singing)
            return;
        if (controls.harmony() && bank != nullptr)
        {
            if (requested == 0)
                restoreHeld();
            else
                singDragged ((requested >> 8) - 1, requested & 127);
        }
        singing = requested;
    }

    void singDragged (int requestedPart, int note)
    {
        constexpr float draggedVelocity = 100.0f;
        const auto part = juce::jlimit (0, numParts - 1, requestedPart);
        if (singing == 0) // al agarrarlo; mientras se arrastra, la misma
            nextSyllable();
        // De un cantante a otro sin soltar: con Lower Voices, los de encima del segundo callan
        const auto jumped = singing != 0 && part != leader;
        if (controls.onlyLowerFollow && jumped && numHeld == 0)
            stopSinging (part);
        sing (part, snapToHarmony (note - 12 * controls.octave), 1, draggedVelocity, false);
        isArticulating = false;
    }

    int snapToHarmony (int note) const { return DdspHarmony::snap (note, controls.harmonyKey, controls.harmonyMinor); }

    //==========================================================================
    // Pad X/Y: nota propia, en padChannel

    // La parte que lleva el pad: la de Lead con Auto Harmony; si no, la S. Sin SATB, ninguna
    int padPart() const
    {
        if (controls.harmony())
            return lead;
        return controls.satb() ? 0 : -1;
    }

    int padKey() const { return juce::roundToInt (padNote) - 12 * controls.octave; }

    // La parte de Lead va a la altura exacta de la mano; las demás, a las notas del acorde del grado más próximo
    void singPad (bool attack)
    {
        for (const auto& i : instances)
            if (i.isHeldPart (lead) && ! followsPad (i))
                padPitch = glideNote (i, 0.0); // ya sonaba: va hasta la mano desde su nota
        sing (lead, snapToHarmony (juce::jlimit (0, 127, padKey())), padChannel, fullVelocity, attack);
    }

    void readPad()
    {
        const auto y = params->ddspPadY;
        const auto* family = bank != nullptr ? familyOfPart (padPart()) : nullptr; // sin modelos cargados, callado
        if (y <= 0.0f || family == nullptr)
        {
            releasePad();
            return;
        }
        const auto range = PadHand::Range::fromOctaves ((int) params->padLow->load(), (int) params->padHigh->load());
        const auto note = (double) range.pitchOf (params->ddspPadX);
        const auto keyBefore = padKey();
        padNote = note;
        const auto starts = ! padOn;
        if (starts)
        {
            padOn = true;
            padPitch = note;
            padLevel = PadHand::levelDb (y);
            nextSyllable();
        }
        playPad (starts, keyBefore);
        isArticulating = false;
    }

    void playPad (bool starts, int keyBefore)
    {
        const auto key = juce::jlimit (0, 127, padKey());
        if (controls.harmony())
        {
            if (starts || key != keyBefore)
                singPad (starts);
            return;
        }
        if (starts)
        {
            startNote (key, padChannel, fullVelocity, false, noPart, syllableOf (key));
            return;
        }
        for (auto& i : instances)
            if (i.on && i.held && i.channel == padChannel)
            {
                i.key = key;
                if (controls.solfege != DdspControls::solfegeOff)
                    articulate (i, syllableOf (key), false);
            }
    }

    void releasePad()
    {
        if (! padOn)
            return;
        padOn = false; // el nivel se queda donde estaba: la suelta la hace Release
        if (controls.harmony())
            restoreHeld();
        else
            releaseIf ([] (const Instance& i) { return i.channel == padChannel; });
    }

    void smoothPad (int n) // la mano: 30 ms en altura y 20 ms en nivel
    {
        padPitch += (padNote - padPitch) * (1.0 - Ddsp::Math::expP (-n / (0.030 * rate)));
        padLevel += (PadHand::levelDb (params->ddspPadY) - padLevel) * (1.0 - Ddsp::Math::expP (-n / (0.020 * rate)));
    }

    bool followsPad (const Instance& i) const { return i.held && i.channel == padChannel && (! controls.harmony() || i.part == leader); }

    void leavePad (Instance& i) const // al soltarla o apagarla: se queda en la altura y el nivel que tenía
    {
        if (followsPad (i))
            settleOn (i, padPitch);
        i.padLevelAtRelease = padLevel;
    }

    double padGain (const Instance& i) const // dB
    {
        if (i.channel != padChannel)
            return 0.0;
        return i.held ? padLevel : i.padLevelAtRelease;
    }

    //==========================================================================
    // Teclas
    void removeHeld (int index)
    {
        for (int k = index + 1; k < numHeld; ++k)
            held[(size_t) (k - 1)] = held[(size_t) k];
        --numHeld;
    }

    int findHeld (int key, int channel) const // -1: no está pulsada
    {
        for (int k = 0; k < numHeld; ++k)
            if (held[(size_t) k].key == key && held[(size_t) k].channel == channel)
                return k;
        return -1;
    }

    void noteOn (int key, int channel, float velocity)
    {
        if (bank == nullptr)
            return;
        polyTouch[(size_t) key] = 0.0f;
        if (const auto repeated = findHeld (key, channel); repeated >= 0)
            removeHeld (repeated);
        const auto overlap = numHeld > 0;
        if (numHeld == (int) held.size())
            removeHeld (0);
        held[(size_t) numHeld] = { key, channel, velocity, true, ++serials };
        ++numHeld;
        monitor.velocity = velocity;
        nextSyllable (overlap && controls.slursNotes());

        if (controls.harmony())
        {
            if (singing == 0)
                singHeld (true);
        }
        else if (controls.polyMode == DdspControls::poly)
            playPoly (key, channel, velocity, overlap);
        else
            playMono (overlap, true);
        isArticulating = false;
    }

    void noteOff (int key, int channel)
    {
        const auto index = findHeld (key, channel);
        if (index < 0)
            return;
        if (pedal[(size_t) channel])
        {
            held[(size_t) index].down = false;
            return;
        }
        removeHeld (index);
        letGo (key, channel);
    }

    void letGo (int key, int channel)
    {
        if (controls.harmony())
        {
            if (singing == 0) // si no, manda el cantante arrastrado
                restoreHeld();
        }
        else if (controls.polyMode == DdspControls::poly)
            releaseIf ([key, channel] (const Instance& i) { return i.held && i.key == key && i.channel == channel; });
        else if (numHeld > 0)
            playMono (true, false);
        else
            releaseIf ([] (const Instance& i) { return i.channel != padChannel; });
    }

    void setPedal (int channel, bool down)
    {
        pedal[(size_t) channel] = down;
        if (down)
            return;
        for (int k = numHeld - 1; k >= 0; --k)
        {
            const auto h = held[(size_t) k];
            if (h.channel != channel || h.down)
                continue;
            removeHeld (k);
            letGo (h.key, h.channel);
        }
    }

    bool leads (const Held& a, const Held& b) const // según Priority
    {
        switch (controls.priority)
        {
            case DdspControls::lastKey:   return a.order > b.order;
            case DdspControls::lowestKey: return a.key < b.key;
            default:                      return a.key > b.key;
        }
    }

    int leadingKey() const
    {
        int best = 0;
        for (int k = 1; k < numHeld; ++k)
            if (leads (held[(size_t) k], held[(size_t) best]))
                best = k;
        return best;
    }

    bool glidesFromLast (bool overlap) const { return lastNote >= 0.0 && (! controls.glideOnlyLegato || overlap); }

    void playPoly (int key, int channel, float velocity, bool overlap)
    {
        // La misma tecla otra vez (con el pedal o en su caída): la anterior se apaga deprisa
        for (auto& i : instances)
            if (i.isNote() && i.key == key && i.channel == channel)
                fadeOut (i);
        startNote (key, channel, velocity, glidesFromLast (overlap), noPart, syllableOf (key));
        if (controls.satb())
            reassignParts();
    }

    // Mono y Legato: la nota que manda según Priority; se vuelve a la anterior al soltar
    void playMono (bool overlap, bool attack)
    {
        const auto h = held[(size_t) leadingKey()];
        auto sounding = false, same = true;
        for (const auto& i : instances)
        {
            if (! i.isHeldKey())
                continue;
            sounding = true;
            same = same && i.key == h.key && i.channel == h.channel;
        }
        if (sounding && overlap)
        {
            if (! same) // si no, la prioridad deja la que ya sonaba
                slurTo (h, attack);
            return;
        }
        for (auto& i : instances)
            if (i.isNote() && i.channel != padChannel)
                fadeOut (i);
        startNote (h.key, h.channel, h.velocity, glidesFromLast (overlap), noPart, syllableOf (h.key));
    }

    void slurTo (const Held& h, bool attack)
    {
        const auto syllable = syllableOf (h.key);
        if (syllable.isSilent)
        {
            releaseIf ([] (const Instance& i) { return i.isHeldKey(); });
            return;
        }
        const auto isLegato = controls.polyMode == DdspControls::legato;
        const auto restarts = isLegato ? controls.slurRestarts : attack;
        for (auto& i : instances)
        {
            if (! i.isHeldKey())
                continue;
            i.key = h.key;
            i.channel = h.channel;
            articulate (i, syllable, false);
            glideTo (i, targetNote (i));
            if (! restarts)
                continue;
            restartEnvelope (i, h.velocity);
            if (isLegato)
                i.decoder.reset();
        }
        lastNote = h.key;
    }

    void restartEnvelope (Instance& i, float velocity)
    {
        i.attackFrom = Ddsp::Math::dbToGain (envelope (i, i.age)); // desde donde esté: sin escalón
        i.age = 0.0;
        i.velocity = velocity;
        i.vibratoPhase = 0.0;
    }

    //==========================================================================
    // Reparto SATB
    const Ddsp::Family* familyOfPart (int part) const // -1: sin parte
    {
        const auto own = part >= 0 ? controls.partFamily[(size_t) part] : 0;
        return bank->get (own == 0 ? controls.family : own - 1);
    }

    int partFor (int key) const { return controls.partAssign == DdspControls::byRange ? partByRange (key) : partByOrder (key); }

    // By Range: el registro de centro más próximo
    int partByRange (int key) const
    {
        const auto note = (float) (key + 12 * controls.octave);
        int best = 0;
        auto shortest = 1.0e9f;
        for (int part = 0; part < numParts; ++part)
        {
            const auto* family = familyOfPart (part);
            if (family == nullptr)
                continue;
            const auto& r = family->regs[(size_t) partRegister (*family, part)];
            const auto distance = std::abs (note - 0.5f * (r.lo + r.hi));
            if (distance > shortest)
                continue;
            shortest = distance;
            best = part;
        }
        return best;
    }

    // Top Down: por su lugar entre las que suenan (aguda S, grave B, internas A y T)
    int partByOrder (int key) const
    {
        int above = 0, below = 0;
        for (int k = 0; k < numHeld; ++k)
        {
            above += held[(size_t) k].key > key ? 1 : 0;
            below += held[(size_t) k].key < key ? 1 : 0;
        }
        if (above == 0)
            return 0;
        if (below == 0)
            return numParts - 1;
        return juce::jmin (above, 2);
    }

    // Las notas de un acorde llegan de una en una: durante 50 ms, la que ya sonaba cambia de parte si la nueva la desplaza
    void reassignParts()
    {
        for (auto& i : instances)
        {
            if (! i.on || ! i.held || i.age >= chordWindow)
                continue;
            const auto part = partFor (i.key);
            if (part == i.part)
                continue;
            if (const auto* family = familyOfPart (part))
                changePart (i, part, *family);
        }
    }

    void changePart (Instance& i, int part, const Ddsp::Family& family)
    {
        i.part = part;
        i.family = &family;
        i.registerIndex = partRegister (family, part);
        castLayer (i);
        i.styleReady = false;
        i.decoder.reset();
        i.count = 0;
        settleOn (i, targetNote (i));
        firstFrames (i);
    }

    //==========================================================================
    // Notas e instancias
    static double unit (juce::uint64 a, juce::uint64 b) { return KoniRandom::unit (KoniRandom::key (a, b)); } // [-1, 1)
    static double unitPositive (juce::uint64 a, juce::uint64 b) { return 0.5 + 0.5 * unit (a, b); }           // [0, 1)

    //==========================================================================
    // Sílabas: Random Vowel, Consonant, Solfège y Lyrics. Con sus propias claves: apagados, los renders no cambian
    void forgetSyllable()
    {
        chosen = {};
        isArticulating = false;
        syllableDraws = 0;
        lastSyllableTime = -chordWindow;
        rewindScore();
    }

    // Al pulsar. Las teclas de un acorde comparten la sílaba. isSlurred: la nota continúa la anterior
    void nextSyllable (bool isSlurred = false)
    {
        isArticulating = true;
        const auto gap = time - lastSyllableTime;
        if (gap < chordWindow)
            return;
        if (controls.lyrics && controls.legatoHoldsSyllable && isSlurred)
        {
            isArticulating = false; // sigue lo que estaba cantando, en otra nota
            return;
        }
        Syllable fresh;
        if (controls.lyrics)
        {
            fresh = nextWritten();
        }
        else
        {
            fresh.vowel = nextVowel();
            fresh.consonant = nextConsonant();
        }
        fresh.gap = gap;
        chosen = fresh;
        lastSyllableTime = time;
        ++syllableDraws;
    }

    Syllable syllableOf (int key) const
    {
        const auto singsName = ! controls.lyrics && controls.solfege != DdspControls::solfegeOff;
        auto syllable = singsName ? solfegeOf (key) : chosen;
        syllable.isNew = isArticulating;
        syllable.isSilent = controls.lyrics && chosen.isSilent;
        if (isArticulating)
            return syllable;
        syllable.consonant = syllable.second = Ddsp::Speech::none;
        syllable.opening = noVowel;
        syllable.place = syllable.last = noSyllable;
        return syllable;
    }

    // La letra: lo que canta la tecla recién pulsada
    Syllable nextWritten()
    {
        constexpr juce::uint64 lyricsStream = 0x4c5952494353; // "LYRICS"
        const auto draw = [this] (int before, int count) { return drawOther (before, count, lyricsStream); };
        const auto passage = reader.next (*score, controls.lyricsReader, draw);
        if (passage.isHeld || passage.isOver)
        {
            Syllable vowelOnly;
            vowelOnly.vowel = score->at (passage.last).vowel;
            vowelOnly.isSilent = passage.isOver;
            return vowelOnly;
        }
        return writtenAt (passage.first, passage.last);
    }

    Syllable writtenAt (int place, int last) const // una sílaba de la partitura, y hasta dónde sigue la tecla
    {
        const auto& written = score->at (place);
        Syllable syllable;
        syllable.vowel = written.vowel;
        syllable.consonant = written.start;
        syllable.second = written.second;
        syllable.opening = written.opening;
        syllable.glide = written.glide;
        syllable.isSoft = written.isSoft;
        syllable.coda = written.coda;
        syllable.place = place;
        syllable.last = last;
        syllable.isNew = true;
        return syllable;
    }

    Syllable solfegeOf (int key) const
    {
        const auto isTonal = controls.solfege == DdspControls::solfegeTonal;
        const auto doNote = isTonal ? Ddsp::Solfege::doOf (controls.harmonyKey, controls.harmonyMinor) : 0;
        const auto degree = Ddsp::Solfege::degreeOf (key, doNote);
        const auto& name = Ddsp::Solfege::nameOf (degree);
        return { name.vowel, name.consonant, chosen.gap, degree, name.coda };
    }

    int nextVowel() const
    {
        constexpr int numVowels = 5; // a e i o u, sin "other"
        constexpr juce::uint64 vowelStream = 0x564f57454c; // "VOWEL"
        if (! controls.randomVowel)
            return noVowel;
        return drawOther (chosen.vowel != noVowel ? chosen.vowel : controls.colourFrom, numVowels, vowelStream);
    }

    int nextConsonant() const
    {
        using namespace Ddsp::Speech;
        constexpr int first = none + 1;
        constexpr juce::uint64 consonantStream = 0x434f4e53; // "CONS"
        if (controls.consonant == DdspControls::consonantOff)
            return none;
        if (controls.consonant == DdspControls::consonantRandom)
            return first + drawOther (chosen.consonant - first, numRandomConsonants, consonantStream);
        return first + controls.consonant - DdspControls::firstConsonant;
    }

    int drawOther (int before, int count, juce::uint64 stream) const // de 0 a count - 1, distinto de before
    {
        const auto excludes = before >= 0 && before < count;
        const auto others = excludes ? count - 1 : count;
        const auto draw = unitPositive (KoniRandom::key (seed, stream), syllableDraws);
        const auto picked = std::min ((int) (draw * others), others - 1);
        return excludes && picked >= before ? picked + 1 : picked;
    }

    void startNote (int key, int channel, float velocity, bool glide, int givenPart, const Syllable& syllable)
    {
        if (syllable.isSilent)
            return;
        auto part = givenPart;
        if (part == noPart && controls.satb())
            part = partFor (key);
        const auto* family = familyOfPart (part);
        if (family == nullptr)
            return; // la familia no está en los modelos cargados: silencio

        const auto wantedLayers = controls.layered() ? controls.ensembleSize : 1;
        const auto numLayers = makeRoom (wantedLayers, voiceLimit (channel));
        const auto serial = ++serials;
        const auto noteSeed = KoniRandom::key (seed, noteCounter, (juce::uint64) key);
        ++noteCounter;
        for (int layer = 0; layer < numLayers; ++layer)
        {
            auto* free = freeInstance();
            if (free == nullptr)
                return;
            auto& i = *free;
            i.key = key;
            i.channel = channel;
            i.layer = layer;
            i.part = part;
            i.family = family;
            i.serial = serial;
            i.velocity = velocity;
            begin (i, noteSeed);
            articulate (i, syllable, true);
            spreadLayer (i, wantedLayers);
            castLayer (i);
            placeLayer (i, wantedLayers);
            settleOn (i, targetNote (i));
            if (glide)
                glideFromLast (i);
            if (i.start <= 0.0)
                firstFrames (i);
        }
        lastNote = key;
    }

    int voiceLimit (int channel) const
    {
        if (controls.harmony())
            return std::max (numParts, controls.voices); // las cuatro partes, también en Mono y Legato
        if (controls.polyMode == DdspControls::poly)
            return controls.voices;
        return padOn && channel != padChannel ? 2 : 1; // el pad suena aparte de la tecla
    }

    // Hace sitio a una nota nueva y devuelve con cuántas capas puede entrar. Por encima del límite de voces se roba la soltada
    // más antigua y, si no hay, la más antigua. Por encima del tope de instancias, primero pierden capas las notas más antiguas
    // (cada una conserva la 0)
    int makeRoom (int wantedLayers, int maxNotes)
    {
        constexpr int maxSteals = 16;
        for (int k = 0; k < maxSteals && countNotes() >= maxNotes; ++k)
            stealNote();
        auto room = controls.maxInstances - countInstances();
        int dropped = 0;
        while (room < wantedLayers)
        {
            auto* extra = oldestExtraLayer();
            if (extra == nullptr)
                break;
            fadeOut (*extra);
            ++room;
            ++dropped;
        }
        if (room < 1)
        {
            stealNote();
            room = controls.maxInstances - countInstances();
        }
        const auto numLayers = juce::jlimit (1, wantedLayers, juce::jmax (1, room));
        monitor.dropped = dropped + wantedLayers - numLayers;
        return numLayers;
    }

    Instance* oldestExtraLayer() // de la nota más antigua, la última capa
    {
        Instance* oldest = nullptr;
        for (auto& i : instances)
        {
            if (! i.isNote() || i.layer == 0)
                continue;
            if (oldest == nullptr || i.serial < oldest->serial || (i.serial == oldest->serial && i.layer > oldest->layer))
                oldest = &i;
        }
        return oldest;
    }

    Instance* freeInstance() // si todas están ocupadas, la que se está apagando y lleva más tiempo
    {
        for (auto& i : instances)
            if (! i.on)
                return &i;
        Instance* oldest = nullptr;
        for (auto& i : instances)
            if (i.fast && (oldest == nullptr || i.serial < oldest->serial))
                oldest = &i;
        return oldest;
    }

    // Estado inicial de una capa ya identificada (tecla, parte, familia y número de capa)
    void begin (Instance& i, juce::uint64 noteSeed)
    {
        i.on = i.held = true;
        i.released = i.fast = false;
        i.seed = KoniRandom::key (noteSeed, (juce::uint64) i.layer);
        i.ownRegister = i.part >= 0 || controls.autoRegister;
        i.registerIndex = startRegister (i);
        i.age = i.offAge = i.attackFrom = 0.0;
        i.phase = 0.0;
        i.jitter = i.jitterTarget = 0.0;
        i.vibratoVar = 0.0;
        i.drift.init (KoniRandom::key (i.seed, 77u), 0.2, 5);
        std::fill (i.noise.begin(), i.noise.end(), 0.0f);
        i.randomState = (juce::uint32) (KoniRandom::key (i.seed, 5u) >> 32) | 1u;
        i.decoder.reset();
        i.styleReady = false;
        i.count = 0;
        i.quietFrames = 0;
        i.gesture.stop();
        i.group = {};
        i.reading = {};
        i.quickAttack = false;
        i.lfoPhase = controls.colourLfoGlobal ? 0.0 : unitPositive (i.seed, 10u);
        i.noteRandom = unitPositive (noteSeed, 11u);
    }

    int startRegister (const Instance& i) const
    {
        if (i.part >= 0)
            return partRegister (*i.family, i.part);
        if (controls.autoRegister)
            return i.family->autoRegister (i.key + 12 * controls.octave);
        return juce::jmin (controls.registerA, lastRegister (*i.family));
    }

    // Desplazamientos de la capa, sembrados por proyecto
    void spreadLayer (Instance& i, int layers) const
    {
        i.detune = i.start = i.vibratoPhase = i.colour = i.effort = i.loudness = 0.0;
        i.vibratoScale = 1.0;
        if (layers < 2)
            return;
        i.detune = controls.detune * unit (i.seed, 3u);
        if (i.layer > 0) // la primera capa, sin retraso
            i.start = controls.timing * unitPositive (i.seed, 4u);
        i.vibratoScale = 1.0 + 0.2 * controls.vibratoSpread * unit (i.seed, 5u);
        i.vibratoPhase = controls.vibratoSpread * unitPositive (i.seed, 6u);
        i.colour = 0.25 * controls.colourSpread * unit (i.seed, 7u);
        i.effort = 50.0 * controls.effortSpread * unit (i.seed, 8u);
        i.loudness = controls.loudnessSpread * unit (i.seed, 9u);
    }

    // Quién toca la capa (Cast): intérpretes anónimos del registro
    void castLayer (Instance& i) const
    {
        i.performerA = i.performerB = -1;
        if (! controls.layered() || controls.cast == DdspControls::castCharacter)
            return;
        const auto& performers = i.family->regs[(size_t) i.registerIndex].performers;
        const auto count = (int) performers.size();
        const auto pick = [&] (juce::uint64 stream) { return performers[(size_t) juce::jlimit (0, count - 1, (int) (unitPositive (i.seed, stream) * count))]; };
        if (controls.cast == DdspControls::castRoundRobin)
        {
            const auto turn = (juce::uint64) i.layer + noteCounter + KoniRandom::key (seed, 9u) % 64u;
            i.performerA = performers[(size_t) (turn % (juce::uint64) count)];
            return;
        }
        i.performerA = pick (1u);
        if (controls.cast == DdspControls::castBlend)
            i.performerB = pick (2u);
    }

    // Panorama de potencia constante. Las capas son incoherentes: con 1 / raíz (capas) la potencia no crece con Size
    void placeLayer (Instance& i, int layers)
    {
        auto pan = layers > 1 ? (-1.0 + 2.0 * i.layer / (layers - 1)) * controls.width : 0.0;
        if (i.part >= 0) // S a la izquierda, B a la derecha
            pan = juce::jlimit (-1.0, 1.0, 0.4 * pan + (-0.6 + 0.4 * i.part) * controls.width);
        double sine, cosine;
        Ddsp::Math::sinCos<false> ((pan + 1.0) / 8.0, sine, cosine);
        const auto norm = 1.0 / std::sqrt ((double) layers);
        i.gainL = cosine * norm;
        i.gainR = sine * norm;
        publishLayer (i, pan);
    }

    void publishLayer (const Instance& i, double pan)
    {
        if (i.layer >= Monitor::maxLayers)
            return;
        const auto& performers = i.family->regs[(size_t) i.registerIndex].performers;
        const auto placeOf = [&performers] (int performer)
        {
            const auto found = std::find (performers.begin(), performers.end(), performer);
            return performer < 0 || found == performers.end() ? -1 : (int) (found - performers.begin());
        };
        auto& shown = monitor.layer[(size_t) i.layer];
        shown.pan = (float) pan;
        shown.detune = (float) i.detune;
        shown.delay = (float) (1000.0 * i.start);
        shown.color = (float) i.colour;
        shown.effort = (float) i.effort;
        shown.loud = (float) i.loudness;
        shown.who = placeOf (i.performerA);
        shown.whoB = placeOf (i.performerB);
        monitor.layers = i.layer + 1;
    }

    int countNotes() const
    {
        std::array<juce::uint64, kMaxInstances> seen;
        int count = 0;
        for (const auto& i : instances)
        {
            if (! i.isNote() || std::find (seen.begin(), seen.begin() + count, i.serial) != seen.begin() + count)
                continue;
            seen[(size_t) count] = i.serial;
            ++count;
        }
        return count;
    }

    int countInstances() const { return (int) std::count_if (instances.begin(), instances.end(), [] (const Instance& i) { return i.isNote(); }); }

    void stealNote() // la soltada más antigua; si no hay, la más antigua
    {
        const Instance* victim = nullptr;
        for (const auto& i : instances)
        {
            if (! i.isNote())
                continue;
            if (victim == nullptr || (i.released && ! victim->released) || (i.released == victim->released && i.serial < victim->serial))
                victim = &i;
        }
        if (victim == nullptr)
            return;
        const auto serial = victim->serial;
        for (auto& i : instances)
            if (i.on && i.serial == serial)
                fadeOut (i);
    }

    template <typename Predicate> void releaseIf (Predicate matches)
    {
        for (auto& i : instances)
            if (i.on && matches (i))
                release (i);
    }

    void release (Instance& i)
    {
        if (i.held)
            leavePad (i);
        i.held = false;
        if (i.released)
            return;
        if (i.start > 0.0) // capa que aún no había entrado
        {
            i.on = false;
            return;
        }
        i.levelAtRelease = envelope (i, i.age);
        closeSyllable (i);
        i.released = true;
        i.offAge = 0.0;
    }

    void fadeOut (Instance& i)
    {
        if (i.start > 0.0)
        {
            i.on = false;
            return;
        }
        if (i.held)
            leavePad (i);
        i.fast = true;
        i.held = false;
        i.ramp = 0.0;
        i.fade = 1.0;
    }

    //==========================================================================
    // Altura (semitonos MIDI)
    double targetNote (const Instance& i) const
    {
        auto note = i.key + 12.0 * controls.octave + 12.0 * std::log2 (KoniTuning::ratio (i.key));
        if (controls.rangeGuard != DdspControls::guardFold)
            return note;
        // Fold Octave: a la octava más próxima dentro de lo entrenado
        const auto& r = i.family->regs[(size_t) i.registerIndex];
        while (note < r.lo - 0.5 && note + 12.0 <= r.hi + 0.5)
            note += 12.0;
        while (note > r.hi + 0.5 && note - 12.0 >= r.lo - 0.5)
            note -= 12.0;
        return note;
    }

    static bool isAudibleGlide (double semitones) { return std::abs (semitones) > 0.01; }

    static void settleOn (Instance& i, double note)
    {
        i.noteFrom = i.noteTo = note;
        i.glideAge = 0.0;
        i.gliding = false;
    }

    void glideTo (Instance& i, double note) const
    {
        i.noteFrom = glideNote (i, 0.0);
        i.noteTo = note;
        i.glideAge = 0.0;
        i.gliding = isAudibleGlide (i.noteTo - i.noteFrom);
    }

    void glideFromLast (Instance& i) const
    {
        if (controls.glide <= 0.0005f)
            return;
        const auto interval = lastNote - i.key;
        i.noteFrom = i.noteTo + interval;
        i.gliding = isAudibleGlide (interval);
    }

    double glideNote (const Instance& i, double ahead) const
    {
        if (followsPad (i))
            return padPitch;
        if (! i.gliding)
            return i.noteTo;
        constexpr double overshootFall = 0.06; // s
        const auto elapsed = i.glideAge + ahead;
        const auto duration = (double) controls.glide;
        const auto overshoot = 0.01 * controls.overshoot * (i.noteTo > i.noteFrom ? 1.0 : -1.0);
        const auto u = duration > 0.0005 ? elapsed / duration : 1.0;
        if (u < 1.0)
            return i.noteFrom + (i.noteTo - i.noteFrom) * u * u * (3.0 - 2.0 * u) + overshoot * u * u;
        return i.noteTo + overshoot * Ddsp::Math::expP (-(elapsed - duration) / overshootFall);
    }

    float touchOf (const Instance& i) const { return std::max (touch[(size_t) i.channel], polyTouch[(size_t) i.key]); }

    double vibratoAmount (double age) const // 0..1
    {
        const auto elapsed = age - controls.vibratoDelay;
        if (elapsed < 0.0)
            return 0.0;
        if (controls.vibratoFade < 0.001f)
            return 1.0;
        return std::min (1.0, elapsed / controls.vibratoFade);
    }

    double vibratoRate (const Instance& i) const { return controls.vibratoRate * i.vibratoScale * (1.0 + 0.15 * controls.vibratoRateVar * i.vibratoVar); }

    double vibratoSine (const Instance& i, double ahead) const
    {
        double sine, cosine;
        Ddsp::Math::sinCos<false> (i.vibratoPhase + vibratoRate (i) * ahead, sine, cosine);
        return sine;
    }

    double pitch (const Instance& i, double ahead) const
    {
        const auto age = i.age + ahead;
        auto cents = i.detune + controls.drift * 0.5 * i.drift.at (time + ahead);
        if (controls.scoop > 0.5f && age < controls.scoopTime)
        {
            const auto u = 1.0 - age / controls.scoopTime;
            cents -= controls.scoop * u * u;
        }
        const auto depth = controls.vibratoDepth + controls.wheelVibrato * params->modWheel.load() + controls.touchVibrato * touchOf (i);
        cents += depth * vibratoAmount (age) * vibratoSine (i, ahead);
        if (i.released && controls.fall > 0.5f)
        {
            const auto u = std::min (1.0, (i.offAge + ahead) / controls.fallTime);
            cents -= controls.fall * u * u * (3.0 - 2.0 * u);
        }
        cents += i.gesture.pitchCents (ahead);
        return glideNote (i, ahead) + params->pitchBend.load() + 0.01 * cents;
    }

    static double hertz (double note) { return 440.0 * Ddsp::Math::semitones (note - 69.0); }

    //==========================================================================
    // Sonoridad (dB respecto al pico)
    double attackOf (const Instance& i) const
    {
        constexpr double longestWithConsonant = 0.025; // más lento, la consonante no se oye
        return i.quickAttack ? std::min ((double) controls.attack, longestWithConsonant) : (double) controls.attack;
    }

    double envelope (const Instance& i, double age) const
    {
        if (i.released) // caída lineal en dB hasta el suelo
        {
            const auto u = (i.offAge + (age - i.age)) / controls.releaseTime;
            return u >= 1.0 ? kFloor : i.levelAtRelease + (kFloor - i.levelAtRelease) * u;
        }
        const auto attack = attackOf (i);
        if (age < attack) // subida lineal en amplitud
        {
            constexpr double dbPerNeper = 8.685889638065036;
            const auto amplitude = i.attackFrom + (1.0 - i.attackFrom) * age / attack;
            return std::max ((double) kFloor, dbPerNeper * Ddsp::Math::logP (std::max (1.0e-5, amplitude)));
        }
        constexpr double decayReach = 0.9932620530009145; // 1 - e^-5
        const auto u = std::min (1.0, (age - attack) / controls.decay);
        return controls.sustain * (1.0 - Ddsp::Math::expP (-5.0 * u)) / decayReach;
    }

    float expression (const Instance& i) const
    {
        switch (controls.expressionSource)
        {
            case DdspControls::expressionCc11:     return expressionPedal;
            case DdspControls::expressionCc2:      return breath;
            case DdspControls::expressionCc7:      return volume;
            case DdspControls::expressionTouch:    return touchOf (i);
            case DdspControls::expressionPressure: return touch[(size_t) i.channel];
            default:                               return 1.0f;
        }
    }

    bool hasExpression() const { return controls.expressionSource != DdspControls::expressionOff; }

    //==========================================================================
    // Estilo: registro o intérprete, color, técnica y esfuerzo -> vector de entrada del modelo

    // Otra familia en una parte SATB: la articulación por defecto de su modelo
    bool usesPanelArticulation (const Instance& i) const { return i.family->index == controls.family; }

    int blendRegister (const Instance& i) const { return juce::jmin (controls.registerB, lastRegister (*i.family)); }

    float registerBlend (const Instance& i) const // 0: solo su registro
    {
        const auto blends = ! i.ownRegister && controls.registerBlend > 0.0f && i.family->canBlend (i.registerIndex, blendRegister (i));
        return blends ? controls.registerBlend : 0.0f;
    }

    void computeStyle (Instance& i, double ahead)
    {
        const auto& family = *i.family;
        Style style {};
        addIdentity (i, style);

        const auto morph = colourMorph (i, ahead);
        slewTo (i.colourWeights, colourTarget (i, morph, ahead), ! i.styleReady);
        i.styleReady = true;
        const auto technique = techniqueWeights (i, ahead);
        const SlotWeights onlyFirst { { 1.0f } };
        addArticulation (family, isVoices (family) ? i.colourWeights : onlyFirst, isVoices (family) ? technique : i.colourWeights, style);

        if (family.singsPhones)
            addPhones (i, ahead, style);

        const auto effort = effortOf (i);
        addEffort (family, effort, style);
        i.decoder.setStyle (family, style, avx2);
        if (i.serial == shownNote)
        {
            publishStyle (style, morph, effort);
            monitor.vowel = controls.choosesVowel() ? i.vowel : noVowel;
            monitor.consonant = i.consonant;
            monitor.degree = i.degree;
            if (i.reading.place != noSyllable)
                monitor.syllable = i.reading.place;
        }
    }

    void addIdentity (const Instance& i, Style& style) const
    {
        const auto& family = *i.family;
        const auto blend = registerBlend (i);
        if (i.performerA >= 0)
            addPerformers (i, 1.0f - blend, style);
        else
            addCharacter (family.regs[(size_t) i.registerIndex], 1.0f - blend, style);
        if (blend > 0.0f)
            addCharacter (family.regs[(size_t) blendRegister (i)], blend, style);
    }

    static void addPerformers (const Instance& i, float weight, Style& style)
    {
        const auto& embeddings = i.family->performerTable;
        for (int k = 0; k < Ddsp::kZ; ++k)
        {
            auto value = embeddings[(size_t) (i.performerA * Ddsp::kZ + k)];
            if (i.performerB >= 0)
                value = 0.5f * (value + embeddings[(size_t) (i.performerB * Ddsp::kZ + k)]);
            style[(size_t) k] = weight * value;
        }
    }

    // Character: 0 el intérprete típico, 1 la media del registro, 2 el genérico
    void addCharacter (const Ddsp::Register& r, float weight, Style& style) const
    {
        const auto character = juce::jlimit (0.0f, 2.0f, controls.character);
        for (size_t k = 0; k < Ddsp::kZ; ++k)
        {
            const auto value = character <= 1.0f ? r.medoid[k] + (r.centroid[k] - r.medoid[k]) * character
                                                 : r.centroid[k] + (r.type[k] - r.centroid[k]) * (character - 1.0f);
            style[k] += weight * value;
        }
    }

    double colourModulation (const Instance& i, double ahead) const
    {
        switch (controls.colourSource)
        {
            case DdspControls::colourLfo:
            {
                double sine, cosine;
                const auto clock = controls.colourLfoGlobal ? time + ahead : i.age + ahead;
                Ddsp::Math::sinCos<false> (controls.colourRate * clock + i.lfoPhase, sine, cosine);
                return sine;
            }
            case DdspControls::colourWheel:    return params->modWheel.load();
            case DdspControls::colourTouch:    return touchOf (i);
            case DdspControls::colourVelocity: return (i.velocity - 1.0) / 126.0;
            case DdspControls::colourRandom:   return i.noteRandom;
            default:                           return 0.0;
        }
    }

    float colourMorph (const Instance& i, double ahead) const
    {
        return (float) juce::jlimit (0.0, 1.0, controls.colourMorph + controls.colourDepth * colourModulation (i, ahead) + i.colour);
    }

    // Color: vocal (Voices) o técnica (instrumentos)
    SlotWeights colourTarget (const Instance& i, float morph, double ahead) const
    {
        SlotWeights weights {};
        if (controls.choosesVowel() && i.vowel != noVowel && isVoices (*i.family))
        {
            weights[(size_t) i.vowel] = 1.0f;
            return weights;
        }
        if (! usesPanelArticulation (i))
        {
            weights[0] = 1.0f;
            return weights;
        }
        const auto& family = *i.family;
        const auto slots = isVoices (family) ? family.vowels.size() : family.techniques.size();
        weights[(size_t) juce::jlimit (0, slots - 1, controls.colourFrom)] += 1.0f - morph;
        weights[(size_t) juce::jlimit (0, slots - 1, controls.colourTo)] += morph;
        if (controls.colourKeyTrack == 0.0f)
            return weights;
        // Key Track: hacia la opción 1 al subir desde el centro de la tesitura
        const auto& r = family.regs[(size_t) i.registerIndex];
        const auto pull = (float) juce::jlimit (0.0, 1.0, controls.colourKeyTrack * (glideNote (i, ahead) - 0.5 * (r.lo + r.hi)) / 12.0);
        for (auto& weight : weights)
            weight *= 1.0f - pull;
        weights[0] += pull;
        return weights;
    }

    SlotWeights techniqueWeights (const Instance& i, double ahead) const // solo la usa Voices
    {
        SlotWeights weights {};
        const auto& family = *i.family;
        if (! isVoices (family) || ! usesPanelArticulation (i))
        {
            weights[0] = 1.0f;
            return weights;
        }
        const auto age = i.age + ahead;
        auto blend = controls.techBlend;
        if (controls.onsetTech > 0.0f && age < controls.onsetTime)
            blend += controls.onsetTech * (float) (1.0 - age / controls.onsetTime);
        if (i.released && controls.releaseTech > 0.0f)
            blend += controls.releaseTech * (float) std::min (1.0, (i.offAge + ahead) / controls.releaseTime);
        blend = juce::jlimit (0.0f, 1.0f, blend);
        const auto last = family.techniques.size() - 1;
        weights[(size_t) juce::jlimit (0, last, controls.techA)] += 1.0f - blend;
        weights[(size_t) juce::jlimit (0, last, controls.techB)] += blend;
        return weights;
    }

    void slewTo (SlotWeights& weights, const SlotWeights& target, bool jump) const
    {
        const auto step = jump || controls.colourSlew < 0.001f ? 1.0f : (float) (1.0 - Ddsp::Math::expP (-Ddsp::kFrameSeconds / controls.colourSlew));
        for (size_t k = 0; k < weights.size(); ++k)
            weights[k] += step * (target[k] - weights[k]);
    }

    static void addArticulation (const Ddsp::Family& family, const SlotWeights& vowel, const SlotWeights& technique, Style& style)
    {
        for (int slot = 0; slot < Ddsp::kSlots; ++slot)
        {
            for (int k = 0; k < Ddsp::kVowel; ++k)
                style[(size_t) (Ddsp::kVowelStart + k)] += vowel[(size_t) slot] * family.vowelTable[(size_t) (slot * Ddsp::kVowel + k)];
            for (int k = 0; k < Ddsp::kTech; ++k)
                style[(size_t) (Ddsp::kTechStart + k)] += technique[(size_t) slot] * family.techniqueTable[(size_t) (slot * Ddsp::kTech + k)];
        }
    }

    // Modelos que cantan los fonemas: la consonante ocupa el sitio de la vocal, y al final de cada fonema se avisa del siguiente
    void addPhones (const Instance& i, double ahead, Style& style) const
    {
        const auto& family = *i.family;
        const auto phase = i.gesture.isActive() ? i.gesture.phaseAt (ahead) : Ddsp::Speech::Gesture::Phase {};
        const auto& phone = Ddsp::Speech::phoneOf (i.gesture.current());
        const auto row = i.gesture.isSoftened() ? phone.softRow : phone.row;
        if (phase.isClosed)
        {
            const auto share = (float) i.gesture.share();
            for (int k = 0; k < Ddsp::kVowel; ++k)
            {
                auto& value = style[(size_t) (Ddsp::kVowelStart + k)];
                value += share * (family.phoneTable[(size_t) (row * Ddsp::kVowel + k)] - value);
            }
        }

        const auto opensSoon = phase.isClosed && phase.untilOpen < Ddsp::Speech::nextPhoneSeconds;
        const auto hasSecond = i.group.isPending && i.group.consonant != Ddsp::Speech::none;
        if (opensSoon && ! hasSecond)
        {
            for (int slot = 0; slot < Ddsp::kSlots; ++slot)
                addNext (family, slot, i.colourWeights[(size_t) slot], style);
            return;
        }
        auto next = Ddsp::Speech::unknownPhone;
        if (phase.isBefore)
            next = row;
        else if (opensSoon)
            next = Ddsp::Speech::phoneOf (i.group.consonant).row;
        addNext (family, next, 1.0f, style);
    }

    static void addNext (const Ddsp::Family& family, int row, float weight, Style& style)
    {
        for (int k = 0; k < Ddsp::kNext; ++k)
            style[(size_t) (Ddsp::kNextStart + k)] += weight * family.nextTable[(size_t) (row * Ddsp::kNext + k)];
    }

    // dB que la consonante quita a lo que oye la red; 0 si no la canta ella
    static double phoneLevel (const Instance& i, double ahead)
    {
        if (! i.family->singsPhones || ! i.gesture.isActive())
            return 0.0;
        return i.gesture.share() * Ddsp::Speech::phoneLevelDb (i.gesture.current(), i.gesture.phaseAt (ahead));
    }

    float effortOf (const Instance& i) const // -1 piano .. 1 forte
    {
        auto effort = (usesPanelArticulation (i) ? controls.effort : 0.0f) + controls.velocityEffort * (float) (i.velocity - 64.0) / 63.0f
                    + controls.touchEffort * touchOf (i) + (float) i.effort;
        if (hasExpression())
            effort += controls.expressionEffort * expression (i);
        return juce::jlimit (-1.0f, 1.0f, 0.01f * effort);
    }

    static void addEffort (const Ddsp::Family& family, float effort, Style& style)
    {
        const auto row = effort < 0.0f ? 1 : 2; // de effortTable: 0 sin especificar (o mezzo), 1 piano, 2 forte
        const auto amount = std::abs (effort);
        for (int k = 0; k < Ddsp::kEffort; ++k)
            style[(size_t) (Ddsp::kEffortStart + k)] = (1.0f - amount) * family.effortTable[(size_t) k] + amount * family.effortTable[(size_t) (row * Ddsp::kEffort + k)];
    }

    void publishStyle (const Style& style, float morph, float effort)
    {
        monitor.morph = morph;
        monitor.effort = 100.0f * effort;
        for (size_t k = 0; k < style.size(); ++k)
            monitor.style[k] = style[k];
    }

    //==========================================================================
    // Trama

    // Lo que el modelo oye en el pico a velocidad 127 (dB). Con Level en su defecto (-15 dB), el p95 de lo entrenado en el
    // registro: cada registro se grabó a un nivel distinto (de -14 dB las sopranos a -22 dB el violín)
    double referenceLoudness (const Instance& i) const
    {
        const auto& registers = i.family->regs;
        auto top = registers[(size_t) i.registerIndex].top;
        if (const auto blend = registerBlend (i); blend > 0.0f)
            top += blend * (registers[(size_t) blendRegister (i)].top - top);
        return juce::jmin (0.0, (double) top + controls.level + 15.0);
    }

    double loudness (const Instance& i, double reference, double level, double ahead) const
    {
        const auto velocityLoss = controls.velocityLoudness * (1.0 - (i.velocity - 1.0) / 126.0);
        const auto expressionLoss = hasExpression() ? controls.expressionDepth * (1.0 - expression (i)) : 0.0;
        const auto vibrato = controls.vibratoLoudness * vibratoAmount (i.age + ahead) * vibratoSine (i, ahead);
        return reference + level - velocityLoss - expressionLoss + vibrato + i.loudness + padGain (i);
    }

    float partLevel (const Instance& i) const { return i.part >= 0 ? controls.partLevel[(size_t) i.part] : 0.0f; }

    // Calcula la trama del instante age + ahead en amplitudeB y filterB
    void computeFrame (Instance& i, double ahead)
    {
        const auto& family = *i.family;
        if (! i.ownRegister)
            i.registerIndex = juce::jmin (controls.registerA, lastRegister (family));
        if (i.layer == 0)
            shownNote = i.serial;
        computeStyle (i, ahead);

        const auto age = i.age + ahead;
        const auto rampedAttack = ! i.released && controls.attack < Ddsp::kFrameSeconds && age < controls.attack;
        const auto level = rampedAttack ? 0.0 : envelope (i, age); // la subida la da i.ramp
        const auto isOff = level <= kFloor + 0.01;
        const auto reference = referenceLoudness (i);
        const auto wanted = loudness (i, reference, level, ahead);
        const auto heard = juce::jlimit ((double) kModelFloor, 0.0, reference + controls.timbreFollow * (wanted - reference));
        const auto gain = isOff ? 0.0 : Ddsp::Math::dbToGain (wanted - heard + partLevel (i));
        const auto f0 = juce::jlimit (16.0, 12000.0, hertz (pitch (i, ahead)));

        const auto sung = std::max ((double) kModelFloor, heard + phoneLevel (i, ahead));

        if (native)
            decode<true> (i, f0, sung, gain);
        else
            decode<false> (i, f0, sung, gain);
        i.quietFrames = isOff ? i.quietFrames + 1 : 0;
        if (i.serial == shownNote)
            publishFrame (i, f0, heard, wanted);
    }

    void publishFrame (const Instance& i, double f0, double heard, double wanted)
    {
        monitor.f0 = (float) f0;
        monitor.db = (float) heard;
        monitor.gain = (float) wanted;
        monitor.family = i.family->index;
        monitor.reg = i.registerIndex;
        for (size_t k = 0; k < i.decoder.activity.size(); ++k)
            monitor.activity[k] = i.decoder.activity[k];
        monitor.expr = expression (i);
        monitor.touch = touchOf (i);
        monitor.frames.fetch_add (1, std::memory_order_relaxed);
    }

    // Red -> amplitudes de armónicos (con Tone) y FIR del ruido. Salida de la red: amplitud, 80 armónicos y 65 bandas
    template <bool nativeMode> void decode (Instance& i, double f0, double heard, double gain)
    {
        alignas (32) float out[Ddsp::kOut];
        i.decoder.step<nativeMode> (*i.family, f0, heard, avx2, out);

        const auto amplitude = Ddsp::Math::expSigmoid<nativeMode> (out[0]);
        const auto limit = 0.5 * std::min (rate, Ddsp::kModelFs);
        std::array<double, Ddsp::kHarm> harmonics {};
        double sum = 0.0;
        int count = 0;
        while (count < Ddsp::kHarm && f0 * (count + 1) < limit)
        {
            harmonics[(size_t) count] = Ddsp::Math::expSigmoid<nativeMode> (out[1 + count]);
            sum += harmonics[(size_t) count];
            ++count;
        }
        const auto norm = amplitude / std::max (sum, 1.0e-7);
        for (auto& value : harmonics)
            value *= norm;
        if (changesTone())
            count = applyTone (harmonics, count);

        const auto shown = i.serial == shownNote;
        for (size_t k = 0; k < harmonics.size(); ++k)
        {
            i.amplitudeB[k] = harmonics[k] * gain;
            if (shown)
                monitor.harm[k].store ((float) harmonics[k], std::memory_order_relaxed);
        }
        buildNoiseFilter<nativeMode> (i, out + 1 + Ddsp::kHarm, gain * Ddsp::Math::dbToGain (controls.noise), shown);
        if (! std::isfinite (sum) || ! std::isfinite (amplitude)) // un fichero raro no puede dejar NaN en la cadena
        {
            i.amplitudeB.fill (0.0);
            std::fill (i.filterB.begin(), i.filterB.end(), 0.0f);
            i.decoder.reset();
        }
        i.count = std::max (i.count, count);
        i.nextCount = count;
    }

    bool changesTone() const { return std::abs (controls.formant) > 0.05f || std::abs (controls.bright) > 0.01f || controls.harmonics < Ddsp::kHarm; }

    // Formant: la envolvente de los armónicos se lee en k / 2^(st/12) (interpolada en dB). Bright: dB por octava desde el
    // fundamental. La potencia se conserva: cambia el color, no el nivel. Harmonics recorta después. Devuelve los que quedan
    int applyTone (std::array<double, Ddsp::kHarm>& harmonics, int count) const
    {
        using namespace Ddsp;
        constexpr double nepersPerDbOctave = 0.16609640474436813; // ln10 / 20 / ln2
        const auto shift = Math::semitones (-controls.formant);
        const auto source = harmonics;
        double powerBefore = 1.0e-20, powerAfter = 1.0e-20;
        harmonics.fill (0.0);
        for (int k = 0; k < count; ++k)
        {
            powerBefore += source[(size_t) k] * source[(size_t) k];
            const auto position = juce::jlimit (0.0, count - 1.0, (k + 1) * shift - 1.0);
            const auto below = std::min ((int) position, count - 1);
            const auto above = std::min (below + 1, count - 1);
            const auto logBelow = Math::logP (source[(size_t) below] + 1.0e-12);
            const auto logAbove = Math::logP (source[(size_t) above] + 1.0e-12);
            const auto value = Math::expP (logBelow + (logAbove - logBelow) * (position - below) + controls.bright * nepersPerDbOctave * Math::logP (k + 1.0));
            harmonics[(size_t) k] = value;
            powerAfter += value * value;
        }
        const auto normalise = std::sqrt (powerBefore / powerAfter);
        const auto kept = std::min (count, controls.harmonics);
        for (int k = 0; k < kHarm; ++k)
            harmonics[(size_t) k] = k < kept ? harmonics[(size_t) k] * normalise : 0.0;
        return kept;
    }

    template <bool nativeMode> void buildNoiseFilter (Instance& i, const float* bands, double gain, bool shown)
    {
        std::fill (i.filterB.begin(), i.filterB.end(), 0.0f);
        for (int band = 0; band < Ddsp::kBands; ++band)
        {
            const auto magnitude = Ddsp::Math::expSigmoid<nativeMode> (bands[band] - 5.0);
            if (shown)
                monitor.noise[(size_t) band].store ((float) magnitude, std::memory_order_relaxed);
            const auto weight = (float) (magnitude * gain);
            const auto* row = cosines.data() + (size_t) (band * taps);
            for (int n = 0; n < taps; ++n)
                i.filterB[(size_t) n] += weight * row[n];
        }
    }

    void advanceFrame (Instance& i, double ahead)
    {
        i.amplitudeA = i.amplitudeB;
        std::swap (i.filterA, i.filterB);
        i.count = i.nextCount;
        computeFrame (i, ahead);
        for (size_t k = 0; k < i.amplitudeStep.size(); ++k)
            i.amplitudeStep[k] = i.amplitudeB[k] - i.amplitudeA[k];
    }

    double entryRamp (const Instance& i) const // s
    {
        constexpr double phoneEntry = 0.012; // la red empieza la consonante ya sonando: sin rampa haría un chasquido
        if (isShaped (i))
            return 0.0; // el gesto tiene su propia entrada
        if (controls.attack < Ddsp::kFrameSeconds)
            return controls.attack;
        return i.gesture.isActive() ? phoneEntry : 0.0;
    }

    void firstFrames (Instance& i)
    {
        i.position = 0.0;
        i.count = i.nextCount = 0;
        i.ramp = entryRamp (i);
        const auto slot = freeSlot (i);
        computeFrame (i, 0.0);
        advanceFrame (i, (1.0 - slot) * Ddsp::kFrameSeconds);
        if (slot > 0.0)
            startAt (i, slot);
        i.increment = hertz (pitch (i, 0.0)) / rate;
    }

    // Primer tramo más corto: se empieza en slot con la recta que pasa por A en slot y por B en 1
    void startAt (Instance& i, double slot) const
    {
        const auto stretch = 1.0 / (1.0 - slot);
        for (size_t k = 0; k < i.amplitudeStep.size(); ++k)
        {
            i.amplitudeStep[k] *= stretch;
            i.amplitudeA[k] = i.amplitudeB[k] - i.amplitudeStep[k];
        }
        for (size_t n = 0; n < i.filterA.size(); ++n)
            i.filterA[n] = i.filterB[n] - (i.filterB[n] - i.filterA[n]) * (float) stretch;
        i.position = slot * frameLength;
    }

    // Reparto del cálculo: sin él, las voces de un acorde simultáneo calculan su trama en el mismo bloque cada 20 ms (8 notas,
    // 48 kHz: p99 de 3,8 ms, más que un buffer de 128 muestras). Cada instancia empieza en el dieciseisavo de trama más
    // alejado de las que ya suenan. Solo depende de lo que suena (reproducible); una nota sola empieza en 0, sin cambio
    double freeSlot (const Instance& self) const
    {
        constexpr int slots = 16;
        double best = 0.0, longest = -1.0;
        for (int k = 0; k < slots; ++k)
        {
            const auto slot = k / (double) slots;
            const auto distance = distanceToOthers (self, slot);
            if (distance <= longest + 1.0e-9)
                continue;
            longest = distance;
            best = slot;
        }
        return best;
    }

    double distanceToOthers (const Instance& self, double slot) const // en tramas, dando la vuelta: 0..0,5; 1 si está sola
    {
        auto nearest = 1.0;
        for (const auto& other : instances)
        {
            if (&other == &self || ! other.on || other.start > 0.0)
                continue;
            const auto distance = std::abs (slot - std::min (1.0, other.position / frameLength));
            nearest = std::min (nearest, std::min (distance, 1.0 - distance));
        }
        return nearest;
    }

    //==========================================================================
    // Audio, en bloques de n <= 16 muestras
    struct Block
    {
        alignas (32) double frameFraction[kBlock]; // 0 en la trama A, 1 en la B
        alignas (32) double sine[kBlock], twiceCosine[kBlock], harmonics[kBlock];
        alignas (32) float noise[kBlock];
        float consonant[kBlock] = {};              // su ruido
        bool startsCycle = false;
    };

    void renderInstance (Instance& i, float* left, float* right, int n)
    {
        if (i.start > 0.0 && ! enterDelayed (i, n))
            return;
        if (i.position >= frameLength && ! nextFrame (i))
            return;
        Block block;
        renderHarmonics (i, block, n);
        renderNoise (i, block, n);
        if (isShaped (i))
            articulateBlock (i, block, n);
        mixInstance (i, block, left, right, n);
        if (i.fast && i.fade <= 0.0)
            i.on = false;
        else
            advanceClocks (i, n, block.startsCycle);
    }

    bool enterDelayed (Instance& i, int n) // capa retrasada (Timing), con paso de 16 muestras
    {
        i.start -= n / rate;
        if (i.start > 0.0)
            return false;
        i.start = 0.0;
        firstFrames (i);
        return true;
    }

    bool nextFrame (Instance& i) // falso: la nota ha terminado
    {
        i.position -= frameLength;
        if (i.quietFrames >= 2)
        {
            i.on = false;
            return false;
        }
        advanceFrame (i, Ddsp::kFrameSeconds - i.position / rate);
        return true;
    }

    void renderHarmonics (Instance& i, Block& block, int n) const
    {
        const auto endIncrement = std::min (0.49, hertz (pitch (i, n / rate) + 0.01 * controls.jitter * i.jitter) / rate);
        const auto step = (endIncrement - i.increment) / n;
        const auto inverseFrame = 1.0 / frameLength;
        for (int k = 0; k < kBlock; ++k)
        {
            if (k < n)
            {
                i.increment += step;
                i.phase += i.increment;
                if (i.phase >= 1.0)
                {
                    i.phase -= 1.0;
                    block.startsCycle = true;
                }
            }
            double sine, cosine;
            if (native)
                Ddsp::Math::sinCos<true> (i.phase, sine, cosine);
            else
                Ddsp::Math::sinCos<false> (i.phase, sine, cosine);
            block.sine[k] = sine;
            block.twiceCosine[k] = 2.0 * cosine;
            block.frameFraction[k] = std::min (1.0, (i.position + k) * inverseFrame);
        }
        // Ningún armónico sobre Nyquist aunque la altura suba dentro de la trama
        const auto belowNyquist = (int) (0.5 / std::max (i.increment, 1.0e-6));
        const auto count = std::min (std::max (i.count, i.nextCount), belowNyquist);
        if (! isShaped (i))
        {
            Ddsp::oscBank (avx2, i.amplitudeA.data(), i.amplitudeStep.data(), count, block.frameFraction, block.twiceCosine, block.harmonics);
            return;
        }
        prepareSegment (i);
        alignas (32) double segmentFraction[kBlock];
        for (int k = 0; k < kBlock; ++k)
            segmentFraction[k] = std::min (1.0, (i.position + k - i.segment.start) / (i.segment.end - i.segment.start));
        Ddsp::oscBank (avx2, i.segment.amplitude.data(), i.segment.step.data(), count, segmentFraction, block.twiceCosine, block.harmonics);
    }

    // Ruido blanco uniforme por el FIR interpolado entre las dos tramas (un valor por bloque)
    void renderNoise (Instance& i, Block& block, int n)
    {
        auto* history = i.noise.data();
        auto* input = history + taps - 1;
        for (int k = 0; k < kBlock; ++k)
            input[k] = k < n ? (float) i.nextRandom() : 0.0f;
        const auto middle = (float) block.frameFraction[n / 2];
        for (size_t t = 0; t < filterNow.size(); ++t)
            filterNow[t] = i.filterA[t] + (i.filterB[t] - i.filterA[t]) * middle;
        Ddsp::fir (avx2, filterNow.data(), taps, input, block.noise);
        if (isShaped (i) && i.gesture.needsNoise())
            renderConsonantNoise (i, input, block, n);
        std::memmove (history, history + n, (size_t) (taps - 1) * sizeof (float)); // historial para el bloque siguiente
    }

    //==========================================================================
    // Consonantes

    // La consonante se hace dando forma a la vocal de la red. Falso si el modelo canta los fonemas: la hace él
    static bool isShaped (const Instance& i) { return i.gesture.isActive() && ! i.family->singsPhones; }

    // Una sílaba nueva en la instancia. afterSilence: la nota empieza; si no, la voz ya sonaba
    void articulate (Instance& i, const Syllable& syllable, bool afterSilence)
    {
        const auto keepsSinging = controls.lyrics && ! syllable.isNew && ! afterSilence; // otra nota para lo que ya canta
        if (keepsSinging)
            return;
        i.vowel = syllable.opening != noVowel ? syllable.opening : syllable.vowel;
        i.degree = syllable.degree;
        i.coda = syllable.coda;
        i.glide = syllable.glide;
        const auto repeatsChord = ! afterSilence && ! i.gesture.isClosing() && i.gesture.isStarting (chordWindow);
        if (repeatsChord)
            return;
        i.reading = { syllable.place, syllable.last, controls.syllableSeconds, false };
        const auto hasGroup = syllable.opening != noVowel || syllable.second != Ddsp::Speech::none;
        i.group = { groupSeconds, syllable.second, syllable.vowel, hasGroup };
        speak (i, syllable.consonant, syllable.gap, afterSilence, i.gesture.isClosing(), syllable.isSoft);
        if (i.family->singsPhones && i.consonant != Ddsp::Speech::none)
            i.group.wait = groupWait (i);
    }

    // La red necesita el primer sonido entero: el segundo entra justo antes de que se abra, y una vocal breve, tras ella
    static double groupWait (const Instance& i)
    {
        constexpr double overlap = 0.002; // s: aún cerrada, para pasar de una consonante a otra sin vocal en medio
        const auto left = i.gesture.secondsLeft();
        return i.group.consonant != Ddsp::Speech::none ? std::max (0.0, left - overlap) : left + groupSeconds;
    }

    bool isSpoken (const Instance& i, int consonant) const { return consonant != Ddsp::Speech::none && controls.consonantAmount > 0.0f && isVoices (*i.family); }

    // Empieza una consonante. followsClosed: la boca sigue cerrada por la anterior. isSoft: b, d o g entre vocales
    void speak (Instance& i, int consonant, double gap, bool afterSilence, bool followsClosed, bool isSoft = false)
    {
        const auto isHeard = isSpoken (i, consonant);
        i.consonant = isHeard ? consonant : (int) Ddsp::Speech::none;
        i.quickAttack = i.quickAttack || isHeard; // sin consonante nueva, el Attack en marcha no cambia
        if (! isHeard)
        {
            if (i.gesture.isClosing())
                i.gesture.openCoda();
            return;
        }
        constexpr double entryLevel = 0.44; // la voz entra con Attack ya empezado [E]
        if (afterSilence)
            i.attackFrom = entryLevel;
        const auto phoneTiming = Ddsp::Speech::phoneTiming (consonant);
        const auto* ownTiming = i.family->singsPhones ? &phoneTiming : nullptr;
        i.gesture.start (consonant, afterSilence, gap, controls.consonantAmount, followsClosed, isSoft, ownTiming);
        if (followsClosed)
            holdSegment (i);
        else
            i.segment.isReady = false;
    }

    static void holdSegment (Instance& i) // el tramo siguiente sale de los armónicos de ahora: sin salto entre dos consonantes
    {
        auto& segment = i.segment;
        if (! segment.isReady)
            return;
        const auto share = juce::jlimit (0.0, 1.0, (i.position - segment.start) / std::max (1.0e-9, segment.end - segment.start));
        for (size_t k = 0; k < segment.step.size(); ++k)
        {
            segment.amplitude[k] += segment.step[k] * share;
            segment.step[k] = 0.0;
        }
        segment.start = segment.end = i.position;
    }

    // El final de la sílaba, al soltar o al llegar la siguiente: la l de sol, la u de mau. Falso si aún está en su consonante inicial:
    // una nota tan corta acaba sin él
    bool closeSyllable (Instance& i, double speed = 1.0)
    {
        if (i.glide != noVowel)
            i.vowel = i.glide;
        if (! isSpoken (i, i.coda))
            return true;
        const auto isBusy = controls.lyrics ? ! i.gesture.isSettled() || i.gesture.isClosing() : i.gesture.isActive();
        if (isBusy)
            return false;
        const auto phoneTiming = Ddsp::Speech::phoneTiming (i.coda);
        i.gesture.startCoda (i.coda, controls.consonantAmount, speed, i.family->singsPhones ? &phoneTiming : nullptr);
        i.segment.isReady = false;
        return true;
    }

    void advanceGroup (Instance& i, double seconds) // la r de tra, la a de qua
    {
        i.group.wait -= seconds;
        if (i.group.wait > 0.0)
            return;
        i.group.isPending = false;
        i.vowel = i.group.vowel;
        if (i.group.consonant == Ddsp::Speech::none || i.released)
            return;
        const auto isStillClosed = i.gesture.isActive() && ! i.gesture.isReleased();
        speak (i, i.group.consonant, groupSeconds, false, isStillClosed);
    }

    // Una palabra o una frase con la tecla mantenida: cada sílaba se cierra a tiempo y da paso a la siguiente. La última se queda
    void advanceReading (Instance& i, double seconds)
    {
        constexpr double glideSeconds = 0.09, longestShare = 0.45; // lo que ocupa el final, como mucho, de la sílaba [E]
        auto& reading = i.reading;
        reading.untilNext -= seconds;
        const auto codaSeconds = i.coda != Ddsp::Speech::none ? Ddsp::Speech::Gesture::codaLength (i.coda) : 0.0;
        const auto wanted = std::max (codaSeconds, i.glide != noVowel ? glideSeconds : 0.0);
        const auto available = std::min (wanted, longestShare * controls.syllableSeconds);
        if (! reading.isClosed && wanted > 0.0 && reading.untilNext <= available)
            reading.isClosed = closeSyllable (i, available / wanted);
        if (reading.untilNext > 0.0)
            return;
        auto syllable = writtenAt (reading.place + 1, reading.last);
        syllable.gap = controls.syllableSeconds;
        articulate (i, syllable, false);
    }

    double tractScale (const Instance& i) const // Formant también lo cambia
    {
        return Ddsp::Speech::tractScale (i.registerIndex) * Ddsp::Math::semitones (controls.formant);
    }

    Ddsp::Speech::Formants vowelFormants (const Instance& i) const
    {
        auto formants = Ddsp::Speech::vowelFormants (i.registerIndex, i.colourWeights);
        for (auto& formant : formants)
            formant *= Ddsp::Math::semitones (controls.formant);
        return formants;
    }

    // RMS de los armónicos en el pico de la nota, antes de que la red llegue a él: la red da lo pedido -0,6 dB (medido en las
    // cinco vocales y registros: desviación típica de 0,8 dB)
    double voiceRms (const Instance& i) const
    {
        constexpr double measuredOffset = -0.6;
        return Ddsp::Math::dbToGain (loudness (i, referenceLoudness (i), 0.0, 0.0) + partLevel (i) + measuredOffset);
    }

    // Tramos de 5 ms, cuatro por trama de la red: cada uno empieza donde acabó el anterior
    void prepareSegment (Instance& i) const
    {
        constexpr double segmentsPerFrame = 4.0;
        auto& segment = i.segment;
        const auto isInside = segment.isReady && i.position >= segment.start && i.position < segment.end;
        if (isInside)
            return;
        const auto length = frameLength / segmentsPerFrame;
        std::array<double, Ddsp::kHarm> first;
        if (segment.isReady)
            for (size_t k = 0; k < first.size(); ++k)
                first[k] = segment.amplitude[k] + segment.step[k];
        else
            first = articulatedHarmonics (i, i.position);
        segment.start = i.position;
        segment.end = std::min (frameLength, length * (std::floor (i.position / length + 1.0e-6) + 1.0));
        const auto last = articulatedHarmonics (i, segment.end);
        for (size_t k = 0; k < first.size(); ++k)
            segment.step[k] = last[k] - first[k];
        segment.amplitude = first;
        segment.isReady = true;
    }

    std::array<double, Ddsp::kHarm> articulatedHarmonics (const Instance& i, double position) const
    {
        std::array<double, Ddsp::kHarm> harmonics;
        for (size_t k = 0; k < harmonics.size(); ++k)
            harmonics[k] = std::max (0.0, i.amplitudeA[k] + i.amplitudeStep[k] * position / frameLength);
        const auto count = std::max (i.count, i.nextCount);
        i.gesture.shape (harmonics, count, i.increment * rate, vowelFormants (i), tractScale (i), (position - i.position) / rate);
        return harmonics;
    }

    void renderConsonantNoise (Instance& i, const float* input, Block& block, int n) const
    {
        if (! i.gesture.isNoiseBuilt())
        {
            const auto toFilter = [this, &i] (bool isBreath, auto&& bandDb) { return designFilter (isBreath ? i.breathFilter : i.burstFilter, bandDb); };
            i.gesture.buildNoise (vowelFormants (i), tractScale (i), voiceRms (i), toFilter);
        }
        alignas (32) float burst[kBlock], aspiration[kBlock];
        Ddsp::fir (avx2, i.burstFilter.data(), taps, input, burst);
        Ddsp::fir (avx2, i.breathFilter.data(), taps, input, aspiration);
        for (int k = 0; k < n; ++k)
        {
            const auto pulse = i.gesture.noisePulse (0.5 * block.twiceCosine[k]);
            block.consonant[k] = (float) (pulse * i.gesture.noiseSample (burst[k], aspiration[k], k / rate));
        }
    }

    // Bandas (dB en función de Hz) -> FIR. Devuelve el RMS del ruido blanco uniforme al pasar por él
    template <typename BandDb> double designFilter (std::vector<float>& filter, BandDb&& bandDb) const
    {
        constexpr double lowestHz = 100.0, floorDb = -50.0, whitePower = 1.0 / 3.0;
        std::fill (filter.begin(), filter.end(), 0.0f);
        for (int band = 0; band < Ddsp::kBands; ++band)
        {
            const auto hz = std::max (lowestHz, band * Ddsp::kModelFs / 128.0);
            const auto weight = (float) Ddsp::Math::dbToGain (std::max (floorDb, bandDb (hz)));
            const auto* row = cosines.data() + (size_t) (band * taps);
            for (int n = 0; n < taps; ++n)
                filter[(size_t) n] += weight * row[n];
        }
        double energy = 0.0;
        for (const auto value : filter)
            energy += (double) value * value;
        return std::sqrt (energy * whitePower);
    }

    void articulateBlock (const Instance& i, Block& block, int n) const // ganancias de la voz y del soplo, y ruido de la consonante
    {
        const auto end = n / rate;
        const auto voiceStart = i.gesture.voiceGain (0.0), voiceEnd = i.gesture.voiceGain (end);
        const auto breathStart = i.gesture.breathGain (0.0), breathEnd = i.gesture.breathGain (end);
        for (int k = 0; k < n; ++k)
        {
            const auto share = k / (double) n;
            const auto voice = voiceStart + (voiceEnd - voiceStart) * share;
            const auto airflow = breathStart + (breathEnd - breathStart) * share;
            block.harmonics[k] *= voice;
            block.noise[k] = (float) (block.noise[k] * voice * airflow) + block.consonant[k];
        }
    }

    void mixInstance (Instance& i, const Block& block, float* left, float* right, int n) const
    {
        constexpr double stealSeconds = 0.012;
        const auto level = Ddsp::Math::dbToGain (controls.outLevel);
        const auto gainL = i.gainL * level, gainR = i.gainR * level;
        const auto fadeStep = 1.0 / (stealSeconds * rate);
        for (int k = 0; k < n; ++k)
        {
            auto sample = block.harmonics[k] * block.sine[k] + block.noise[k];
            if (i.ramp > 0.0)
                sample *= std::min (1.0, (i.age + k / rate) / i.ramp);
            if (i.fast)
            {
                i.fade = std::max (0.0, i.fade - fadeStep);
                sample *= i.fade;
            }
            left[k] += (float) (sample * gainL);
            right[k] += (float) (sample * gainR);
        }
    }

    void advanceClocks (Instance& i, int n, bool startsCycle)
    {
        constexpr double jitterSpeed = 188.5; // rad/s: 30 Hz
        const auto seconds = n / rate;
        i.position += n;
        i.age += seconds;
        i.glideAge += seconds;
        if (i.released)
            i.offAge += seconds;
        if (i.age > i.ramp)
            i.ramp = 0.0;
        if (i.gesture.isActive())
            i.gesture.advance (seconds);
        if (i.group.isPending)
            advanceGroup (i, seconds);
        if (i.reading.goesOn() && ! i.released && ! i.fast)
            advanceReading (i, seconds);
        if (startsCycle)
            i.jitterTarget = i.nextRandom(); // valor nuevo por ciclo, suavizado
        i.jitter += (i.jitterTarget - i.jitter) * std::min (1.0, jitterSpeed * seconds);
        i.vibratoPhase += vibratoRate (i) * seconds;
        if (i.vibratoPhase >= 1.0)
        {
            i.vibratoPhase -= std::floor (i.vibratoPhase);
            i.vibratoVar = unit (i.seed, (juce::uint64) (i.age * 1000.0) + 100u);
        }
    }

    void publishNotes()
    {
        std::array<juce::uint64, Monitor::maxNotes> seen {};
        int numNotes = 0, numInstances = 0;
        for (const auto& i : instances)
        {
            if (! i.on)
                continue;
            ++numInstances;
            if (i.fast || i.released || i.layer != 0 || numNotes >= Monitor::maxNotes)
                continue;
            if (std::find (seen.begin(), seen.begin() + numNotes, i.serial) != seen.begin() + numNotes)
                continue;
            seen[(size_t) numNotes] = i.serial;
            const auto note = juce::jlimit (0, 127, i.key + 12 * controls.octave);
            monitor.note[(size_t) numNotes] = (note + 1) | ((i.part + 1) << 8) | (i.registerIndex << 12);
            ++numNotes;
        }
        for (int k = numNotes; k < Monitor::maxNotes; ++k)
            monitor.note[(size_t) k] = 0;
        monitor.notes = numNotes;
        monitor.instances = numInstances;
    }

    //==========================================================================
    double rate = 44100.0, frameLength = 882.0; // muestras/s y muestras por trama
    int taps = 128;                             // del FIR de ruido
    double time = 0.0;
    bool avx2 = false, native = false;
    DdspControls controls;
    const Params* params = nullptr;
    const Ddsp::Bank* bank = nullptr;

    std::array<Instance, kMaxInstances> instances;
    juce::uint64 seed = 1, noteCounter = 0, serials = 0;
    juce::uint64 shownNote = 0;                 // la que enseña el panel (serial)
    double lastNote = noNote;
    Syllable chosen;                            // la de la última tecla
    bool isArticulating = false;                // mientras se atiende esa tecla
    juce::uint64 syllableDraws = 0;
    double lastSyllableTime = -chordWindow;
    const Ddsp::Lyrics::Score* score = nullptr; // la letra; vale lo que dura el bloque
    juce::uint64 scoreId = 0;
    Ddsp::Lyrics::Reader reader;
    std::vector<float> cosines, filterNow;

    std::array<Held, 128> held {};
    int numHeld = 0;
    std::array<bool, 17> pedal {};
    std::array<float, 17> touch {};
    std::array<float, 128> polyTouch {};
    float breath = 1.0f, volume = 1.0f, expressionPedal = 1.0f; // CC 2, 7 y 11: sin recibir ninguno, a fondo

    DdspHarmony harmonizer;
    std::array<Cue, 128> cues;                  // en orden de entrada
    int numCues = 0;
    int leader = 0;                             // la parte que guía ahora
    int lead = 0;                               // la que llevan las teclas y el pad (Lead)
    int singing = 0;                            // el último singRequest atendido

    double padNote = 60.0, padPitch = 60.0;     // altura pedida y suavizada (MIDI)
    double padLevel = 0.0;                      // nivel suavizado (dB)
    bool padOn = false;
};

#if defined (__clang__)
 #pragma clang fp contract (on) // el resto del plugin, como estaba
#endif
