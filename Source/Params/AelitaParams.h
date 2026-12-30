// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Parámetros de la Aelita (motor 19): su registro, la lectura desde el hilo de audio y la ayuda de cada mando.
// Layout.h, Params.h y Help.h solo llaman a addTo, Pointers y help.
// La incluye KoniSynth.cpp detrás de Params/Attributes.h (parsing) y de Engines/Aelita.h, y antes de Layout.h.
// VOLUME, el mando del altavoz, no está aquí: es el Output Gain común (outputGain).
#pragma once

#include <array>

namespace AelitaParams
{
// Escalas impresas en el panel. En los deslizadores verticales el 0 está arriba
static constexpr float topDial = 10.0f;
static constexpr float tuneRange = 5.0f;

// Mandos que hay una vez por voz: aeTune1, aeTune2, aeTune3...
inline juce::String voiceId (const char* name, size_t oscillator)
{
    return juce::String ("ae") + name + juce::String ((int) oscillator + 1);
}

//==============================================================================
// Texto de los valores: la cifra del panel y, entre paréntesis, lo que da el circuito. Sin kHz: parsing lee la cifra
// del principio, pero multiplicaría por mil si viera esa unidad

inline juce::String secondsText (double seconds)
{
    if (seconds < 1.0)
        return juce::String (juce::roundToInt (1000.0 * seconds)) + " ms";
    return juce::String (seconds, 2) + " s";
}

inline juce::String hertzText (double hertz)
{
    return juce::String (hertz, hertz < 100.0 ? 1 : 0) + " Hz";
}

inline juce::String semitonesText (double semitones)
{
    return (semitones > 0.0 ? "+" : "") + juce::String (semitones, 2) + " st";
}

inline juce::String timeText (float dial)
{
    return secondsText (Aelita::envelopeSeconds (dial));
}

// Con el triángulo y la cuadrada. Las rampas van a cerca del doble
inline juce::String lfoRateText (float dial)
{
    return hertzText (Aelita::lfoHertz (dial, Aelita::LfoWave::triangle));
}

// El corte en reposo: sin envolvente, trémolo ni teclado
inline juce::String cutoffText (float dial)
{
    Aelita::FilterSettings settings;
    settings.cutoff = dial;
    return hertzText (Aelita::cutoffHertz (settings, {}, 0.0, 0.0));
}

inline juce::String tuneText (float dial)
{
    return semitonesText (Aelita::tuneSemitones (dial));
}

inline juce::String masterTuneText (float dial)
{
    return semitonesText (Aelita::masterSemitones (dial));
}

//==============================================================================
// Registro de los parámetros

using Law = juce::String (*) (float);

inline juce::AudioParameterFloatAttributes dialAttributes (Law law)
{
    const auto toText = [law] (float value, int)
    {
        const auto dial = juce::String (value, 1);
        return law == nullptr ? dial : dial + " (" + law (value) + ")";
    };
    return parsing (juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText));
}

inline juce::AudioParameterFloatAttributes percentAttributes()
{
    const auto toText = [] (float value, int)
    {
        return juce::String (juce::roundToInt (100.0f * value)) + " %";
    };
    return parsing (juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText));
}

class Registrar
{
public:
    explicit Registrar (juce::AudioProcessorValueTreeState::ParameterLayout& layoutToFill) : layout (layoutToFill) {}

    void dial (const juce::String& id, const juce::String& name, float defaultValue, Law law = nullptr)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, "Aelita " + name, juce::NormalisableRange<float> (0.0f, topDial), defaultValue,
            dialAttributes (law)));
    }

    void tune (const juce::String& id, const juce::String& name, Law law)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, "Aelita " + name, juce::NormalisableRange<float> (-tuneRange, tuneRange), 0.0f,
            dialAttributes (law)));
    }

    void percent (const juce::String& id, const juce::String& name, float defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, "Aelita " + name, juce::NormalisableRange<float> (0.0f, 1.0f), defaultValue,
            percentAttributes()));
    }

    void button (const juce::String& id, const juce::String& name, bool isOnByDefault = false)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, "Aelita " + name,
                                                                isOnByDefault));
    }

    void choice (const juce::String& id, const juce::String& name, const juce::StringArray& options,
                 int defaultIndex = 0)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, "Aelita " + name,
                                                                  options, defaultIndex));
    }

    void integer (const juce::String& id, const juce::String& name, int lowest, int highest, int defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, "Aelita " + name, lowest,
                                                               highest, defaultValue));
    }

private:
    juce::AudioProcessorValueTreeState::ParameterLayout& layout;
};

