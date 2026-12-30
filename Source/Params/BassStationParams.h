// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Parámetros del Novation Bass Station Rack (motor 21): su registro, la lectura desde el hilo de audio y la ayuda de cada
// mando. Layout.h, Params.h y Help.h solo llaman a addTo, Pointers y help. La incluye KoniSynth.cpp detrás de
// Params/DeviceParams.h y de Engines/BassStation.h, y antes de Layout.h.
// OSCILLATOR y ENVELOPE no están: en el panel solo eligen a quién mueven unos mandos compartidos, y aquí cada oscilador
// y cada envolvente tiene sus propios parámetros. Tampoco VOLUME: es la salida común de KoniSynth.
#pragma once

#include <array>

namespace BassStationParams
{
//==============================================================================
// Registro de los parámetros. Las listas van en el orden de los enumerados de BassStation
using Registrar = DeviceParams::Registrar;

inline juce::StringArray lfoClockNames()
{
    juce::StringArray names { "Off" };
    for (size_t index = 1; index < BassStation::lfoClocks.size(); ++index)
        names.add (juce::String (BassStation::lfoClocks[index]));
    return names;
}

inline void addOscillator (Registrar& add, int number)
{
    const auto id = "bsOsc" + juce::String (number);
    const auto name = "Osc " + juce::String (number) + " ";
    const juce::Range<float> bipolar { -5.0f, 5.0f };
    add.choice (id + "Wave", name + "Wave", { "Saw", "Pulse" });
    add.number (id + "Env", name + "Envelope", bipolar, 0.0f);
    add.number (id + "Lfo", name + "LFO", bipolar, 0.0f);
    add.number (id + "Pw", name + "Pulse Width", bipolar, -5.0f); // a la izquierda, onda cuadrada
    add.choice (id + "PwmSource", name + "PWM Source", { "LFO", "Manual", "Env 2" }, 1);
}

inline void addEnvelope (Registrar& add, int number, float sustain)
{
    const auto id = "bsEnv" + juce::String (number);
    const auto name = "Env " + juce::String (number) + " ";
    add.dial (id + "Attack", name + "Attack", 0.0f);
    add.dial (id + "Decay", name + "Decay", 5.0f);
    add.dial (id + "Sustain", name + "Sustain", sustain);
    add.dial (id + "Release", name + "Release", 2.0f);
    add.dial (id + "Velocity", name + "Velocity", 0.0f);
}

inline void addPanel (Registrar& add)
{
    const juce::Range<float> bipolar { -5.0f, 5.0f };
    add.dial ("bsPortamento", "Portamento", 0.0f);
    add.dial ("bsLfoSpeed", "LFO Speed", 5.0f);
    add.dial ("bsLfoDelay", "LFO Delay", 0.0f);
    add.choice ("bsLfoShape", "LFO Shape", { "Random", "Triangle", "Saw" }, 1);
    add.dial ("bsMix", "Mix", 3.1f); // el oscilador 1 solo
    addOscillator (add, 1);
    add.number ("bsDetune", "Osc 2 Detune", bipolar, 0.0f);
    add.integer ("bsSemitone", "Osc 2 Semitone", 0, 12, 0);
    add.choice ("bsRange", "Osc 2 Range", { "16'", "8'", "4'", "2'" }, 1);
    add.button ("bsSync", "Osc 1-2 Sync");
    addOscillator (add, 2);
    add.dial ("bsCutoff", "Filter Frequency", 10.0f);
    add.dial ("bsResonance", "Resonance", 0.0f);
    add.number ("bsModLfo", "Filter LFO Depth", bipolar, 0.0f);
    add.number ("bsModEnv2", "Filter Env 2 Depth", bipolar, 0.0f);
    add.choice ("bsModSource", "Filter Mod Source", { "LFO", "Env 2" }, 1);
    add.choice ("bsSlope", "Filter Cut-Off", { "12 dB", "24 dB" }, 1);
    addEnvelope (add, 1, 10.0f);
    addEnvelope (add, 2, 0.0f);
    add.choice ("bsTriggering", "Triggering", { "Multi", "Single", "Autoglide" });
}

// Las del teclado numérico del aparato (modo UTILITY)
inline void addUtilities (Registrar& add)
{
    add.integer ("bsBend", "Pitch Bend Range", 0, 12, 2);
    add.integer ("bsWheelPitch", "Wheel to Pitch", 0, 15, 5);
    add.integer ("bsWheelFilter", "Wheel to Filter", 0, 15, 0);
    add.integer ("bsTouchPitch", "Aftertouch to Pitch", -7, 7, 0);
    add.integer ("bsBreathPitch", "Breath to Pitch", -7, 7, 0);
    add.integer ("bsTouchFilter", "Aftertouch to Filter", -7, 7, 0);
    add.integer ("bsBreathFilter", "Breath to Filter", -7, 7, 0);
    add.integer ("bsTouchBias", "Aftertouch to Env Bias", 0, 15, 0);
    add.integer ("bsBreathBias", "Breath to Env Bias", 0, 15, 0);
    add.choice ("bsLfoClock", "LFO Clock", lfoClockNames());
    add.number ("bsTuning", "Tuning", { -8.0f, 7.97f }, 0.0f); // semitonos
}

inline void addTo (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    Registrar add (layout, "Bass Station");
    addPanel (add);
    addUtilities (add);
    add.button ("bsExternal", "External Input");
    // Lo que no está en el aparato
    add.button ("bsPoly", "Poly");
    add.integer ("bsVoices", "Poly Voices", 1, BassStation::Machine::maxVoices, 4);
}

//==============================================================================
// Lectura desde el hilo de audio, sin bloqueo
class Pointers
{
public:
    // get: del id al valor del parámetro
    template <typename Get>
    void bind (const Get& get)
    {
        bindPanel (get);
        bindUtilities (get);
        oscillators[0].bind (get, "bsOsc1");
        oscillators[1].bind (get, "bsOsc2");
        envelopes[0].bind (get, "bsEnv1");
        envelopes[1].bind (get, "bsEnv2");
        external = get ("bsExternal");
        poly = get ("bsPoly");
        numVoices = get ("bsVoices");
    }

