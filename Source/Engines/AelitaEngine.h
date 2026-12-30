// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// La Aelita (motor 19) dentro del plugin: le pasa los parámetros y el MIDI, y suma su señal a la salida. El sonido está
// en Aelita.h. La incluye KoniSynth.cpp tras Params/Params.h. No es una cabecera independiente.
#pragma once

class AelitaEngine
{
public:
    // Fuera del hilo de audio. No añade latencia
    void prepare (double sampleRate) { engine.prepare (sampleRate); }

    // Aleatoriedad reproducible (Dsp/RandomClock.h). Aplicar la semilla calla el motor: si hay una nota sonando, espera
    // a que acabe
    void reseed (juce::int64 newSeed)
    {
        seed = (juce::uint64) newSeed;
        isReseedPending = true;
    }

    void reset()
    {
        engine.reset (seed);
        isReseedPending = false;
    }

    // Suma la señal, que es mono, a todos los canales
    void render (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi, const Params& params)
    {
        if (isReseedPending && ! engine.isActive())
            reset();
        engine.setControls (params.aelita.read());
        engine.setPitchOffset (params.bendSemitones() + params.fineTune->load() / 100.0);

        auto position = 0;
        for (const auto metadata : midi)
        {
            const auto eventPosition = juce::jlimit (position, output.getNumSamples(), metadata.samplePosition);
            renderRange (output, position, eventPosition);
            position = eventPosition;
            if (metadata.numBytes <= longestChannelMessage)
                handleMidi (metadata.getMessage());
        }
        renderRange (output, position, output.getNumSamples());
    }

private:
    static constexpr int longestChannelMessage = 3; // bytes. Un SysEx reservaría memoria en el hilo de audio

    // El teclado del aparato no mide la fuerza, y no hay pedal de sostenido: ninguno de los dos cuenta
    void handleMidi (const juce::MidiMessage& message)
    {
        if (message.isNoteOn())
            engine.noteOn (message.getNoteNumber(), KoniTuning::ratio (message.getNoteNumber()));
        else if (message.isNoteOff())
            engine.noteOff (message.getNoteNumber());
        else if (message.isAllSoundOff())
            engine.silence();
        else if (message.isAllNotesOff())
            engine.releaseAll();
    }

    void renderRange (juce::AudioBuffer<float>& output, int start, int end)
    {
        while (start < end)
        {
            const auto count = juce::jmin ((int) mono.size(), end - start);
            engine.render (mono.data(), count);
            for (int channel = 0; channel < output.getNumChannels(); ++channel)
                output.addFrom (channel, start, mono.data(), count);
            start += count;
        }
    }

    Aelita::Engine engine;
    std::array<float, 256> mono {};
    juce::uint64 seed = 1;
    bool isReseedPending = false;
};