// Las opciones de cada lista van en el orden de su enum de Aelita.h
inline void addVoice (Registrar& add, size_t oscillator)
{
    const auto isFirst = oscillator == 0; // la voz 1 suena de partida; en el ajuste inicial del manual no suena ninguna
    const auto name = "Voice " + juce::String ((int) oscillator + 1) + " ";
    add.tune (voiceId ("Tune", oscillator), name + "Tune", tuneText);
    add.choice (voiceId ("Reg", oscillator), name + "Register", { "32'", "16'", "8'", "4'", "2'" },
                (int) Aelita::Footage::feet8);
    add.choice (voiceId ("Wave", oscillator), name + "Timbre", { "Square", "Pulse", "Saw" });
    add.button (voiceId ("Vib", oscillator), name + "Vibrato");
    add.dial (voiceId ("Vol", oscillator), name + "Volume", isFirst ? topDial : 0.0f);
    add.button (voiceId ("On", oscillator), name + "On", isFirst);
}

inline void addModulation (Registrar& add)
{
    add.dial ("aeLfoRate", "LFO Rate", 0.0f, lfoRateText);
    add.choice ("aeLfoWave", "LFO Wave", { "Triangle", "Square", "Ramp Up", "Ramp Down" });
    add.dial ("aeVibDepth", "Vibrato Depth", 0.0f);
    add.button ("aeTremolo", "Tremolo");
    add.dial ("aeTremDepth", "Tremolo Depth", 0.0f);
    add.button ("aeMod13", "Mod 1*3");
}

inline void addFilter (Registrar& add)
{
    add.dial ("aeCutoff", "Cutoff", 0.0f, cutoffText);
    add.dial ("aeRes", "Resonance", 0.0f);
    add.dial ("aeEnvDepth", "Timbre Envelope Depth", 0.0f);
    add.button ("aeKbd1", "Keyboard Control 1");
    add.button ("aeKbd2", "Keyboard Control 2");
}

inline void addEnvelopes (Registrar& add)
{
    add.dial ("aeFAttack", "Timbre Attack", 0.0f, timeText);
    add.dial ("aeFDecay", "Timbre Decay", 0.0f, timeText);
    add.dial ("aeFLevel", "Timbre Level", topDial);
    add.dial ("aeAttack", "Volume Attack", 0.0f, timeText);
    add.dial ("aeDecay", "Volume Decay", 0.0f, timeText);
    add.dial ("aeLevel", "Volume Level", topDial);
    add.button ("aeShortDecay", "Short Decay", true);
}

inline void addExtras (Registrar& add)
{
    add.button ("aePoly", "Poly");
    add.integer ("aeVoices", "Poly Voices", 2, Aelita::maxVoices, 4);
    add.percent ("aeDrift", "Drift", 0.0f);
}

inline void addTo (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    Registrar add (layout);
    add.tune ("aeTune", "Master Tune", masterTuneText);
    for (size_t oscillator = 0; oscillator < Aelita::numOscillators; ++oscillator)
        addVoice (add, oscillator);
    add.dial ("aeVol16", "Unison 16' Volume", 0.0f);
    add.choice ("aeUnison", "Voices / Unison", { "Voices", "Unison" });
    add.button ("aeStrings", "Strings");
    addModulation (add);
    addFilter (add);
    addEnvelopes (add);
    add.percent ("aePedal", "Volume Pedal", 1.0f);
    addExtras (add);
}

//==============================================================================
// Lectura desde el hilo de audio, sin bloqueo
struct Pointers
{
    using Value = std::atomic<float>*;

    struct Voice
    {
        Value tune = nullptr;
        Value footage = nullptr;
        Value wave = nullptr;
        Value hasVibrato = nullptr;
        Value volume = nullptr;
        Value isOn = nullptr;
    };

    struct Envelope
    {
        Value attack = nullptr;
        Value decay = nullptr;
        Value level = nullptr;
    };