    BassStation::Controls read() const
    {
        BassStation::Controls controls;
        readPanel (controls);
        readUtilities (controls);
        for (size_t which = 0; which < 2; ++which)
        {
            controls.oscillators[which] = oscillators[which].read();
            controls.envelopes[which] = envelopes[which].read();
        }
        return controls;
    }

    BassStation::Machine::Settings readSettings (double beatsPerMinute) const
    {
        constexpr float stepsPerSemitone = 32.0f;
        BassStation::Machine::Settings settings;
        settings.isPoly = isOn (poly);
        settings.numVoices = whole (numVoices);
        settings.usesExternalInput = isOn (external);
        settings.board.tuningSteps = juce::roundToInt (stepsPerSemitone * tuning->load());
        settings.board.beatsPerMinute = beatsPerMinute;
        return settings;
    }

private:
    using Value = std::atomic<float>*;

    static int whole (Value value) { return juce::roundToInt (value->load()); }
    static bool isOn (Value value) { return value->load() > 0.5f; }

    struct Oscillator
    {
        Value wave = nullptr;
        Value envelope = nullptr;
        Value lfo = nullptr;
        Value width = nullptr;
        Value source = nullptr;

        template <typename Get>
        void bind (const Get& get, const juce::String& id)
        {
            wave = get (id + "Wave");
            envelope = get (id + "Env");
            lfo = get (id + "Lfo");
            width = get (id + "Pw");
            source = get (id + "PwmSource");
        }

