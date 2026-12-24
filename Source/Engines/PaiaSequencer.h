// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
#pragma once

//==============================================================================
// Secuenciador de eventos de la PAiA 3750 (User/Drum Machine/PAiA-3750/MANUAL-NOTES.md §3). Solo necesita StepClock.h: lo usan
// DrumMachine y la prueba paiatest de KoniBench.
// Memoria de 2 × 5101: 4 páginas de 64 eventos (SCORE 1, SCORE 2, puente de 1, puente de 2), un byte por evento: bits 0-6 = los
// sonidos (Paia3750::Sound), bit 7 = REPEAT (en el aparato, en lógica inversa; aquí 1 = REPEAT). Ningún bit = REST.
// La interfaz toca los pads (touch) y el hilo de audio los aplica al principio del bloque siguiente (process)
class PaiaSequencer
{
public:
    // Los pads 0-6 son los sonidos (Paia3750::Sound)
    enum Pad { rest = 7, repeat, reset, play, bridge, program };
    static constexpr int numSounds = 7;
    static constexpr int eventsPerPage = 64;
    static constexpr int numPages = 4;
    static constexpr int eventsPerBeat = 4; // un evento por semicorchea; el aparato no tiene escala, solo TEMPO

    std::array<std::atomic<std::uint8_t>, eventsPerPage * numPages> memory {};
    std::atomic<int> score { 0 }; // SCORE 1 / 2

    //==========================================================================
    // Interfaz
    void touch (int pad, bool down)
    {
        if (down)
        {
            heldPads.fetch_or (maskOf (pad));
            touchedPads.fetch_or (maskOf (pad));
        }
        else
            heldPads.fetch_and (~maskOf (pad));
    }
    bool isHeld (int pad) const { return (heldPads.load() & maskOf (pad)) != 0; }
    bool isProgramming() const { return programming.load(); }
    bool isInBridge() const { return inBridge.load(); }
    bool isPlaying() const { return playing.load(); }
    int currentEvent() const { return counter.load(); }

    //==========================================================================
    // Hilo de audio
    void restartClock()
    {
        clock.restart();
        samplesToRepeat = 0.0;
    }

    // PANIC: como RESET, y suelta los pads que hubieran quedado pulsados
    void stop()
    {
        touchedPads.store (0);
        heldPads.store (0);
        resetCounter();
    }

    // Aplica los pads y toca los eventos del bloque con playSound (muestra, sonido). Con Sync, transport trae el tempo y la
    // posición del host, y PLAY los sigue como los demás kits (StepClock). Devuelve si está en marcha o en PROGRAM
    template <typename PlaySound>
    bool process (int numSamples, double sampleRate, double freeBpm, const StepClock::Transport& transport, PlaySound&& playSound)
    {
        const auto bpm = juce::jmax (1.0, transport.bpm.value_or (freeBpm));
        const auto samplesPerEvent = 60.0 / (bpm * eventsPerBeat) * sampleRate;
        const auto touched = touchedPads.exchange (0);
        applyControlPads (touched);
        if ((touched & eventPads) != 0)
        {
            applyEventPads (touched & eventPads, playSound);
            samplesToRepeat = samplesPerEvent; // mantenido, se repite al ritmo del TEMPO
        }
        if ((touched & maskOf (play)) != 0 && ! playing.load())
        {
            playing.store (true);
            clock.restart();
        }

        const auto held = heldPads.load() & eventPads;
        const auto repeatsWriting = programming.load() && held != 0;
        const auto repeatsStepping = ! programming.load() && ! playing.load() && (held & maskOf (rest)) != 0; // un PLAY no enclavado (§3.6)
        if (repeatsWriting || repeatsStepping)
        {
            for (; samplesToRepeat < (double) numSamples; samplesToRepeat += samplesPerEvent)
                applyEventPads (held, playSound, (int) samplesToRepeat);
            samplesToRepeat -= (double) numSamples;
        }
        else if (playing.load())
            clock.process (numSamples, sampleRate, bpm, eventsPerBeat, 0.0, transport,
                           [&] (int sample, long long) { playNextEvent (sample, playSound); });
        return playing.load() || programming.load();
    }

private:
    static constexpr std::uint32_t maskOf (int pad) { return 1u << pad; }
    static constexpr std::uint32_t soundPads = (1u << numSounds) - 1u;
    static constexpr std::uint32_t eventPads = soundPads | (1u << rest); // los que escriben un evento en PROGRAM
    static constexpr std::uint8_t repeatEvent = 0x80;

