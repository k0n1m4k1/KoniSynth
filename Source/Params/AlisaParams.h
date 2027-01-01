// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Parámetros de las Alisa 1377 y 1387 (motor 20): su registro, la lectura desde el hilo de audio, lo que da el circuito
// en unidades corrientes y la ayuda de cada mando. Layout.h, Params.h y Help.h solo llaman a addTo, Pointers y help.
// La incluye KoniSynth.cpp detrás de Params/DeviceParams.h y de Engines/Alisa.h, y antes de Layout.h.
// Los dos modelos comparten parámetros: cambiar de modelo no reescribe ningún valor. La rueda ГЛУБИНА de la 1387 no
// está aquí: es la rueda de modulación (CC 1).
#pragma once

#include <array>

namespace AlisaParams
{
//==============================================================================
// Registro de los parámetros

using Registrar = DeviceParams::Registrar;

inline void addOscillators (Registrar& add)
{
    add.number ("alTune", "Tune", { -1.0f, 1.0f }, 0.0f);
    add.dial ("alPortaTime", "Portamento", 0.0f);
    add.button ("alPortaOn", "Portamento On");
    add.button ("alTri", "Triangle");
    add.button ("alSaw", "Saw", true);
    add.button ("alPulse", "Pulse");
    add.dial ("alWidth", "Pulse Width", 0.0f);
    add.dial ("alPwm", "PWM", 0.0f);
    // Solo 1377
    add.button ("alOctUp1", "Octave Up +1");
    add.button ("alOctUp2", "Octave Up +2", true); // sin ella suena a 32', dos octavas por debajo de la nota MIDI
    add.button ("alHarmOn", "Harmonics On");
    add.dial ("alHarmonics", "Harmonics", 0.0f);
    add.dial ("alFm", "FM", 0.0f);
    // Solo 1387
    add.button ("alSync", "Sync");
    add.dial ("alInterval", "Interval", 0.0f);
    add.choice ("alWave2", "Generator 2 Wave", { "Triangle", "Square" });
    add.button ("alSub", "Subharmonic");
    add.button ("alReg32", "Register 32'");
    add.button ("alReg16", "Register 16'");
    add.button ("alReg8", "Register 8'", true);
    add.dial ("alMix1", "Generator 1 Level", 8.0f);
    add.dial ("alMix2", "Generator 2 Level", 0.0f);
    add.dial ("alNoise", "Noise Level", 0.0f);
}

inline void addModulation (Registrar& add)
{
    add.dial ("alLfoRate", "LFO Rate", 0.0f);
    add.choice ("alLfoWave", "LFO Wave", { "Triangle", "Square" });
    add.choice ("alLfoFast", "LFO Range", { "1 Hz", "10 Hz" });          // solo 1377
    add.button ("alLfoOn", "LFO On");                                     // solo 1377
    add.choice ("alModDest", "Modulation To", { "Generator", "Filter" }); // solo 1387
}

inline void addFilter (Registrar& add)
{
    add.dial ("alCutoff", "Cutoff", 5.0f);
    add.dial ("alReso", "Resonance", 0.0f);
    add.dial ("alFiltLfo", "Filter Vibrato", 0.0f);
    add.dial ("alTrack", "Tracking", 0.0f); // solo 1387
    add.button ("alFiltEnvOn", "Filter Contour On");
    add.number ("alFiltEnvAmt", "Filter Contour Amount", { -10.0f, 10.0f }, 0.0f); // solo 1387
    add.dial ("alFAttack", "Filter Attack", 0.0f);
    add.dial ("alFDecay", "Filter Decay", 0.0f);
    add.dial ("alFSustain", "Filter Sustain", 0.0f); // solo 1377
    add.dial ("alFRelease", "Filter Release", 0.0f); // solo 1377
}

inline void addOutput (Registrar& add)
{
    add.dial ("alAAttack", "Attack", 0.0f);
    add.dial ("alADecay", "Decay", 0.0f);
    add.dial ("alASustain", "Sustain", 10.0f);      // solo 1377
    add.button ("alSustainOn", "Sustain On", true); // solo 1387
    add.dial ("alARelease", "Release", 0.0f);
    add.dial ("alLevel", "Level", 8.0f);
    add.button ("alOutOn", "Output On", true);
}

inline void addTo (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    Registrar add (layout, "Alisa");
    // En el orden de Alisa::Model. Años: el museo virtual de radiotecnia rw6ase.narod.ru da la 1377 «posiblemente desde
    // 1980» (de ahí el «c.») y la 1387 desde 1982, como sequencer.de. Los anuncios de venta van de 1982 a 1989
    add.choice ("alModel", "Model", { "Alisa 1377 (c. 1980)", "Alisa 1387 (1982)" });
    addOscillators (add);
    addModulation (add);
    addFilter (add);
    addOutput (add);
    // Lo que no está en los aparatos
    add.dial ("alDrift", "Drift", 3.0f);
    add.button ("alPoly", "Poly");
    add.integer ("alVoices", "Poly Voices", 2, Alisa::Bank<Alisa::Circuit1377>::maxVoices, 4);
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
        for (auto& link : numberLinks)
            link.value = get (link.id);
        for (auto& link : switchLinks)
            link.value = get (link.id);
        model = get ("alModel");
        numVoices = get ("alVoices");
    }