        BassStation::OscillatorKnobs read() const
        {
            BassStation::OscillatorKnobs knobs;
            knobs.isPulse = isOn (wave);
            knobs.envelopeDepth = envelope->load();
            knobs.lfoDepth = lfo->load();
            knobs.pulseWidth = width->load();
            knobs.pulseSource = (BassStation::PulseSource) whole (source);
            return knobs;
        }
    };

    struct Envelope
    {
        Value attack = nullptr;
        Value decay = nullptr;
        Value sustain = nullptr;
        Value release = nullptr;
        Value velocity = nullptr;

        template <typename Get>
        void bind (const Get& get, const juce::String& id)
        {
            attack = get (id + "Attack");
            decay = get (id + "Decay");
            sustain = get (id + "Sustain");
            release = get (id + "Release");
            velocity = get (id + "Velocity");
        }

        BassStation::EnvelopeKnobs read() const
        {
            return { attack->load(), decay->load(), sustain->load(), release->load(), velocity->load() };
        }
    };

    template <typename Get>
    void bindPanel (const Get& get)
    {
        portamento = get ("bsPortamento");
        lfoSpeed = get ("bsLfoSpeed");
        lfoDelay = get ("bsLfoDelay");
        lfoShape = get ("bsLfoShape");
        mix = get ("bsMix");
        detune = get ("bsDetune");
        semitone = get ("bsSemitone");
        range = get ("bsRange");
        sync = get ("bsSync");
        cutoff = get ("bsCutoff");
        resonance = get ("bsResonance");
        filterLfo = get ("bsModLfo");
        filterEnvelope = get ("bsModEnv2");
        filterSource = get ("bsModSource");
        slope = get ("bsSlope");
        triggering = get ("bsTriggering");
    }

    template <typename Get>
    void bindUtilities (const Get& get)
    {
        bendRange = get ("bsBend");
        wheelPitch = get ("bsWheelPitch");
        wheelFilter = get ("bsWheelFilter");
        touchPitch = get ("bsTouchPitch");
        breathPitch = get ("bsBreathPitch");
        touchFilter = get ("bsTouchFilter");
        breathFilter = get ("bsBreathFilter");
        touchBias = get ("bsTouchBias");
        breathBias = get ("bsBreathBias");
        lfoClock = get ("bsLfoClock");
        tuning = get ("bsTuning");
    }

    void readPanel (BassStation::Controls& controls) const
    {
        controls.portamento = portamento->load();
        controls.lfoSpeed = lfoSpeed->load();
        controls.lfoDelay = lfoDelay->load();
        controls.lfoShape = (BassStation::LfoShape) whole (lfoShape);
        controls.mix = mix->load();
        controls.detune = detune->load();
        controls.semitone = whole (semitone);
        controls.range = whole (range);
        controls.isSynced = isOn (sync);
        controls.cutoff = cutoff->load();
        controls.resonance = resonance->load();
        controls.filterLfoDepth = filterLfo->load();
        controls.filterEnvelopeDepth = filterEnvelope->load();
        controls.editsFilterEnvelope = isOn (filterSource);
        controls.is12dB = ! isOn (slope);
        controls.triggering = (BassStation::Triggering) whole (triggering);
    }

    void readUtilities (BassStation::Controls& controls) const
    {
        controls.bendRange = whole (bendRange);
        controls.wheelPitch = whole (wheelPitch);
        controls.wheelFilter = whole (wheelFilter);
        controls.touchPitch = whole (touchPitch);
        controls.breathPitch = whole (breathPitch);
        controls.touchFilter = whole (touchFilter);
        controls.breathFilter = whole (breathFilter);
        controls.touchBias = whole (touchBias);
        controls.breathBias = whole (breathBias);
        controls.lfoClock = whole (lfoClock);
    }

    std::array<Oscillator, 2> oscillators;
    std::array<Envelope, 2> envelopes;