    // get: del id al valor del parámetro
    template <typename Get>
    void bind (const Get& get)
    {
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i] = { get (voiceId ("Tune", i)), get (voiceId ("Reg", i)), get (voiceId ("Wave", i)),
                          get (voiceId ("Vib", i)), get (voiceId ("Vol", i)), get (voiceId ("On", i)) };
        timbre = { get ("aeFAttack"), get ("aeFDecay"), get ("aeFLevel") };
        volume = { get ("aeAttack"), get ("aeDecay"), get ("aeLevel") };
        masterTune = get ("aeTune");
        volume16 = get ("aeVol16");
        isUnison = get ("aeUnison");
        hasStrings = get ("aeStrings");
        hasShortDecay = get ("aeShortDecay");
        isModulated = get ("aeMod13");
        lfoRate = get ("aeLfoRate");
        lfoWave = get ("aeLfoWave");
        vibratoDepth = get ("aeVibDepth");
        hasTremolo = get ("aeTremolo");
        tremoloDepth = get ("aeTremDepth");
        cutoff = get ("aeCutoff");
        resonance = get ("aeRes");
        envelopeDepth = get ("aeEnvDepth");
        keyboardControl1 = get ("aeKbd1");
        keyboardControl2 = get ("aeKbd2");
        pedal = get ("aePedal");
        isPoly = get ("aePoly");
        numVoices = get ("aeVoices");
        drift = get ("aeDrift");
    }

    Aelita::Controls read() const
    {
        Aelita::Controls controls;
        controls.masterTune = masterTune->load();
        for (size_t i = 0; i < voices.size(); ++i)
            controls.oscillators[i] = readVoice (voices[i]);
        controls.volume16 = volume16->load();
        controls.isUnison = isOn (isUnison);
        controls.hasStrings = isOn (hasStrings);
        controls.hasShortDecay = isOn (hasShortDecay);
        controls.isModulated = isOn (isModulated);
        controls.lfoRate = lfoRate->load();
        controls.lfoWave = (Aelita::LfoWave) indexOf (lfoWave);
        controls.vibratoDepth = vibratoDepth->load();
        controls.hasTremolo = isOn (hasTremolo);
        controls.tremoloDepth = tremoloDepth->load();
        controls.cutoff = cutoff->load();
        controls.resonance = resonance->load();
        controls.envelopeDepth = envelopeDepth->load();
        controls.keyboardControl1 = isOn (keyboardControl1);
        controls.keyboardControl2 = isOn (keyboardControl2);
        controls.timbre = readEnvelope (timbre);
        controls.volume = readEnvelope (volume);
        controls.pedal = 100.0f * pedal->load(); // el motor los quiere en tanto por ciento
        controls.isPoly = isOn (isPoly);
        controls.numVoices = indexOf (numVoices);
        controls.drift = 100.0f * drift->load();
        return controls;
    }

private:
    static bool isOn (Value value) { return value->load() > 0.5f; }
    static int indexOf (Value value) { return juce::roundToInt (value->load()); }

    static Aelita::OscillatorControls readVoice (const Voice& voice)
    {
        return { voice.tune->load(), (Aelita::Footage) indexOf (voice.footage), (Aelita::Wave) indexOf (voice.wave),
                 isOn (voice.hasVibrato), voice.volume->load(), isOn (voice.isOn) };
    }

    static Aelita::EnvelopeControls readEnvelope (const Envelope& envelope)
    {
        return { envelope.attack->load(), envelope.decay->load(), envelope.level->load() };
    }

    std::array<Voice, Aelita::numOscillators> voices;
    Envelope timbre;
    Envelope volume;
    Value masterTune = nullptr;
    Value volume16 = nullptr;
    Value isUnison = nullptr;
    Value hasStrings = nullptr;
    Value hasShortDecay = nullptr;
    Value isModulated = nullptr;
    Value lfoRate = nullptr;
    Value lfoWave = nullptr;
    Value vibratoDepth = nullptr;
    Value hasTremolo = nullptr;
    Value tremoloDepth = nullptr;
    Value cutoff = nullptr;
    Value resonance = nullptr;
    Value envelopeDepth = nullptr;
    Value keyboardControl1 = nullptr;
    Value keyboardControl2 = nullptr;
    Value pedal = nullptr;
    Value isPoly = nullptr;
    Value numVoices = nullptr;
    Value drift = nullptr;
};

//==============================================================================
// Ayuda de cada mando

struct HelpText
{
    const char* id;
    const char* text;
};

inline juce::String voiceHelp (const juce::String& id, size_t oscillator)
{
    static constexpr std::array<const char*, Aelita::numOscillators> unisonRows { "2'", "4'", "8'" };
    const auto name = "Voice " + juce::String ((int) oscillator + 1);
    const auto isFirst = oscillator == 0;
    if (id == voiceId ("Tune", oscillator))
        return name + " tuning: down a fourth or up a fifth.\nDefault: 0.";
    if (id == voiceId ("Reg", oscillator))
        return name + " register: its octave, from 32' (lowest) to 2' (highest).\nNo effect in Unison.\nDefault: 8'.";
    if (id == voiceId ("Wave", oscillator))
        return name + " timbre: square (clarinet), narrow pulse (horn) or saw (reeds). The saw has eight steps, as on "
                      "the original.\nNo effect in Unison.\nDefault: Square.";
    if (id == voiceId ("Vib", oscillator))
        return "Vibrato on " + name.toLowerCase() + ". Set how much with Vibrato Depth.\nDefault: Off.";
    if (id == voiceId ("Vol", oscillator))
        return name + " volume. In Unison, the volume of the three voices together at " + unisonRows[oscillator]
               + ".\nNeeds its On button.\nDefault: " + (isFirst ? "10." : "0.");
    if (id == voiceId ("On", oscillator))
        return "Sends " + name.toLowerCase() + " to the mix. In Unison, it switches the " + unisonRows[oscillator]
               + " octave.\nDefault: " + (isFirst ? "On." : "Off.");
    return {};
}