    // wheel: rueda de modulación, de 0 a 1
    Alisa::Controls read (float wheel) const
    {
        Alisa::Controls controls;
        for (const auto& link : numberLinks)
            controls.*link.target = link.value->load();
        for (const auto& link : switchLinks)
            controls.*link.target = link.value->load() > 0.5f;
        controls.model = (Alisa::Model) juce::roundToInt (model->load());
        controls.numVoices = juce::roundToInt (numVoices->load());
        controls.modulationWheel = 10.0f * wheel;
        return controls;
    }

private:
    // Un parámetro y el campo de Alisa::Controls al que va
    template <typename Type>
    struct Link
    {
        const char* id;
        Type Alisa::Controls::* target;
        std::atomic<float>* value = nullptr;
    };

    using Controls = Alisa::Controls;

    std::array<Link<float>, 26> numberLinks {{
        { "alTune", &Controls::tune },
        { "alPortaTime", &Controls::portamento },
        { "alWidth", &Controls::pulseWidth },
        { "alPwm", &Controls::pulseModulation },
        { "alLfoRate", &Controls::lfoRate },
        { "alCutoff", &Controls::cutoff },
        { "alReso", &Controls::resonance },
        { "alFiltLfo", &Controls::filterVibrato },
        { "alFAttack", &Controls::filterAttack },
        { "alFDecay", &Controls::filterDecay },
        { "alAAttack", &Controls::attack },
        { "alADecay", &Controls::decay },
        { "alARelease", &Controls::release },
        { "alLevel", &Controls::level },
        { "alHarmonics", &Controls::harmonics },
        { "alFm", &Controls::frequencyModulation },
        { "alFSustain", &Controls::filterSustain },
        { "alFRelease", &Controls::filterRelease },
        { "alASustain", &Controls::sustain },
        { "alInterval", &Controls::interval },
        { "alMix1", &Controls::firstLevel },
        { "alMix2", &Controls::secondLevel },
        { "alNoise", &Controls::noiseLevel },
        { "alTrack", &Controls::tracking },
        { "alFiltEnvAmt", &Controls::contourAmount },
        { "alDrift", &Controls::drift },
    }};