    std::atomic<std::uint8_t>& eventAt (int index)
    {
        const auto page = (inBridge.load() ? 2 : 0) + juce::jlimit (0, 1, score.load());
        return memory[(size_t) (page * eventsPerPage + index)];
    }

    // Sin REPEAT, el contador da la vuelta a los 64 (§3.1)
    void advance() { counter.store ((counter.load() + 1) % eventsPerPage); }

    // El biestable del puente muestrea el pad BRIDGE en cada vuelta al principio (§3.4)
    void returnToStart()
    {
        counter.store (0);
        inBridge.store (isHeld (bridge));
    }

    void resetCounter()
    {
        returnToStart();
        programming.store (false);
        playing.store (false);
    }

    void applyControlPads (std::uint32_t touched)
    {
        if ((touched & maskOf (reset)) != 0)
            resetCounter();
        if ((touched & maskOf (program)) != 0)
            programming.store (true);
        if ((touched & maskOf (repeat)) == 0)
            return;
        if (programming.load()) // marca el punto de repetición y vuelve al principio de la misma página
        {
            eventAt (counter.load()).store (repeatEvent);
            counter.store (0);
        }
        else // en marcha: al principio; con BRIDGE tocado, al del puente (§3.5)
            returnToStart();
    }

    template <typename PlaySound>
    void applyEventPads (std::uint32_t pads, PlaySound& playSound, int sample = 0)
    {
        if (programming.load())
        {
            eventAt (counter.load()).store ((std::uint8_t) (pads & soundPads));
            playSounds (sample, pads, playSound);
            advance();
        }
        else if ((pads & maskOf (rest)) != 0) // avance manual de un evento (§3.6)
            playNextEvent (sample, playSound);
        else // fuera de PROGRAM, un pad de sonido suena sin avanzar [E: el manual no lo describe]
            playSounds (sample, pads, playSound);
    }

    // Un ciclo de reloj en lectura. REPEAT vuelve al principio sin ocupar tiempo (§3.1)
    template <typename PlaySound>
    void playNextEvent (int sample, PlaySound& playSound)
    {
        auto event = eventAt (counter.load()).load();
        if ((event & repeatEvent) != 0)
        {
            returnToStart();
            event = eventAt (0).load();
            if ((event & repeatEvent) != 0) // REPEAT en el primer evento: patrón vacío
                event = 0;
        }
        playSounds (sample, event, playSound);
        advance();
    }

    template <typename PlaySound>
    static void playSounds (int sample, std::uint32_t sounds, PlaySound& playSound)
    {
        for (int sound = 0; sound < numSounds; ++sound)
            if ((sounds & maskOf (sound)) != 0)
                playSound (sample, sound);
    }

    std::atomic<std::uint32_t> touchedPads { 0 }; // los consume el hilo de audio
    std::atomic<std::uint32_t> heldPads { 0 };
    std::atomic<bool> programming { false }; // LED PROGRAM
    std::atomic<bool> inBridge { false };    // LED BRIDGE
    std::atomic<bool> playing { false };
    std::atomic<int> counter { 0 };          // IC12
    StepClock clock;                         // PLAY
    double samplesToRepeat = 0.0;            // hasta la próxima repetición de un pad mantenido
};
