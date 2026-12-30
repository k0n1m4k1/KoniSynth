// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Se incluye desde KoniSynth.cpp, dentro de la misma unidad de compilación. No es una cabecera independiente.
#pragma once

//==============================================================================
// Lo que el DDSP Neural Network añade al pad X/Y (UI/NoteFace.h): zonas con el registro que canta cada altura (Auto by pitch: una
// octava por registro; la primera y la última llegan al borde) o la tesitura entrenada del elegido. Se enciende el registro que
// suena de verdad: el motor lo elige al empezar la nota y lo mantiene al arrastrar. Con Auto Harmony el pad lleva la parte de
// Lead y la rejilla marca los grados de su escala
class DdspPadZones
{
public:
    struct Zone
    {
        juce::String name, brief, detail;     // brief: si el nombre no cabe; detail: su tramo ("C3-B3"), si cabe
        float fromNote = 0.0f, toNote = 0.0f; // semitonos MIDI
        bool sounding = false;
        bool operator== (const Zone&) const = default;
    };
    struct Scene
    {
        std::vector<Zone> zones;
        int scaleMask = 0, scaleRoot = 0;     // la de Auto Harmony; máscara 0, sin ella
        juce::String remark;                  // para la lectura
        bool loaded = false;                  // sin modelo de esa familia, el pad no suena
        bool operator== (const Scene&) const = default;
    };

    explicit DdspPadZones (KoniSynthProcessor& processor) : koni (processor), state (processor.apvts) {}

    // Abreviatura inequívoca del nombre de un registro, para donde no cabe entero (las de orquesta: Vln y Vla, no "Vio")
    static juce::String shortName (const juce::String& registerName)
    {
        struct Abbreviation { const char* name; const char* brief; };
        static const Abbreviation abbreviations[] = {
            { "Soprano", "Sop" }, { "Mezzo", "Mez" }, { "Countertenor", "CT" }, { "Tenor", "Ten" }, { "Baritone-Bass", "Bar" },
            { "Baritone", "Bar" }, { "Alto", "Alt" },
            { "Violin", "Vln" }, { "Viola", "Vla" }, { "Cello", "Vc" }, { "Double Bass", "Cb" },
            { "Trumpet", "Tpt" }, { "Horn", "Hn" }, { "Trombone", "Tbn" }, { "Tuba", "Tba" },
            { "Flute", "Fl" }, { "Oboe", "Ob" }, { "Clarinet", "Cl" }, { "Bassoon", "Bsn" } };
        for (const auto& abbreviation : abbreviations)
            if (registerName.equalsIgnoreCase (abbreviation.name))
                return abbreviation.brief;
        return registerName.substring (0, 3);
    }

    Scene read() const
    {
        Scene scene;
        const auto part = padPart();
        if (isHarmonyOn())
            addHarmony (scene);
        koni.ddspSlot.withCurrent ([&] (const Ddsp::Bank* bank)
        {
            const auto* family = bank != nullptr ? bank->get (padFamily (part)) : nullptr;
            scene.loaded = family != nullptr && ! family->regs.empty();
            if (scene.loaded)
                addZones (scene, *family, part);
        });
        return scene;
    }

private:
    static constexpr int noPart = -1, lowestMidiNote = 0, highestMidiNote = 127;