    Value portamento = nullptr;
    Value lfoSpeed = nullptr;
    Value lfoDelay = nullptr;
    Value lfoShape = nullptr;
    Value mix = nullptr;
    Value detune = nullptr;
    Value semitone = nullptr;
    Value range = nullptr;
    Value sync = nullptr;
    Value cutoff = nullptr;
    Value resonance = nullptr;
    Value filterLfo = nullptr;
    Value filterEnvelope = nullptr;
    Value filterSource = nullptr;
    Value slope = nullptr;
    Value triggering = nullptr;

    Value bendRange = nullptr;
    Value wheelPitch = nullptr;
    Value wheelFilter = nullptr;
    Value touchPitch = nullptr;
    Value breathPitch = nullptr;
    Value touchFilter = nullptr;
    Value breathFilter = nullptr;
    Value touchBias = nullptr;
    Value breathBias = nullptr;
    Value lfoClock = nullptr;
    Value tuning = nullptr;

    Value external = nullptr;
    Value poly = nullptr;
    Value numVoices = nullptr;
};

//==============================================================================
// Ayuda de cada mando
inline juce::String help (const juce::String& id)
{
    static constexpr std::array<DeviceParams::HelpText, 50> texts {{
        { "bsPortamento", "Glide between notes. With Triggering on Autoglide, only legato notes glide.\nDefault: "
                          "0." },
        { "bsLfoSpeed", "Speed of the LFO. At 0 it stops.\nDefault: 5." },
        { "bsLfoDelay", "How long the LFO takes to come in after the note.\nDefault: 0." },
        { "bsLfoShape", "Shape of the LFO: random steps, triangle or saw.\nDefault: Triangle." },
        { "bsMix", "Blends the sources. 0: external input. 3.1: oscillator 1. 10: oscillator 2. In between, "
                   "both.\nDefault: 3.1." },
        { "bsOsc1Wave", "Wave of oscillator 1: saw or pulse.\nDefault: Saw." },
        { "bsOsc1Env", "How far envelope 2 moves the pitch of oscillator 1, up or down.\nDefault: 0." },
        { "bsOsc1Lfo", "How far the LFO moves the pitch of oscillator 1.\nDefault: 0." },
        { "bsOsc1Pw", "Pulse wave of oscillator 1. With Manual, its width: -5 is a square, 5 a very thin pulse. "
                      "With LFO or Env 2, how far they move it.\nDefault: -5." },
        { "bsOsc1PwmSource", "What moves the pulse width of oscillator 1: a fixed LFO of its own, the knob or "
                             "envelope 2.\nDefault: Manual." },
        { "bsDetune", "Tuning of oscillator 2 against oscillator 1: fine around the centre, up to "
                      "about 4 semitones at the ends.\nDefault: 0." },
        { "bsSemitone", "Raises oscillator 2 above oscillator 1, in semitones.\nDefault: 0." },
        { "bsRange", "Octave of oscillator 2. 8' is the same as oscillator 1.\nDefault: 8'." },
        { "bsSync", "Oscillator 1 restarts oscillator 2 on every cycle, for hard, vocal tones. Move the pitch of "
                    "oscillator 2 to hear it.\nDefault: Off." },
        { "bsOsc2Wave", "Wave of oscillator 2: saw or pulse.\nDefault: Saw." },
        { "bsOsc2Env", "How far envelope 2 moves the pitch of oscillator 2, up or down.\nDefault: 0." },
        { "bsOsc2Lfo", "How far the LFO moves the pitch of oscillator 2.\nDefault: 0." },
        { "bsOsc2Pw", "Pulse wave of oscillator 2. With Manual, its width: -5 is a square, 5 a very thin pulse. "
                      "With LFO or Env 2, how far they move it.\nDefault: -5." },
        { "bsOsc2PwmSource", "What moves the pulse width of oscillator 2: a fixed LFO of its own, the knob or "
                             "envelope 2.\nDefault: Manual." },
        { "bsCutoff", "Brightness of the low-pass filter.\nDefault: 10." },
        { "bsResonance", "Emphasis at the cutoff, up to whistling by itself. The oscillators get quieter as it "
                         "goes up, as on the original.\nDefault: 0." },
        { "bsModLfo", "How far the LFO moves the filter. It works at the same time as the depth of envelope "
                      "2.\nDefault: 0." },
        { "bsModEnv2", "How far envelope 2 moves the filter, up or down. With 12 dB, only up.\nDefault: 0." },
        { "bsModSource", "Which of the two depths the MOD DEPTH knob edits: LFO or Env 2. Both keep working. It "
                         "does not change the sound.\nDefault: Env 2." },
        { "bsSlope", "How steeply the filter cuts: 12 dB is softer, 24 dB is rounder and darker.\nDefault: 24 dB." },
        { "bsEnv1Attack", "How long the volume takes to rise.\nDefault: 0." },
        { "bsEnv1Decay", "How long the volume takes to fall to Sustain.\nDefault: 5." },
        { "bsEnv1Sustain", "Volume while the key is down.\nDefault: 10." },
        { "bsEnv1Release", "How long the volume takes to fall after the key.\nDefault: 2." },
        { "bsEnv1Velocity", "How much playing harder raises the volume.\nDefault: 0." },
        { "bsEnv2Attack", "How long envelope 2 takes to rise. It moves the filter, the pitch and the pulse "
                          "width.\nDefault: 0." },
        { "bsEnv2Decay", "How long envelope 2 takes to fall to its Sustain.\nDefault: 5." },
        { "bsEnv2Sustain", "Where envelope 2 stays while the key is down.\nDefault: 0." },
        { "bsEnv2Release", "How long envelope 2 takes to fall after the key.\nDefault: 2." },
        { "bsEnv2Velocity", "How much playing harder raises envelope 2.\nDefault: 0." },
        { "bsTriggering", "What legato notes do. Multi: they restart both envelopes. Single: they restart only "
                          "envelope 1. Autoglide: they restart neither, and only they glide with "
                          "Portamento.\nDefault: Multi." },
        { "bsBend", "How far the pitch wheel goes, in semitones.\nDefault: 2." },
        { "bsWheelPitch", "How much the modulation wheel adds LFO to the pitch.\nDefault: 5." },
        { "bsWheelFilter", "How much the modulation wheel adds LFO to the filter.\nDefault: 0." },
        { "bsTouchPitch", "What aftertouch does to the pitch, up or down.\nDefault: 0." },
        { "bsBreathPitch", "What the breath controller (CC 2) does to the pitch, up or down.\nDefault: 0." },
        { "bsTouchFilter", "What aftertouch does to the filter, up or down.\nDefault: 0." },
        { "bsBreathFilter", "What the breath controller (CC 2) does to the filter, up or down.\nDefault: 0." },
        { "bsTouchBias", "How much aftertouch raises the envelopes.\nDefault: 0." },
        { "bsBreathBias", "How much the breath controller (CC 2) raises the envelopes.\nDefault: 0." },
        { "bsLfoClock", "Locks the LFO to the tempo: MIDI clocks per cycle, 24 to a quarter note. Off: Speed sets "
                        "it.\nDefault: Off." },
        { "bsTuning", "Tunes the whole instrument, in semitones, in steps of 1/32 as on the original.\nDefault: 0." },
        { "bsExternal", "Feeds the audio input of KoniSynth through the filter. Turn Mix towards 0 to hear it, "
                        "and hold a note to open the volume.\nDefault: Off." },
        { "bsPoly", "Not on the original, which plays one note at a time. Poly plays several, each a whole Rack "
                    "with its own filter and envelopes.\nDefault: Off." },
        { "bsVoices", "How many notes Poly plays at once, 1 to 8. Only with Poly on.\nDefault: 4." },
    }};
    for (const auto& entry : texts)
        if (id == entry.id)
            return entry.text;
    return {};
}
} // namespace BassStationParams
