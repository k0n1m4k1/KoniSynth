// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, en el mismo punto, dentro de la misma unidad de compilación; usa las declaraciones previas
// de KoniSynth.cpp (JUCE, Dsp/RandomClock.h). No es una cabecera independiente.
#pragma once

#include <bitset>

//==============================================================================
// Gestor de voces propio del motor Synth (1.1.0, fase 1 del plan en User/Synth/voice-manager-plan.md). Sustituye a
// juce::Synthesiser / SynthesiserVoice, que solo usaba este motor, con el mismo comportamiento muestra a muestra: es la base
// para Unison polifónico, número de voces elegible y Paraphonic con filtro único, que JUCE no permite (una nota = una voz, la
// voz cerrada de osciladores a VCA). Reproduce, con las mismas reglas y en el mismo orden, juce_Synthesiser.cpp de JUCE 9.0.4
// (AGPLv3, como el resto del proyecto):
// - reparto del MIDI por muestra: cada evento en su muestra exacta (setMinimumRenderingSubdivisionSize (1, true)); los eventos
//   anteriores al tramo se ignoran y los posteriores se entregan tras renderizarlo;
// - note-on: para la voz que ya toca esa nota en ese canal (con cola) y arranca una libre o robada; note-off respetando los
//   pedales; sustain (64) y sostenuto (66) por canal; bend, CC, aftertouch y presión al canal de cada voz;
// - robo (findVoiceToSteal): la más antigua, protegiendo la nota más grave y la más aguda que no estén sueltas.
// Además, lo que añadía TimelineSynth (Dsp/RandomClock.h, retirado): la posición de cada evento para la aleatoriedad
// (RandomClock::eventOffset), el gancho onMidiEvent, Voice Assign (0/1/2) y la pila de Unison (stackAll).

// Base de una voz: el estado que llevaba juce::SynthesiserVoice, con los mismos nombres
struct KoniVoice
{
    virtual ~KoniVoice() = default;

    virtual void startNote (int note, float velocity, int currentPitchWheelPosition) = 0;
    virtual void stopNote (float velocity, bool allowTailOff) = 0; // sin cola debe llamar a clearCurrentNote()
    virtual void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) = 0;
    virtual void pitchWheelMoved (int) {}
    virtual void controllerMoved (int, int) {}
    virtual void aftertouchChanged (int) {}
    virtual void channelPressureChanged (int) {}
    virtual void setCurrentPlaybackSampleRate (double newRate) { currentSampleRate = newRate; }

    int getCurrentlyPlayingNote() const noexcept { return currentlyPlayingNote; }
    bool isPlayingChannel (int midiChannel) const noexcept { return currentPlayingMidiChannel == midiChannel; }
    int getPlayingChannel() const noexcept { return currentPlayingMidiChannel; } // 1..16; 0 sin nota
    bool isVoiceActive() const noexcept { return currentlyPlayingNote >= 0; }
    double getSampleRate() const noexcept { return currentSampleRate; }
    bool isKeyDown() const noexcept { return keyIsDown; }
    void setKeyDown (bool d) noexcept { keyIsDown = d; }
    bool isSustainPedalDown() const noexcept { return sustainPedalDown; }
    void setSustainPedalDown (bool d) noexcept { sustainPedalDown = d; }
    bool isSostenutoPedalDown() const noexcept { return sostenutoPedalDown; }
    void setSostenutoPedalDown (bool d) noexcept { sostenutoPedalDown = d; }
    // Suena sin dedo ni pedal que la sostenga (en su release)
    bool isPlayingButReleased() const noexcept { return isVoiceActive() && ! (keyIsDown || sostenutoPedalDown || sustainPedalDown); }
    bool wasStartedBefore (const KoniVoice& other) const noexcept { return noteOnTime < other.noteOnTime; }

    void clearCurrentNote() noexcept
    {
        currentlyPlayingNote = -1;
        hasSound = false;
        currentPlayingMidiChannel = 0;
    }

private:
    friend struct VoiceManager;
    double currentSampleRate = 44100.0;
    int currentlyPlayingNote = -1, currentPlayingMidiChannel = 0;
    juce::uint32 noteOnTime = 0;
    bool hasSound = false; // el "currentlyPlayingSound" de JUCE (una sola clase de sonido: sí o no)
    bool keyIsDown = false, sustainPedalDown = false, sostenutoPedalDown = false;
};

struct VoiceManager
{
    explicit VoiceManager (RandomClock& c) : clock (c) { std::fill (std::begin (lastPitchWheelValues), std::end (lastPitchWheelValues), 0x2000); }

