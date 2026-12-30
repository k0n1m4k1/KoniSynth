// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Las Alisa 1377 y 1387 (motor 20) dentro del plugin: les pasa los parámetros y el MIDI, y suma su señal a la salida.
// El sonido está en Alisa.h. La incluye KoniSynth.cpp tras Params/Params.h y Midi/SplitAtEvents.h. No es una cabecera
// independiente.
#pragma once

class AlisaEngine
{
public:
    // Fuera del hilo de audio. No añade latencia
    void prepare (double sampleRate)
    {
        machine.prepare (sampleRate);
        constexpr double glowSeconds = 0.02; // lo que tarda la vista en fundir los parpadeos
        glowPart = 1.0 - std::exp (-1.0 / (glowSeconds * sampleRate));
    }

    // Aleatoriedad reproducible (Dsp/RandomClock.h). Aplicar la semilla calla el motor: si hay una nota sonando, espera
    // a que acabe
    void reseed (juce::int64 newSeed)
    {
        seed = (juce::uint64) newSeed;
        isReseedPending = true;
    }

    void reset()
    {
        machine.reset (seed);
        isReseedPending = false;
    }

    // Suma la señal, que es mono, a todos los canales
    void render (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi, const Params& params)
    {
        if (isReseedPending && ! machine.isActive())
            reset();
        machine.setControls (params.alisa.read (params.modWheel.load()));
        machine.setPitchBend (params.bendSemitones() + params.fineTune->load() / 100.0);
        splitAtEvents (midi, output.getNumSamples(),
                       [&] (int start, int end) { renderRange (output, start, end); },
                       [this] (const juce::MidiMessage& message) { handleMidi (message); });
        shownGlow.store ((float) glow, std::memory_order_relaxed);
    }

    // Brillo del piloto del modulador, de 0 a 1. Desde cualquier hilo
    float lampGlow() const { return shownGlow.load (std::memory_order_relaxed); }

private:
    // El teclado de los aparatos no mide la fuerza, y no hay pedal de sostenido: ninguno de los dos cuenta
    void handleMidi (const juce::MidiMessage& message)
    {
        const auto note = message.getNoteNumber();
        if (message.isNoteOn())
            machine.noteOn (note, note + 12.0 * std::log2 (KoniTuning::ratio (note)));
        else if (message.isNoteOff())
            machine.noteOff (note);
        else if (message.isAllSoundOff())
            machine.silence();
        else if (message.isAllNotesOff())
            machine.allNotesOff();
    }

    void renderRange (juce::AudioBuffer<float>& output, int start, int end)
    {
        for (int position = start; position < end; ++position)
        {
            const auto sample = (float) machine.render();
            for (int channel = 0; channel < output.getNumChannels(); ++channel)
                output.addSample (channel, position, sample);
            const auto light = machine.isLfoLit() ? 1.0 : 0.0;
            glow += glowPart * (light - glow);
        }
    }

    Alisa::Machine machine;
    juce::uint64 seed = 1;
    bool isReseedPending = false;
    double glowPart = 1.0;
    double glow = 0.0;
    std::atomic<float> shownGlow { 0.0f };
};