    std::array<Link<bool>, 21> switchLinks {{
        { "alTri", &Controls::triangle },
        { "alSaw", &Controls::saw },
        { "alPulse", &Controls::pulse },
        { "alLfoWave", &Controls::lfoIsSquare },
        { "alFiltEnvOn", &Controls::filterContourOn },
        { "alOutOn", &Controls::outputOn },
        { "alLfoFast", &Controls::lfoIsFast },
        { "alLfoOn", &Controls::lfoOn },
        { "alOctUp1", &Controls::octaveUp1 },
        { "alOctUp2", &Controls::octaveUp2 },
        { "alHarmOn", &Controls::harmonicsOn },
        { "alPortaOn", &Controls::portamentoOn },
        { "alSync", &Controls::sync },
        { "alWave2", &Controls::secondIsSquare },
        { "alSub", &Controls::subharmonic },
        { "alReg32", &Controls::register32 },
        { "alReg16", &Controls::register16 },
        { "alReg8", &Controls::register8 },
        { "alSustainOn", &Controls::sustainOn },
        { "alModDest", &Controls::modulatesFilter },
        { "alPoly", &Controls::poly },
    }};

    std::atomic<float>* model = nullptr;
    std::atomic<float>* numVoices = nullptr;
};

//==============================================================================
// Lo que da el circuito, para la burbuja de cada perilla. La cifra del panel vale lo mismo en los dos modelos, pero no
// lo que hace

using CircuitText = juce::String (*) (const Alisa::Controls&);

inline bool is1377 (const Alisa::Controls& controls)
{
    return controls.model == Alisa::Model::alisa1377;
}

inline juce::String lfoText (const Alisa::Controls& controls)
{
    const auto law = is1377 (controls) ? Alisa::Circuit1377::lfoLaw (controls) : Alisa::Circuit1387::lfoLaw (controls);
    return DeviceParams::hertzText (law.hertz);
}

inline juce::String tuneText (const Alisa::Controls& controls)
{
    const auto octaves = is1377 (controls) ? Alisa::Circuit1377::settingsFor (controls).tuneOctaves
                                           : Alisa::Circuit1387::settingsFor (controls).tuneOctaves;
    return DeviceParams::semitonesText (12.0 * octaves);
}

// El corte en reposo: con la tecla más grave y sin contorno ni modulación
inline juce::String cutoffText (const Alisa::Controls& controls)
{
    const auto octaves = is1377 (controls) ? Alisa::Circuit1377::settingsFor (controls).cutoffOctaves
                                           : Alisa::Circuit1387::settingsFor (controls).cutoffOctaves;
    return DeviceParams::hertzText (std::exp2 (octaves));
}

inline juce::String intervalText (const Alisa::Controls& controls)
{
    const auto ratio = Alisa::Circuit1387::settingsFor (controls).intervalRatio;
    return DeviceParams::semitonesText (12.0 * std::log2 (ratio));
}

// Frecuencia a la que se piden las velocidades de los contornos. Las exponenciales son exactas: da igual cuál
static constexpr double contourRate = 1000.0;

inline Alisa::ContourTimes timesOf (const Alisa::Controls& controls, bool isFilter)
{
    if (is1377 (controls))
    {
        const auto perBlock = Alisa::Circuit1377::perBlockFor (controls, contourRate, contourRate);
        const auto& rates = isFilter ? perBlock.filter : perBlock.amplitude;
        return Alisa::Contour1377::timesFor (rates, 1.0 / contourRate);
    }
    const auto perBlock = Alisa::Circuit1387::perBlockFor (controls, contourRate, contourRate);
    const auto& rates = isFilter ? perBlock.filter : perBlock.amplitude;
    return Alisa::Contour1387::timesFor (rates, 1.0 / contourRate);
}

inline juce::String filterAttackText (const Alisa::Controls& controls)
{
    return DeviceParams::secondsText (timesOf (controls, true).attack);
}

inline juce::String filterDecayText (const Alisa::Controls& controls)
{
    return DeviceParams::secondsText (timesOf (controls, true).decay);
}

inline juce::String filterReleaseText (const Alisa::Controls& controls)
{
    return DeviceParams::secondsText (timesOf (controls, true).release);
}

inline juce::String attackText (const Alisa::Controls& controls)
{
    return DeviceParams::secondsText (timesOf (controls, false).attack);
}

