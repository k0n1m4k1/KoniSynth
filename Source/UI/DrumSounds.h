// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación (tras UI/RhythmEditor.h). No es una cabecera
// independiente.
#pragma once

//==============================================================================
// Los golpes que puede tocar ahora el motor elegido, con su nota: en la Drum Machine, los del kit (lo sabe su mapa de
// teclas, gmVoice); en las partes de ritmo del MT-32 y del GUS, los de General MIDI
class DrumSounds
{
public:
    struct Sound
    {
        int note = 0;
        juce::String name;
        bool operator== (const Sound&) const = default;
    };

    explicit DrumSounds (APVTS& parameters) : state (parameters) {}

    // Uno por sonido, aunque lo toquen varias notas; de la nota más grave a la más aguda
    std::vector<Sound> list() const
    {
        std::vector<Sound> sounds;
        std::set<int> listed;
        for (int note = firstNote; note <= lastNote; ++note)
            if (const auto voice = voiceOf (note); voice >= 0 && listed.insert (voice).second)
                sounds.push_back ({ usualNote (note), nameOf (note) });
        return sounds;
    }

    bool isSameSound (int note, int other) const { return voiceOf (note) >= 0 && voiceOf (note) == voiceOf (other); }
    bool canPlay (int note) const { return voiceOf (note) >= 0; }

    juce::String nameOf (int note) const
    {
        const auto kit = currentKit();
        if (kit == noKit)
            return generalName (note);
        if (kit == kitDmx && noteMap() == panelKeys) // las 24 teclas del aparato: sus notas no siguen General MIDI
            return "Key " + juce::String (note - firstPanelNote + 1);
        const auto voice = voiceOf (note);
        for (int lane = 0; lane < (int) DrumSlot::Bass; ++lane)
            if ((drumKitInfo (kit).lanes & laneBit ((DrumSlot) lane)) != 0 && slotVoice (kit, (DrumSlot) lane) == voice)
                return RhythmEditor::drumLaneName (kit, lane);
        return generalName (note); // sin carril en el editor de ritmos: congas de la 808, campana y pedal del SDS-V...
    }

private:
    static constexpr int firstNote = 35, lastNote = 82; // las de percusión de General MIDI y el shaker de GM2
    static constexpr int noKit = -1, panelKeys = 1, firstPanelNote = 36;

    int value (const char* parameterId) const
    {
        return juce::roundToInt (state.getRawParameterValue (parameterId)->load());
    }

    int currentKit() const
    {
        constexpr int drumMachineIndex = 5;
        return value ("engine") == drumMachineIndex ? kitFromModel ((float) value ("drumModel")) : noKit;
    }

    int noteMap() const // mapa de teclas de los kits que tienen dos
    {
        switch (currentKit())
        {
            case kitDmx: return value ("dmxNoteMap");
            case kit707: return value ("d707NoteMap");
            case kit727: return value ("d727NoteMap");
            default:     return 0;
        }
    }

    int voiceOf (int note) const // -1: esa nota no suena
    {
        const auto kit = currentKit();
        return kit == noKit ? note : gmVoice (kit, note, noteMap());
    }

    // El bombo está en las notas 35 y 36 en casi todos los kits: se ofrece la 36, que es la habitual
    int usualNote (int note) const { return note == 35 && isSameSound (35, 36) ? 36 : note; }

    static juce::String generalName (int note)
    {
        const auto* name = juce::MidiMessage::getRhythmInstrumentName (note);
        return name != nullptr ? juce::String (name) : juce::MidiMessage::getMidiNoteName (note, true, true, 4);
    }

    APVTS& state;
};
