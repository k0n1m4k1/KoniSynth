// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// El Novation Bass Station Rack (motor 21) dentro del plugin: le pasa los parámetros, el MIDI, el tempo y la entrada de
// audio, y suma su señal a la salida. El sonido está en BassStation.h. La incluye KoniSynth.cpp tras Params/Params.h y
// Midi/SplitAtEvents.h. No es una cabecera independiente.
#pragma once

class BassStationEngine
{
public:
    // Fuera del hilo de audio. No añade latencia
    void prepare (double sampleRate) { machine.prepare (sampleRate); }

    // Aleatoriedad reproducible (Dsp/RandomClock.h). Aplicar la semilla calla el motor: si suena algo, espera a que acabe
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

    // Suma la señal, que es mono, a todos los canales. external: entrada de audio, o nullptr
    void render (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi, const Params& params,
                 const float* external)
    {
        if (isReseedPending && machine.isSilent())
            reset();
        machine.setControls (params.bassStation.read());
        auto settings = params.bassStation.readSettings (params.tempoBpm.load());
        settings.board.slide = params.padBend.load() + params.fineTune->load() / 100.0; // la rueda va por MIDI
        machine.setSettings (settings);
        splitAtEvents (midi, output.getNumSamples(),
                       [&] (int start, int end) { renderRange (output, external, start, end); },
                       [this] (const juce::MidiMessage& message) { handleMidi (message); });
        shownLfo.store (machine.isLfoLedOn(), std::memory_order_relaxed);
    }

    // Piloto SPEED. Desde cualquier hilo
    bool isLfoLit() const { return shownLfo.load (std::memory_order_relaxed); }

private:
    void handleMidi (const juce::MidiMessage& message)
    {
        const auto note = message.getNoteNumber();
        if (message.isNoteOn())
            machine.noteOn (note, message.getVelocity(), 12.0 * std::log2 (KoniTuning::ratio (note)));
        else if (message.isNoteOff())
            machine.noteOff (note, message.getVelocity());
        else if (message.isPitchWheel())
            machine.setPitchBend (message.getPitchWheelValue() >> 7); // el aparato solo lee el byte alto
        else if (message.isChannelPressure())
            machine.setAftertouch (message.getChannelPressureValue());
        else if (message.isController())
            handleController (message);
    }

    void handleController (const juce::MidiMessage& message)
    {
        constexpr int wheel = 1, breath = 2;
        if (message.isAllNotesOff() || message.isAllSoundOff())
            machine.allNotesOff();
        else if (message.getControllerNumber() == wheel)
            machine.setWheel (message.getControllerValue());
        else if (message.getControllerNumber() == breath)
            machine.setBreath (message.getControllerValue());
    }

    void renderRange (juce::AudioBuffer<float>& output, const float* external, int start, int end)
    {
        for (int position = start; position < end; ++position)
        {
            const auto input = external != nullptr ? (double) external[position] : 0.0;
            const auto sample = (float) machine.render (input);
            for (int channel = 0; channel < output.getNumChannels(); ++channel)
                output.addSample (channel, position, sample);
        }
    }

    BassStation::Machine machine;
    juce::uint64 seed = 1;
    bool isReseedPending = false;
    std::atomic<bool> shownLfo { false };
};