    // Toma la propiedad de la voz (como Synthesiser::addVoice); fuera del audio, al construir el procesador
    KoniVoice* addVoice (KoniVoice* v)
    {
        const juce::ScopedLock sl (lock);
        v->setCurrentPlaybackSampleRate (sampleRate);
        voices.emplace_back (v);
        return v;
    }
    int getNumVoices() const noexcept { return (int) voices.size(); }
    // Voces en uso (Voice Count, fase 3): asignación, robo y pilas solo entre las primeras n; las demás no reciben notas (se
    // crean todas al construir: sin asignaciones al cambiar). El procesador corta lo que sonaba antes de cambiarlo
    int getActiveVoices() const noexcept { return juce::jlimit (1, getNumVoices(), activeVoices); }
    void setActiveVoices (int n) noexcept { activeVoices = n; }
    KoniVoice* getVoice (int i) const
    {
        const juce::ScopedLock sl (lock);
        return i >= 0 && i < (int) voices.size() ? voices[(size_t) i].get() : nullptr;
    }

    void setCurrentPlaybackSampleRate (double newRate)
    {
        if (! juce::approximatelyEqual (sampleRate, newRate))
        {
            const juce::ScopedLock sl (lock);
            allNotesOff (0, false);
            sampleRate = newRate;
            for (auto& v : voices)
                v->setCurrentPlaybackSampleRate (newRate);
        }
    }

    // processNextBlock de JUCE con subdivisión mínima 1 y estricta: el bloque se parte en cada muestra con eventos
    void renderNextBlock (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, int startSample, int numSamples)
    {
        const auto targetChannels = out.getNumChannels();
        auto it = midi.findNextSamplePosition (startSample);
        const juce::ScopedLock sl (lock);
        for (; numSamples > 0; ++it)
        {
            if (it == midi.cend())
            {
                if (targetChannels > 0)
                    renderVoices (out, startSample, numSamples);
                return;
            }
            const auto metadata = *it;
            const auto toNext = metadata.samplePosition - startSample;
            if (toNext >= numSamples)
            {
                if (targetChannels > 0)
                    renderVoices (out, startSample, numSamples);
                handleMidiEvent (metadata.getMessage());
                break;
            }
            if (toNext < 1) // en la muestra actual: sin tramo que renderizar antes
            {
                handleMidiEvent (metadata.getMessage());
                continue;
            }
            if (targetChannels > 0)
                renderVoices (out, startSample, toNext);
            handleMidiEvent (metadata.getMessage());
            startSample += toNext;
            numSamples -= toNext;
        }
        std::for_each (it, midi.cend(), [this] (const juce::MidiMessageMetadata& meta) { handleMidiEvent (meta.getMessage()); });
    }

    void noteOn (int channel, int note, float velocity)
    {
        const juce::ScopedLock sl (lock);
        if (stackAll) // Unison: la nota en todas las voces (una que aún suena se roba sin cola: el redisparo de Mono)
        {
            const auto n = getActiveVoices();
            for (int i = 0; i < n; ++i)
            {
                auto* v = voices[(size_t) i].get();
                if (onStackVoice)
                    onStackVoice (*v, i, n);
                startVoice (v, channel, note, velocity);
            }
            return;
        }
        // Una voz que aún toca esa nota en ese canal (por los pedales o en su release) se para con cola antes
        for (auto& v : voices)
            if (v->getCurrentlyPlayingNote() == note && v->isPlayingChannel (channel))
                stopVoice (v.get(), 1.0f, true);
        if (stackSize > 1) // Unison polifónico: la nota en un grupo de stackSize voces
        {
            const auto g = findGroup (note);
            for (int i = 0; i < stackSize; ++i)
            {
                auto* v = voices[(size_t) (g * stackSize + i)].get();
                if (onStackVoice)
                    onStackVoice (*v, i, stackSize);
                startVoice (v, channel, note, velocity);
            }
            return;
        }
        startVoice (findFreeVoice (channel, note), channel, note, velocity);
    }

    void noteOff (int channel, int note, float velocity, bool allowTailOff)
    {
        const juce::ScopedLock sl (lock);
        for (auto& v : voices)
            if (v->getCurrentlyPlayingNote() == note && v->isPlayingChannel (channel) && v->hasSound)
            {
                v->setKeyDown (false);
                if (! (v->isSustainPedalDown() || v->isSostenutoPedalDown()))
                    stopVoice (v.get(), velocity, allowTailOff);
            }
    }

    void allNotesOff (int channel, bool allowTailOff)
    {
        const juce::ScopedLock sl (lock);
        for (auto& v : voices)
            if (channel <= 0 || v->isPlayingChannel (channel))
                v->stopNote (1.0f, allowTailOff);
        sustainPedalsDown.reset();
    }