inline juce::String decayText (const Alisa::Controls& controls)
{
    return DeviceParams::secondsText (timesOf (controls, false).decay);
}

inline juce::String releaseText (const Alisa::Controls& controls)
{
    return DeviceParams::secondsText (timesOf (controls, false).release);
}

//==============================================================================
// Ayuda de cada mando
inline juce::String help (const juce::String& id)
{
    static constexpr std::array<DeviceParams::HelpText, 49> texts {{
        { "alModel", "Which Alisa you play. They share the name, not the circuit.\nAlisa 1377: one oscillator with "
                     "four waves, a wave folder and two full contours.\nAlisa 1387: two oscillators with sync, "
                     "subharmonics, noise and a modulation wheel.\nControls both have keep their value when you "
                     "switch.\nDefault: Alisa 1377 (c. 1980)." },
        { "alTune", "Tunes the whole instrument, a little under two semitones each way.\nDefault: 0." },
        { "alPortaTime", "Glide between notes, at a nearly constant speed: at 10, about half a second per octave going "
                         "up and a bit more going down. On the 1387 it needs its On button.\nDefault: 0." },
        { "alPortaOn", "Switches the portamento on. Only on the 1387.\nDefault: Off." },
        { "alTri", "Triangle wave: soft, almost a sine. Press several waves to average them.\nDefault: Off." },
        { "alSaw", "The saw of the original: half a ramp and half silence, rich in even harmonics. Press several waves "
                   "to average them.\nDefault: On." },
        { "alPulse", "Pulse wave. Pulse Width sets its shape. Press several waves to average them.\nDefault: Off." },
        { "alWidth", "Width of the pulse. The two models turn the opposite way: on the 1377, 0 is a square and 10 a "
                     "thin pulse. On the 1387, 0 is a thin pulse and 10 a square.\nDefault: 0." },
        { "alPwm", "How far the LFO moves the pulse width. The thinner the pulse, the less it does, as on the "
                   "original.\nDefault: 0." },
        { "alOctUp1", "One octave up. No effect with +2 pressed. With neither, it plays two octaves below the key "
                      "(32'). Only on the 1377.\nDefault: Off." },
        { "alOctUp2", "Two octaves up: the note you play. It overrides +1. Only on the 1377.\nDefault: On." },
        { "alHarmOn", "The fourth wave: a folded triangle that follows the amplifier contour, so it gets duller as the "
                      "note fades. Only on the 1377.\nDefault: Off." },
        { "alHarmonics", "How much the fourth wave folds: from almost silent to very bright. Only on the 1377."
                         "\nDefault: 0." },
        { "alFm", "How far the LFO moves the pitch. Needs the LFO on. Only on the 1377.\nDefault: 0." },
        { "alSync", "Locks generator 2 to generator 1. It reverses the ramp instead of restarting it, so the tone "
                    "depends on where it locks, as on the original. Only on the 1387.\nDefault: Off." },
        { "alInterval", "Raises generator 2 above generator 1, from unison to almost an octave. Only on the 1387."
                        "\nDefault: 0." },
        { "alWave2", "Wave of generator 2: triangle or square. Its square is not even: 71 % of the cycle is high. Only "
                     "on the 1387.\nDefault: Triangle." },
        { "alSub", "Adds one octave below to each generator. Only on the 1387.\nDefault: Off." },
        { "alReg32", "Register of both generators, two octaves below the key. Press several registers to average them. "
                     "Only on the 1387.\nDefault: Off." },
        { "alReg16", "Register of both generators, one octave below the key. Press several registers to average them. "
                     "Only on the 1387.\nDefault: Off." },
        { "alReg8", "Register of both generators, at the key's pitch. Press several registers to average them. With "
                    "none, only the subharmonic and the noise are left. Only on the 1387.\nDefault: On." },
        { "alMix1", "Level of generator 1. Only on the 1387.\nDefault: 8." },
        { "alMix2", "Level of generator 2. If you hear only a click, press On in Filter Contour: with it released, "
                    "that contour sets this level and it fades out. Only on the 1387.\nDefault: 0." },
        { "alNoise", "Level of the noise. If you hear only a click, press On in Filter Contour: with it released, that "
                     "contour sets this level and it fades out. Only on the 1387.\nDefault: 0." },
        { "alLfoRate", "Speed of the LFO: up to 10 or 105 Hz on the 1377, by its range, and up to 54 Hz on the 1387."
                       "\nDefault: 0." },
        { "alLfoWave", "Shape of the LFO: triangle, or a square with rounded corners.\nDefault: Triangle." },
        { "alLfoFast", "Range of the LFO: 10 Hz runs eleven times faster than 1 Hz. Only on the 1377."
                       "\nDefault: 1 Hz." },
        { "alLfoOn", "Switches all the modulation at once: FM, PWM and the filter's Vibrato. Only on the 1377."
                     "\nDefault: Off." },
        { "alModDest", "Where the modulation wheel sends the LFO: the pitch of both generators, or the filter through "
                       "Vibration. PWM does not depend on it. Only on the 1387.\nDefault: Generator." },
        { "alCutoff", "Brightness of the low-pass filter.\nDefault: 5." },
        { "alReso", "Resonance. From 7 on the 1377 and from 8 on the 1387, the filter whistles by itself."
                    "\nDefault: 0." },
        { "alFiltLfo", "How far the LFO moves the filter. The 1377 needs its LFO on. The 1387 needs the modulation "
                       "wheel up and its switch on Filter.\nDefault: 0." },
        { "alTrack", "How much the filter follows the keyboard. Only on the 1387.\nDefault: 0." },
        { "alFiltEnvOn", "1377: pressed, the filter follows its contour. Released, it follows the keyboard.\n1387: "
                         "pressed, the contour moves the filter. Released, it sets the level of generator 2 and the "
                         "noise instead.\nDefault: Off." },
        { "alFiltEnvAmt", "How far the contour moves the filter, up or down. Needs its On button. Only on the 1387."
                          "\nDefault: 0." },
        { "alFAttack", "How long the filter contour takes to rise.\nDefault: 0." },
        { "alFDecay", "How long the filter contour takes to fall. On the 1387 it also sets the release.\nDefault: 0." },
        { "alFSustain", "Where the filter contour stays while the key is down. Only on the 1377.\nDefault: 0." },
        { "alFRelease", "How long the filter contour takes to fall after the key. Never longer than Decay, as on the "
                        "original. Only on the 1377.\nDefault: 0." },
        { "alAAttack", "How long the volume takes to rise.\nDefault: 0." },
        { "alADecay", "How long the volume takes to fall while the key is down.\nDefault: 0." },
        { "alASustain", "Volume while the key is down. Only on the 1377.\nDefault: 10." },
        { "alSustainOn", "On: the sound holds while the key is down. Off: it fades with Decay. Only on the 1387."
                         "\nDefault: On." },
        { "alARelease", "How long the volume takes to fall after the key. On the 1377 it is never longer than Decay, "
                        "as on the original: raise both.\nDefault: 0." },
        { "alLevel", "Output level.\nDefault: 8." },
        { "alOutOn", "Output switch. Off is silent.\nDefault: On." },
        { "alDrift", "Slow drift of the tuning. The originals have it, but no control for it. At 10, as much as the "
                     "1377's manual allows: about 9 cents.\nDefault: 3." },
        { "alPoly", "Not on the originals, which play one note at a time: the lowest key on the 1377, the highest on "
                    "the 1387. Poly plays several, each with its own oscillators, filter and contours."
                    "\nDefault: Off." },
        { "alVoices", "How many notes Poly plays at once, 2 to 8. Only with Poly on.\nDefault: 4." },
    }};
    for (const auto& entry : texts)
        if (id == entry.id)
            return entry.text;
    return {};
}
} // namespace AlisaParams