    static juce::String noteName (int note) { return juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, note), true, true, 4); }

    int parameterIndex (const char* id) const { return juce::roundToInt (state.getRawParameterValue (id)->load()); }
    bool parameterOn (const char* id) const { return state.getRawParameterValue (id)->load() > 0.5f; }

    // Como DdspEngine::padPart: con Auto Harmony, la parte de Lead; en los demás modos SATB, la S; si no, ninguna
    bool isSatb() const { return parameterOn ("ddspEnsOn") && parameterIndex ("ddspEnsMode") != DdspControls::unison; }
    bool isHarmonyOn() const { return isSatb() && parameterIndex ("ddspSatbAssign") == DdspControls::autoHarmony; }
    int padPart() const
    {
        if (isHarmonyOn())
            return juce::jlimit (0, DdspControls::numParts - 1, parameterIndex ("ddspLead"));
        return isSatb() ? 0 : noPart;
    }

    int padFamily (int part) const
    {
        static constexpr const char* partFamilyIds[] = { "ddspPartFamS", "ddspPartFamA", "ddspPartFamT", "ddspPartFamB" };
        const auto own = part == noPart ? 0 : parameterIndex (partFamilyIds[part]); // 0: la familia del preset; si no, familia + 1
        return own == 0 ? parameterIndex ("ddspFamily") : own - 1;
    }

    void addHarmony (Scene& scene) const
    {
        constexpr int anyOctave = 60;
        const auto key = juce::jlimit (0, 11, parameterIndex ("ddspHarmKey"));
        const auto isMinor = parameterOn ("ddspHarmScale");
        for (int note = 0; note < 12; ++note)
            if (DdspHarmony::snap (anyOctave + note, key, isMinor) == anyOctave + note)
                scene.scaleMask |= 1 << note;
        scene.scaleRoot = key;
        scene.remark = "Auto Harmony in " + juce::MidiMessage::getMidiNoteName (key, true, false, 4) + (isMinor ? " minor" : " major")
                     + ": the pad leads the " + state.getParameter ("ddspLead")->getCurrentValueAsText().toLowerCase();
    }

    void addZones (Scene& scene, const Ddsp::Family& family, int part) const
    {
        const auto sounding = readSoundingRegister (part);
        if (part == noPart && parameterOn ("ddspAutoReg") && ! family.autoOrder.empty())
        {
            addAutoZones (scene, family, sounding);
            return;
        }
        const auto chosen = juce::jlimit (0, (int) family.regs.size() - 1, parameterIndex ("ddspRegister"));
        addTrainedZone (scene, family, part == noPart ? chosen : DdspEngine::partRegister (family, part), sounding);
    }

    // El de la nota sin parte o de la parte que lleva el pad; si no hay, el de la última trama. -1 si no suena nada
    int readSoundingRegister (int part) const
    {
        const auto& monitor = koni.getDdspMonitor();
        if (monitor.instances.load() <= 0)
            return -1;
        for (const auto& slot : monitor.note)
        {
            const auto packed = slot.load(); // nota + 1, parte SATB + 1 en los bits 8-10 y registro en 12-14
            const auto notePart = ((packed >> 8) & 15) - 1;
            if (packed != 0 && notePart == part)
                return (packed >> 12) & 7;
        }
        return monitor.reg.load();
    }

    static Zone makeZone (const Ddsp::Family& family, int registerIndex, int sounding)
    {
        Zone zone;
        zone.name = family.regs[(size_t) registerIndex].name;
        zone.brief = shortName (zone.name);
        zone.sounding = registerIndex == sounding;
        return zone;
    }

    static void addAutoZones (Scene& scene, const Ddsp::Family& family, int sounding)
    {
        const auto last = (int) family.autoOrder.size() - 1;
        for (int place = 0; place <= last; ++place)
        {
            const auto lowest = 12 * (family.autoOctave + place + 1); // el Do en que empieza su octava
            auto zone = makeZone (family, family.autoOrder[(size_t) place], sounding);
            zone.fromNote = (float) (place == 0 ? lowestMidiNote : lowest);
            zone.toNote = (float) (place == last ? highestMidiNote : lowest + 12);
            zone.detail = noteName (lowest) + "-" + noteName (lowest + 11);
            if (place == 0)
                zone.detail = "to " + noteName (lowest + 11);
            else if (place == last)
                zone.detail = "from " + noteName (lowest);
            scene.zones.push_back (zone);
        }
    }

    static void addTrainedZone (Scene& scene, const Ddsp::Family& family, int registerIndex, int sounding) // f0 p5-p95
    {
        const auto& trained = family.regs[(size_t) registerIndex];
        auto zone = makeZone (family, registerIndex, sounding);
        zone.fromNote = trained.lo;
        zone.toNote = trained.hi;
        zone.detail = "trained " + noteName (juce::roundToInt (trained.lo)) + "-" + noteName (juce::roundToInt (trained.hi));
        scene.zones.push_back (zone);
    }

    KoniSynthProcessor& koni;
    APVTS& state;
};