inline juce::String help (const juce::String& id)
{
    static constexpr std::array<HelpText, 26> texts {{
        { "aeTune", "Tunes the whole instrument, 1.3 semitones each way.\nDefault: 0." },
        { "aeVol16", "Volume of the 16' octave. It only works in Unison.\nDefault: 0." },
        { "aeUnison", "Voices: each voice has its own register and timbre.\nUnison: the three voices play together in "
                      "four octaves, as narrow pulses. The volume sliders then set the octaves.\nDefault: Voices." },
        { "aeStrings", "A slow vibrato of its own that moves voices 2 and 3, each at its own pace. With Unison it "
                       "makes a string section.\nDefault: Off." },
        { "aeMod13", "Voice 3 modulates the pitch of voice 1: metallic, ring-like sounds. It works even with voice 3 "
                     "off, and its register changes the sound.\nDefault: Off." },
        { "aeLfoRate", "Speed of the vibrato and the tremolo. The two ramps run at about twice the speed shown."
                       "\nDefault: 0." },
        { "aeLfoWave", "Shape of the vibrato and the tremolo: triangle, square, ramp up or ramp down."
                       "\nDefault: Triangle." },
        { "aeVibDepth", "How far the vibrato moves the pitch, in the voices with their Vibrato button on."
                        "\nDefault: 0." },
        { "aeTremolo", "The LFO moves the filter: the timbre pulses, not the volume.\nDefault: Off." },
        { "aeTremDepth", "How far the tremolo moves the filter. Needs the Tremolo button.\nDefault: 0." },
        { "aeCutoff", "Brightness of the filter. As on the original, 0 is the brightest and 10 the softest."
                      "\nDefault: 0." },
        { "aeRes", "Resonance: it stresses the harmonics near the cutoff. At the very end the filter whistles by "
                   "itself, as a fourth voice that Cutoff tunes.\nDefault: 0." },
        { "aeEnvDepth", "How far the timbre envelope opens the filter. At 0 its Attack, Decay and Level do nothing."
                        "\nDefault: 0." },
        { "aeKbd1", "The filter follows the keyboard. Both off: high notes sound softer. One on: the timbre stays "
                    "about the same. Both on: high notes sound brighter.\nDefault: Off." },
        { "aeKbd2", "The same as Keyboard Control 1. With both on, high notes sound brighter.\nDefault: Off." },
        { "aeFAttack", "How long the timbre takes to open.\nDefault: 0." },
        { "aeFDecay", "How long the timbre takes to fall to Level and, on release, to close. Short Decay cuts the "
                      "release.\nDefault: 0." },
        { "aeFLevel", "Where the timbre stays while the key is down.\nDefault: 10." },
        { "aeAttack", "How long the volume takes to rise.\nDefault: 0." },
        { "aeDecay", "How long the volume takes to fall to Level and, on release, to silence. Short Decay cuts the "
                     "release.\nDefault: 0." },
        { "aeLevel", "Volume while the key is down.\nDefault: 10." },
        { "aeShortDecay", "On: the note stops as soon as you release the key. Off: it fades with Decay."
                          "\nDefault: On." },
        { "aePedal", "The volume pedal. It works with a lamp and light sensors, so the volume follows it with a slight "
                     "delay, as on the original.\nDefault: 100 %." },
        { "aePoly", "Not on the original, which plays one note at a time: the highest key. Poly plays several notes, "
                    "each with its own voices, filter and envelopes.\nDefault: Off." },
        { "aeVoices", "How many notes Poly plays at once, 2 to 8. Only with Poly on.\nDefault: 4." },
        { "aeDrift", "Not on the original panel. Slow random detuning of the oscillators.\nDefault: 0 %." },
    }};
    for (const auto& entry : texts)
        if (id == entry.id)
            return entry.text;
    for (size_t oscillator = 0; oscillator < Aelita::numOscillators; ++oscillator)
        if (const auto text = voiceHelp (id, oscillator); text.isNotEmpty())
            return text;
    return {};
}
} // namespace AelitaParams
