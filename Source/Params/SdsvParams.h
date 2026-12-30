// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Parámetros del Simmons SDS-V. Son 149 y casi todos se repiten por módulo y por memoria: sus ids, nombres y ayudas se
// componen aquí, y Layout.h, Params.h, Help.h y UI/SdsvFace.h los piden por número.
// La incluye KoniSynth.cpp detrás de Engines/Sdsv.h y antes de Layout.h.
#pragma once

#include <array>

namespace SdsvParams
{
static constexpr int numKnobs = 6;
static constexpr int numMemories = 4;

// La primera memoria es la de fábrica: el aparato no deja ajustarla desde el panel
static constexpr int firstEditableMemory = 1;
static constexpr int numEditableMemories = numMemories - firstEditableMemory;

static constexpr const char* outputId = "sdsvOutput";
static constexpr const char* pedalId = "sdsvPedal";

struct Name
{
    const char* id;
    const char* shown;
};

// En el orden de Sdsv::Module
inline const Name& moduleName (int module)
{
    static constexpr std::array<Name, Sdsv::numModules> names {{
        { "Bass", "Bass" },
        { "Snare", "Snare" },
        { "HighTom", "High Tom" },
        { "MediumTom", "Medium Tom" },
        { "LowTom", "Low Tom" },
        { "HiHat", "Hi-Hat" },
        { "Cymbal", "Cymbal" },
    }};
    return names[(size_t) module];
}

// Mandos de una memoria, de arriba abajo en el panel (el orden de Sdsv::Knobs). El último cambia en los dos módulos
// digitales, pero conserva el id
inline Name knobName (int module, int knob)
{
    static constexpr std::array<Name, numKnobs> names {{
        { "Noise", "Noise" },
        { "Tone", "Tone" },
        { "Bend", "Bend" },
        { "Decay", "Decay" },
        { "NoiseTone", "Noise/Tone" },
        { "ClickDrum", "Click/Drum" },
    }};
    constexpr int lastKnob = numKnobs - 1;
    const auto& name = names[(size_t) knob];
    if (knob == lastKnob && module == Sdsv::hihat)
        return { name.id, "Level" };
    if (knob == lastKnob && module == Sdsv::cymbal)
        return { name.id, "Bell/Cymbal" };
    return name;
}

//==============================================================================
// Ids. memory va de 0 a 3 y en el id se escribe como en el panel, de 1 a 4

inline juce::String moduleId (int module) { return juce::String ("sdsv") + moduleName (module).id; }
inline juce::String memoryId (int module) { return moduleId (module) + "Memory"; }
inline juce::String sensitivityId (int module) { return moduleId (module) + "Sens"; }
inline juce::String volumeId (int module) { return moduleId (module) + "Vol"; }

inline juce::String knobId (int module, int memory, int knob)
{
    return moduleId (module) + juce::String (memory + 1) + knobName (module, knob).id;
}

inline juce::String shownModule (int module) { return juce::String ("SDS-V ") + moduleName (module).shown; }

inline juce::String shownKnob (int module, int memory, int knob)
{
    return shownModule (module) + " M" + juce::String (memory + 1) + " " + knobName (module, knob).shown;
}

//==============================================================================
// Posición de los mandos

inline std::array<float, numKnobs> toArray (const Sdsv::Knobs& knobs)
{
    return { knobs.noise, knobs.tone, knobs.bend, knobs.decay, knobs.noiseTone, knobs.clickDrum };
}

inline Sdsv::Knobs fromArray (const std::array<float, numKnobs>& values)
{
    return { values[0], values[1], values[2], values[3], values[4], values[5] };
}

inline float knobDefault (int module, int memory, int knob)
{
    return toArray (Sdsv::startingKnobs (module, memory))[(size_t) knob];
}

// Los mandos vol no llegan al tope: queda margen para subir un módulo sobre los demás
static constexpr float defaultVolume = 0.7f;
static constexpr float defaultSensitivity = 0.5f;

//==============================================================================
// Ayuda de cada mando

inline const char* knobHelp (int module, int knob)
{
    static constexpr std::array<const char*, numKnobs> drums {
        "Brightness of the noise and of the click (cutoff of the noise filter).",
        "Pitch of the oscillator.",
        "How far the pitch falls after the hit.",
        "How long the sound lasts.",
        "Balance between the noise (left) and the tone (right).",
        "Balance between the click of the stick (left) and the drum (right).",
    };
    static constexpr std::array<const char*, numKnobs> digital {
        "Filter sweep. Right: from bright to dull. Centre: no sweep. Left: from dull to bright.",
        "Pitch: how fast the sound EPROM is read.",
        "Right: the pitch falls after the hit. Centre: it stays. Left: it climbs.",
        "How long the sound lasts.",
        "Balance between the noise (left) and the sound of the EPROM (right).",
        "Volume of the hi-hat.",
    };
    constexpr int lastKnob = numKnobs - 1;
    if (module == Sdsv::cymbal && knob == lastKnob)
        return "Balance between the bell (left) and the cymbal (right).";
    return Sdsv::partsOf (module).isDigital ? digital[(size_t) knob] : drums[(size_t) knob];
}

inline juce::String defaultText (float value)
{
    return "\nDefault: " + juce::String (juce::roundToInt (100.0f * value)) + " %.";
}

inline juce::String knobTooltip (int module, int memory, int knob)
{
    return shownModule (module) + ", memory " + juce::String (memory + 1) + ". " + knobHelp (module, knob)
           + "\nYou hear it with memory " + juce::String (memory + 1) + " selected."
           + defaultText (knobDefault (module, memory, knob));
}

inline juce::String moduleTooltip (const juce::String& id, int module)
{
    const auto name = shownModule (module);
    if (id == memoryId (module))
        return "Memory of the " + name + ".\n1: the factory sound, fixed as on the original. 2: the six knobs. "
                                         "3 and 4: the two columns of trimmers.\nDefault: 1.";
    if (id == sensitivityId (module))
        return name + " sens: how strongly its pad plays the module. It only affects the pads, not the keys or the "
                      "rhythms, as on the original." + defaultText (defaultSensitivity);
    if (id == volumeId (module))
        return name + " vol: its volume in the Mix output. The Stereo output ignores it, as on the original."
               + defaultText (defaultVolume);
    for (int memory = firstEditableMemory; memory < numMemories; ++memory)
        for (int knob = 0; knob < numKnobs; ++knob)
            if (id == knobId (module, memory, knob))
                return knobTooltip (module, memory, knob);
    return {};
}

// Texto de ayuda de un parámetro del SDS-V; vacío si no es suyo
inline juce::String help (const juce::String& id)
{
    if (id == outputId)
        return "Which output of the SDS-V you hear.\nMix: mono, with the vol knobs.\nStereo: each module has a fixed "
               "place and a fixed level, as on the original.\nDefault: Mix.";
    if (id == pedalId)
        return "Hi-hat pedal of the SDS-V, for the hi-hat pad.\nOpen: the hi-hat rings for its decay time.\nClosed: it "
               "is cut short. Closing it also makes a short sound, as on the original.\nDefault: Closed.";
    for (int module = 0; module < Sdsv::numModules; ++module)
        if (const auto text = moduleTooltip (id, module); text.isNotEmpty())
            return text;
    return {};
}
} // namespace SdsvParams