    // Unison (Voice Mode): cada note-on en todas las voces (stackAll, línea monofónica) o, en Unison polifónico, en un grupo
    // de stackSize voces (las voces 0..s-1 son el grupo 0, s..2s-1 el 1...; polifonía = voces / s). onStackVoice prepara
    // cada voz (índice en la pila y tamaño de la pila: desafinación y ganancia)
    bool stackAll = false;
    int stackSize = 1;
    std::function<void (KoniVoice&, int index, int count)> onStackVoice;
    // Cada evento en su posición, antes de repartirlo: el procesador aplica aquí el pitch bend global y cuenta las teclas
    std::function<void (const juce::MidiMessage&)> onMidiEvent;
    // Voice Assign: 0 primera voz libre; 1 la misma tecla redispara su voz aunque esté en release (Prophet-5); 2 round robin
    // (Prophet-5 Rev 4). Sin voces libres, el robo
    const std::atomic<float>* assignMode = nullptr;

private:
    void renderVoices (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        for (auto& v : voices)
            v->renderNextBlock (buffer, startSample, numSamples);
        clock.eventOffset = startSample + numSamples; // posición del evento siguiente (aleatoriedad por nota)
    }

    void handleMidiEvent (const juce::MidiMessage& m)
    {
        if (onMidiEvent)
            onMidiEvent (m);
        const auto channel = m.getChannel();
        if (m.isNoteOn())
            noteOn (channel, m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())
            noteOff (channel, m.getNoteNumber(), m.getFloatVelocity(), true);
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            allNotesOff (channel, true);
        else if (m.isPitchWheel())
        {
            const auto wheel = m.getPitchWheelValue();
            lastPitchWheelValues[juce::jlimit (0, 15, channel - 1)] = wheel;
            for (auto& v : voices)
                if (channel <= 0 || v->isPlayingChannel (channel))
                    v->pitchWheelMoved (wheel);
        }
        else if (m.isAftertouch())
        {
            for (auto& v : voices)
                if (v->getCurrentlyPlayingNote() == m.getNoteNumber() && (channel <= 0 || v->isPlayingChannel (channel)))
                    v->aftertouchChanged (m.getAfterTouchValue());
        }
        else if (m.isChannelPressure())
        {
            for (auto& v : voices)
                if (channel <= 0 || v->isPlayingChannel (channel))
                    v->channelPressureChanged (m.getChannelPressureValue());
        }
        else if (m.isController())
        {
            const auto cc = m.getControllerNumber(), value = m.getControllerValue();
            if (cc == 0x40) sustainPedal (channel, value >= 64);
            else if (cc == 0x42) sostenutoPedal (channel, value >= 64);
            for (auto& v : voices)
                if (channel <= 0 || v->isPlayingChannel (channel))
                    v->controllerMoved (cc, value);
        }
    }

    void startVoice (KoniVoice* v, int channel, int note, float velocity)
    {
        if (v == nullptr)
            return;
        if (v->hasSound)
            v->stopNote (0.0f, false);
        v->currentlyPlayingNote = note;
        v->currentPlayingMidiChannel = channel;
        v->noteOnTime = ++lastNoteOnCounter;
        v->hasSound = true;
        v->setKeyDown (true);
        v->setSostenutoPedalDown (false);
        v->setSustainPedalDown (sustainPedalsDown[(size_t) juce::jlimit (0, 16, channel)]);
        v->startNote (note, velocity, lastPitchWheelValues[juce::jlimit (0, 15, channel - 1)]);
    }

    void stopVoice (KoniVoice* v, float velocity, bool allowTailOff)
    {
        v->stopNote (velocity, allowTailOff);
        jassert (allowTailOff || ! v->isVoiceActive()); // sin cola, la voz debe haber llamado a clearCurrentNote()
    }

    void sustainPedal (int channel, bool down)
    {
        const auto bit = (size_t) juce::jlimit (0, 16, channel);
        if (down)
        {
            sustainPedalsDown.set (bit);
            for (auto& v : voices)
                if (v->isPlayingChannel (channel) && v->isKeyDown())
                    v->setSustainPedalDown (true);
            return;
        }
        for (auto& v : voices)
            if (v->isPlayingChannel (channel))
            {
                v->setSustainPedalDown (false);
                if (! (v->isKeyDown() || v->isSostenutoPedalDown()))
                    stopVoice (v.get(), 1.0f, true);
            }
        sustainPedalsDown.reset (bit);
    }

    void sostenutoPedal (int channel, bool down)
    {
        for (auto& v : voices)
            if (v->isPlayingChannel (channel))
            {
                if (down)
                    v->setSostenutoPedalDown (true);
                else if (v->isSostenutoPedalDown())
                    stopVoice (v.get(), 1.0f, true);
            }
    }

    KoniVoice* findFreeVoice (int channel, int note)
    {
        const auto mode = assignMode != nullptr ? (int) assignMode->load() : 0;
        const auto n = getActiveVoices();
        if (mode == 1)
            for (int i = 0; i < n; ++i)
                if (voices[(size_t) i]->getCurrentlyPlayingNote() == note)
                    return voices[(size_t) i].get();
        for (int k = 0; k < n; ++k)
        {
            const auto i = mode == 2 ? (robin + k) % n : k;
            if (auto* v = voices[(size_t) i].get(); ! v->isVoiceActive())
            {
                if (mode == 2) robin = (i + 1) % n;
                return v;
            }
        }
        return findVoiceToSteal (channel, note);
    }

    // Unison polifónico: el primer grupo con todas sus voces en silencio; si no hay, el robo de JUCE sobre el grupo, con la
    // primera voz de cada grupo como representante (las de un grupo arrancan y se sueltan juntas). Un grupo con su
    // representante ya en silencio va antes que el robo
    int findGroup (int note)
    {
        const auto groups = juce::jmax (1, getActiveVoices() / stackSize);
        for (int g = 0; g < groups; ++g)
        {
            auto silent = true;
            for (int i = 0; i < stackSize && silent; ++i)
                silent = ! voices[(size_t) (g * stackSize + i)]->isVoiceActive();
            if (silent)
                return g;
        }
        for (int g = 0; g < groups; ++g)
            if (! voices[(size_t) (g * stackSize)]->isVoiceActive())
                return g;
        int count = 0;
        for (int g = 0; g < groups; ++g)
            candidates[(size_t) count++] = voices[(size_t) (g * stackSize)].get();
        const auto* rep = stealAmong (count, note);
        for (int g = 0; g < groups; ++g)
            if (voices[(size_t) (g * stackSize)].get() == rep)
                return g;
        return 0;
    }

    // findVoiceToSteal de JUCE: la más antigua; protege la más grave y la más aguda que no estén sueltas (si solo hay una
    // protegida, la grave); primero una que toque la misma nota, luego una suelta, luego una sin dedo, luego cualquiera
    KoniVoice* findVoiceToSteal (int, int note)
    {
        jassert (! voices.empty());
        const auto n = getActiveVoices();
        for (int i = 0; i < n; ++i)
            candidates[(size_t) i] = voices[(size_t) i].get();
        return stealAmong (n, note);
    }

    // El robo de JUCE entre candidates[0..count) (todas las voces, o los representantes de los grupos)
    KoniVoice* stealAmong (int count, int note)
    {
        KoniVoice* low = nullptr;
        KoniVoice* top = nullptr;
        for (int k = 0; k < count; ++k)
        {
            auto* v = candidates[(size_t) k];
            jassert (v->isVoiceActive());
            sorted[(size_t) k] = v;
            if (! v->isPlayingButReleased())
            {
                const auto pn = v->getCurrentlyPlayingNote();
                if (low == nullptr || pn < low->getCurrentlyPlayingNote()) low = v;
                if (top == nullptr || pn > top->getCurrentlyPlayingNote()) top = v;
            }
        }
        // noteOnTime es único entre voces activas: el orden no depende del algoritmo de ordenación
        std::sort (sorted.begin(), sorted.begin() + count, [] (const KoniVoice* a, const KoniVoice* b) { return a->wasStartedBefore (*b); });
        if (top == low)
            top = nullptr;
        const auto begin = sorted.begin(), end = sorted.begin() + count;
        for (auto i = begin; i != end; ++i) if ((*i)->getCurrentlyPlayingNote() == note) return *i;
        for (auto i = begin; i != end; ++i) if (*i != low && *i != top && (*i)->isPlayingButReleased()) return *i;
        for (auto i = begin; i != end; ++i) if (*i != low && *i != top && ! (*i)->isKeyDown()) return *i;
        for (auto i = begin; i != end; ++i) if (*i != low && *i != top) return *i;
        return top != nullptr ? top : low;
    }

    static constexpr size_t maxVoices = 32;
    RandomClock& clock;
    std::vector<std::unique_ptr<KoniVoice>> voices;
    std::array<KoniVoice*, maxVoices> sorted {}, candidates {}; // robo: sin asignaciones en el audio
    juce::CriticalSection lock;
    double sampleRate = 0.0;
    int lastPitchWheelValues[16];
    std::bitset<17> sustainPedalsDown; // índice = canal MIDI (1-16)
    juce::uint32 lastNoteOnCounter = 0;
    int robin = 0;
    int activeVoices = 1 << 30; // todas, mientras el procesador no diga otra cosa
};
